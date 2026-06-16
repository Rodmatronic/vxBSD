#include <kernel/types.h>
#include <kernel/x86.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <kernel/tty.h>
#include <driver/driver.h>
#include <kernel/errno.h>
#include <driver/screen.h>
#include <kernel/signal.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/fcntl.h>
#include <driver/ps2_mouse.h>

struct spinlock ps2_mouse_lock;
int ps2_data_ready = 0;
uint8_t ps2_packet[4];
int sigio_rec = 0;
int mouse_packet_size = 2;

void mouse_wait(int type) {
    uint32_t time_out = 100000;
    if (type == 0) {
        // suspend until status is 1
        while (time_out--) {
            if ((inb(PS2_CMD_PORT) & 1) == 1) {
                return;
            }
        }
        return;
    } else {
        while (time_out--) {
            if ((inb(PS2_CMD_PORT) & 2) == 0) {
                return;
            }
        }
    }
}

void mouse_write(uint8_t data) {
    // sending write command
    mouse_wait(1);
    outb(PS2_CMD_PORT, 0xD4);
    mouse_wait(1);
    // finally write data to port
    outb(MOUSE_DATA_PORT, data);
}

uint8_t mouse_read() {
    mouse_wait(0);
    return inb(MOUSE_DATA_PORT);
}

void ps2_mouse_interrupt(void){
    static uint8_t mouse_cycle = 0;
    uint8_t data = mouse_read();

    if (mouse_cycle == 0 && !(data & 0x08)) // check sync bit
        return;

    ps2_packet[mouse_cycle++] = data;
    if (mouse_cycle == mouse_packet_size){
        mouse_cycle = 0;
        ps2_data_ready = 1;
        wakeup(&ps2_data_ready);
        if (sigio_rec > 0){
            struct proc * p = find_proc(sigio_rec, NULL);
            if (p->non_interruptible == false)
                kill(sigio_rec, SIGIO);
        }
    }
}

/**
 * available rates 10, 20, 40, 60, 80, 100, 200
 */
// TODO: fix me
void set_mouse_rate(uint8_t rate) {
    uint8_t status;

    mouse_write(MOUSE_CMD_SAMPLE_RATE);
    status = mouse_read();
    if(status != MOUSE_ACKNOWLEDGE) {
        printf("error: failed to send mouse sample rate command\n");
        return;
    }
    mouse_write(rate);
    status = mouse_read();
    if(status != MOUSE_ACKNOWLEDGE) {
        printf("error: failed to send mouse sample rate data\n");
        return;
    }
}

int ps2_mouse_probe(void){
    mouse_wait(1);
    outb(PS2_CMD_PORT, 0xA8);  // Enable mouse device
    outb(PS2_CMD_PORT, 0x20);  // Read controller config

    uint8_t status = inb(MOUSE_DATA_PORT);
    status |= 0x02;            // Enable IRQ12 (mouse)
    status |= 0x01;            // Enable IRQ1 (keyboard) - CRITICAL!
    status &= ~0x20;           // Disable mouse clock disable

    mouse_wait(1);
    outb(PS2_CMD_PORT, 0x60);  // Write controller config
    mouse_wait(1);
    outb(MOUSE_DATA_PORT, status);

    mouse_write(MOUSE_CMD_SET_DEFAULTS);
    mouse_read();  // ACK

    // would support intellimouse, but breaks the rate right now.
    //set_mouse_rate(200);
    //set_mouse_rate(100);
    //set_mouse_rate(80);
    set_mouse_rate(10);
    mouse_write(0xF2);  // device ID
    mouse_read();   // ACK
    mouse_read();
    mouse_packet_size = 3;

    mouse_write(MOUSE_CMD_ENABLE_PACKET_STREAMING);
    mouse_read();  // ACK
    pic_enable(IRQ_MOUSE);
    return 0;
}

void ps2_mouse_extra(void){
    printf(" @ IRQ %d", IRQ_MOUSE);
}

int ps2_mouse_read(int minor, struct inode *ip, char *dst, int n, uint32_t off){
    switch (minor){
        case 0:
            acquire(&ps2_mouse_lock);
            while (!ps2_data_ready) {
                if (ip->flags & O_NONBLOCK){
                    release(&ps2_mouse_lock);
                    return -EINTR;
                } else {
                    if (myproc()->sigpending){
                        release(&ps2_mouse_lock);
                        return -EINTR;
                    }
                    sleep(&ps2_data_ready, &ps2_mouse_lock);    // block until IRQ fires
                }
            }
            int copy_n = min(n, mouse_packet_size);
            memmove(dst, (void*)ps2_packet, copy_n);
            ps2_data_ready = 0;
            release(&ps2_mouse_lock);
            return copy_n;
        default:
            return 0;
    }
}

int ps2_mouse_write(int minor, struct inode *ip, char *src, int n, uint32_t off){
    switch (minor){
        case 0:
        default:
            return n;
    }
}

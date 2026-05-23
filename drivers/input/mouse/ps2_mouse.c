#include <types.h>
#include <x86.h>
#include <defs.h>
#include <traps.h>
#include <tty.h>
#include <isa_driver.h>
#include <errno.h>
#include <screen.h>
#include <signal.h>
#include <proc.h>
#include <ps2_mouse.h>

typedef struct {
    uint8_t left_button: 1;
    uint8_t right_button: 1;
    uint8_t middle_button: 1;
    uint8_t always_1: 1;
    uint8_t x_sign: 1;
    uint8_t y_sign: 1;
    uint8_t x_overflow: 1;
    uint8_t y_overflow: 1;
} MOUSE_STATUS;

struct spinlock ps2_mouse_lock;
int ps2_data_ready = 0;
int g_mouse_x_pos = 0, g_mouse_y_pos = 0;
int left_button = 0;
int right_button = 0;
int middle_button = 0;
uint8_t ps2_packet[3];
int overscreen_x = 0, overscreen_y = 0;
int moving_x = 0, moving_y = 0;

MOUSE_STATUS g_status;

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

void get_mouse_status(char status_byte, MOUSE_STATUS *status) {
    memset(status, 0, sizeof(MOUSE_STATUS));
    if (status_byte & 0x01)
        left_button = 1;
    else
        left_button = 0;
    if (status_byte & 0x02)
        right_button = 1;
    else
        right_button = 0;
    if (status_byte & 0x04)
        middle_button = 1;
    else
        middle_button = 0;
    if (status_byte & 0x08)
        status->always_1 = 1;
    if (status_byte & 0x10)
        status->x_sign = 1;
    if (status_byte & 0x20)
        status->y_sign = 1;
    if (status_byte & 0x40)
        status->x_overflow = 1;
    if (status_byte & 0x80)
        status->y_overflow = 1;
}

void ps2_mouse_interrupt(void) {
    static uint8_t mouse_cycle = 0;
    static char mouse_byte[3];
    int old_x_pos = g_mouse_x_pos;
    int old_y_pos = g_mouse_y_pos;
    int old_left = left_button;
    int old_right = right_button;
    int old_middle = middle_button;

    switch (mouse_cycle) {
        case 0:
            mouse_byte[0] = mouse_read();
            get_mouse_status(mouse_byte[0], &g_status);
            mouse_cycle++;
            break;
        case 1:
            mouse_byte[1] = mouse_read();
            mouse_cycle++;
            break;
        case 2:
            mouse_byte[2] = mouse_read();
            g_mouse_x_pos = g_mouse_x_pos + mouse_byte[1];
            g_mouse_y_pos = g_mouse_y_pos - mouse_byte[2];

            if (g_mouse_x_pos < 0)
                g_mouse_x_pos = -1;
            if (g_mouse_y_pos < 0)
                g_mouse_y_pos = -1;
            if (g_mouse_x_pos > SCREEN_WIDTH)
                g_mouse_x_pos = SCREEN_WIDTH +1;
            if (g_mouse_y_pos > SCREEN_HEIGHT)
                g_mouse_y_pos = SCREEN_HEIGHT +1;

            mouse_cycle = 0;
            break;
        }
        if (g_mouse_x_pos == -1 || g_mouse_x_pos > SCREEN_WIDTH)
            overscreen_x = 1;
        else
            overscreen_x = 0;

        if (g_mouse_y_pos == -1 || g_mouse_y_pos > SCREEN_HEIGHT)
            overscreen_y = 1;
        else
            overscreen_y = 0;

        if (old_x_pos != g_mouse_x_pos){
            ps2_data_ready = 1;
            moving_x = 1;
            wakeup(&ps2_data_ready);
        } else
            moving_x = 0;

        if (old_y_pos != g_mouse_y_pos){
            ps2_data_ready = 1;
            moving_y = 1;
            wakeup(&ps2_data_ready);
        } else
            moving_y = 0;

        if (old_left != left_button || old_right != right_button || old_middle != middle_button){
            ps2_data_ready = 1;
            wakeup(&ps2_data_ready);
        }
}

/**
 * available rates 10, 20, 40, 60, 80, 100, 200
 */
void set_mouse_rate(uint8_t rate) {
    uint8_t status;

    outb(MOUSE_DATA_PORT, MOUSE_CMD_SAMPLE_RATE);
    status = mouse_read();
    if(status != MOUSE_ACKNOWLEDGE) {
        printf("error: failed to send mouse sample rate command\n");
        return;
    }
    outb(MOUSE_DATA_PORT, rate);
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
    mouse_write(MOUSE_CMD_ENABLE_PACKET_STREAMING);
    mouse_read();  // ACK
    pic_enable(IRQ_MOUSE);
    return 0;
}

void ps2_mouse_extra(void){
    printf(" @ IRQ %d", IRQ_MOUSE);
}

int ps2mouseread(int minor, struct inode *ip, char *dst, int n, uint32_t off){
    switch (minor){
        case 0:
            acquire(&ps2_mouse_lock);
            while (!ps2_data_ready)
                sleep(&ps2_data_ready, &ps2_mouse_lock);    // block until IRQ fires

            // mouse status
            unsigned char byte_1[8];
            byte_1[7] = overscreen_x ? 1 : 0;
            byte_1[6] = overscreen_y ? 1 : 0;
            byte_1[5] = moving_x ? 1 : 0;
            byte_1[4] = moving_y ? 1 : 0;
            byte_1[3] = 1;
            byte_1[2] = middle_button ? 1 : 0;
            byte_1[1] = right_button ? 1 : 0;
            byte_1[0] = left_button ? 1 : 0;

            // turn the status byte into a proper byte
            unsigned char status = 0;
            for (int i = 0; i < 8; i++)
                status |= (byte_1[i] & 1) << i;

            static char mouse_byte[3];
            mouse_byte[0] = mouse_read();
            mouse_byte[1] = mouse_read();
            mouse_byte[2] = mouse_read();

            // mouse positional data
            char byte_2;
            byte_2 = mouse_byte[1]; // left/right

            char byte_3;
            byte_3 = mouse_byte[2]; // up/down

            // make that packet
            unsigned char packet[3];
            packet[0] = status;
            packet[1] = byte_2;
            packet[2] = byte_3;

            int copy_n = min(n, 3);
            memmove(dst, (void*)packet, copy_n);
            ps2_data_ready = 0;

            release(&ps2_mouse_lock);
            return copy_n;
        default:
            return -ENXIO;
    }
}

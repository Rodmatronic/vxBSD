// Intel 8042 PS/2 (keyboard) controller

#include <kernel/types.h>
#include <kernel/x86.h>
#include <kernel/kernel.h>
#include <driver/kbd.h>
#include <driver/ps2.h>
#include <kernel/traps.h>
#include <driver/module.h>

void pckbd_interrupt(int dev);

void pckbd_drain(){
	while (inb(PS2_CMD_PORT) & 0x01) { // While output buffer full
		inb(PS2_DATA_PORT); // Read and discard
	}
}

int pckbd_i8042_probe(int minor){
	if (minor != 0)
		return PROBE_FAILED;
	outb(PS2_CMD_PORT, 0xAA); // ps/2 self test command
	if (inb(PS2_DATA_PORT) == 0x55)
		return PROBE_OK;
	return PROBE_FAILED;
}

void pckbd_i8042_trap(struct trapframe *tf){
	pckbd_interrupt(SYSTEM_CONSOLE_TTY);
}

void pckbd_i8042_attach(int minor){
	pckbd_drain();
	register_irq(IRQ_KBD, pckbd_i8042_trap);
}

int getchar(void){
	unsigned char stat, data;

	pckbd_drain();
	for (;;){
		stat = inb(0x64);
		if ((stat & 0x01) != 0){
			data = inb(0x60);  // Read scancode

			if (!(data & 0x80)){
				char c = normalmap[data];
				if (c != 0) return c;  // Valid character
			}
		}
		asm volatile("pause");
	}
}

int is_mouse_data(void){
	return (inb(0x64) & 0x20) != 0;
}

int keyboard_getc(void){
	static uint32_t shift;
	static u_char *charcode[4] = {
		normalmap, shiftmap, ctlmap, ctlmap
	};
	uint32_t st, data, c;
	if (is_mouse_data())
		return -1;

	st = inb(PS2_CMD_PORT);
	if ((st & KBS_DIB) == 0)
		return -1;
	data = inb(PS2_DATA_PORT);

	if (data == 0xE0){
		shift |= E0ESC;
		return 0;
	} else if (data & 0x80){
		// Key released
		data = (shift & E0ESC ? data : data & 0x7F);
		shift &= ~(shiftcode[data] | E0ESC);
		return 0;
	} else if (shift & E0ESC){
		// Last character was an E0 escape; or with 0x80
		data |= 0x80;
		shift &= ~E0ESC;
	}

	shift |= shiftcode[data];

	if ((shift & CTL) && (shift & ALT) && data == 0x53)
		ctrl_alt_del();

	shift ^= togglecode[data];
	c = charcode[shift & (CTL | SHIFT)][data];

	if (shift & CAPSLOCK){
		if ('a' <= c && c <= 'z')
			c += 'A' - 'a';
		else if ('A' <= c && c <= 'Z')
			c += 'a' - 'A';
	}
	switch (c) {
		case KEY_UP: return 0xE100;
		case KEY_DN: return 0xE101;
		case KEY_LF: return 0xE102;
		case KEY_RT: return 0xE103;
	}
	return c;
}

extern void tty_interrupt(int dev, int (*getc)(void));

void pckbd_interrupt(int dev){
	tty_interrupt(dev, keyboard_getc);
}

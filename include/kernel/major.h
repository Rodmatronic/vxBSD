/* 
 * This file has definitions for major device numbers.
 */

#define HD_MAJOR        0   // IDE ata harddisks (hda, hdb)
#define FLOPPY_MAJOR    1   // FLOPPY disks (fda & fdb)
#define PCI_MAJOR       2   // PCI/pcie devices (eventually nvme, or generic cards)
#define MEM_MAJOR       3   // MEMory devices (mem, kmem, null, zero, full)
#define TTY_MAJOR       4   // emulated TeleTYpe devices (tty, tty0, tty1...)
#define PTTY_MAJOR      5   // Pseudo emulated TeleTYpe devices (ptty0, ptty1...)
#define RAMDISK_MAJOR   6   // RAMDISK block devices
#define DISPLAY_MAJOR   7   // DISPLAY devices (vga, fb, ...)
#define SERIAL_MAJOR    8   // generic SERIAL devices (uart0, ...)
#define MOUSE_MAJOR     9   // generic psaux MOUSE emulator (psaux, busmouse)
#define NVRAM_MAJOR     10  // Non-Volatile configuration RAM
#define RANDOM_MAJOR    11  // RANDOM entropy (random, urandom)
#define USB_MAJOR       12  // USB serial devices (ttyS0, ...)

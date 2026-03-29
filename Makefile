drvdir=drivers
S=sys
I=include
kerndir=sys

TOOLPREFIX ?= i386-elf-
QEMU ?= qemu-system-i386
CC := $(TOOLPREFIX)gcc
CPP := cc
AS := $(TOOLPREFIX)gas
LD := $(TOOLPREFIX)ld
OBJCOPY := $(TOOLPREFIX)objcopy
OBJDUMP := $(TOOLPREFIX)objdump

CFLAGS += -MMD -MP -fno-pic -static -fno-builtin -Oz -Wall -MD -m32 -Wa,--noexecstack -Iinclude -Werror -Wpedantic -g -Wno-main
CFLAGS += $(shell $(CC) -fno-stack-protector -E -x c /dev/null >/dev/null 2>&1 && echo -fno-stack-protector)

ASFLAGS += -m32 -gdwarf-2 -Wa,--noexecstack -Iinclude -DASM_FILE=1
LDFLAGS += -m elf_i386 
QEMUOPTS += -accel tcg -cdrom triunix.iso -boot d -drive file=${kerndir}/fs.img,index=0,media=disk,format=raw

#kernel, then drivers
OBJS = \
	${kerndir}/fs/bio.o\
	${kerndir}/cpu/cpu.o\
	${kerndir}/lib/exec.o\
	${kerndir}/fs/file.o\
	${kerndir}/fs/fs.o\
	${kerndir}/mm/kalloc.o\
	${kerndir}/fs/log.o\
	${kerndir}/main.o\
	${kerndir}/boot/multiboot.o\
	${kerndir}/cpu/mp.o\
	${kerndir}/lib/panic.o\
	${kerndir}/pci/pci.o\
	${kerndir}/lib/printf.o\
	${kerndir}/cpu/picirq.o\
	${kerndir}/fs/pipe.o\
	${kerndir}/cpu/pit.o\
	${kerndir}/cpu/proc.o\
	${kerndir}/signal/signal.o\
	${kerndir}/cpu/reboot.o\
	${kerndir}/cpu/sleeplock.o\
	${kerndir}/cpu/spinlock.o\
	${kerndir}/lib/string.o\
	${kerndir}/asm/swtch.o\
	${kerndir}/sys/syscall.o\
	${kerndir}/sys/sys.o\
	${kerndir}/boot/asm/trapasm.o\
	${kerndir}/cpu/trap.o\
	${kerndir}/time/tsc.o\
	${kerndir}/time/time.o\
	${kerndir}/lib/type64.o\
	${kerndir}/pl/vectors.o\
	${kerndir}/mm/vm.o\
	${kerndir}/vfs/vfs.o\
	${drvdir}/char/console.o\
	${drvdir}/char/mem.o\
	${drvdir}/char/random.o\
	${drvdir}/char/tty.o\
	${drvdir}/char/tty_aux.o\
	${drvdir}/input/keyboard/kbd.o\
	${drvdir}/ide/ide.o\
	${drvdir}/serial/uart.o\

xv6.img: ${kerndir}/triunix
	dd if=/dev/zero of=xv6.img count=10000
	dd if=${kerndir}/triunix of=xv6.img seek=1 conv=notrunc

xv6memfs.img: ${kerndir}/boot/bootblock ${kerndir}/kernelmemfs
	dd if=/dev/zero of=xv6memfs.img count=10000
	dd if=${kerndir}/boot/bootblock of=xv6memfs.img conv=notrunc
	dd if=${kerndir}/kernelmemfs of=xv6memfs.img seek=1 conv=notrunc

${kerndir}/boot/asm/entryother: ${kerndir}/boot/asm/entryother.S
	$(CC) $(CFLAGS) -fno-pic -nostdinc -I. -c ${kerndir}/boot/asm/entryother.S -o ${kerndir}/boot/asm/entryother.o
	$(OBJCOPY) -S -O binary -j .text ${kerndir}/boot/asm/entryother.o ${kerndir}/boot/asm/entryother
	$(OBJDUMP) -S ${kerndir}/boot/asm/entryother.o > ${kerndir}/boot/asm/entryother.asm

${kerndir}/asm/initcode: ${kerndir}/asm/initcode.S
	$(CC) $(CFLAGS) -nostdinc -I. -c ${kerndir}/asm/initcode.S -o ${kerndir}/asm/initcode.o
	$(LD) $(LDFLAGS) -N -e start -Ttext 0 -o ${kerndir}/asm/initcode.out ${kerndir}/asm/initcode.o
	$(OBJCOPY) -S -O binary ${kerndir}/asm/initcode.out ${kerndir}/asm/initcode
	$(OBJDUMP) -S ${kerndir}/asm/initcode.o > ${kerndir}/asm/initcode.asm

include $(wildcard ${kerndir}/*.d)
include $(wildcard ${drvdir}/*.d)

${kerndir}/triunix: $(OBJS) ${kerndir}/boot/asm/entry.o ${kerndir}/boot/asm/entryother ${kerndir}/asm/initcode ${kerndir}/boot/kernel.ld
	$(LD) $(LDFLAGS) -T ${kerndir}/boot/kernel.ld -o ${kerndir}/triunix ${kerndir}/boot/asm/entry.o $(OBJS) -b binary $(kerndir)/asm/initcode ${kerndir}/boot/asm/entryother
	$(OBJDUMP) -S ${kerndir}/triunix > ${kerndir}/asm/kernel.asm
	$(OBJDUMP) -t ${kerndir}/triunix | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${kerndir}/kernel.sym

# kernelmemfs is a copy of kernel that maintains the
# disk image in memory instead of writing to a disk.
# This is not so useful for testing persistent storage or
# exploring disk buffering implementations, but it is
# great for testing the kernel on real hardware without
# needing a scratch disk.
MEMFSOBJS = $(filter-out ${kerndir}/driver/ide.o,$(OBJS)) ${kerndir}/driver/memide.o
${kerndir}/kernelmemfs: $(MEMFSOBJS) ${kerndir}/boot/entry.o ${kerndir}/boot/entryother ${kerndir}/initcode ${kerndir}/boot/kernel.ld ${kerndir}/fs.img
	$(LD) $(LDFLAGS) -T ${kerndir}/boot/kernel.ld -o ${kerndir}/kernelmemfs ${kerndir}/boot/entry.o  $(MEMFSOBJS) -b binary ${kerndir}/initcode ${kerndir}/boot/entryother ${kerndir}/fs.img
	$(OBJDUMP) -S ${kerndir}/kernelmemfs > ${kerndir}/kernelmemfs.asm
	$(OBJDUMP) -t ${kerndir}/kernelmemfs | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${kerndir}/kernelmemfs.sym

tags: $(OBJS) ${kerndir}/boot/entryother.S ${kerndir}/_init
	etags *.S *.c

${kerndir}/pl/vectors.S: ${kerndir}/pl/vectors.pl
	${kerndir}/pl/vectors.pl > ${kerndir}/pl/vectors.S

${kerndir}/mkfs/mkfs: ${kerndir}/mkfs/mkfs.c ${kerndir}/../include/fs.h
	$(CPP) -o ${kerndir}/mkfs/mkfs ${kerndir}/mkfs/mkfs.c

${kerndir}/fs.img: ${kerndir}/mkfs/mkfs
	build/build.sh
	${kerndir}/mkfs/mkfs ${kerndir}/fs.img root

-include *.d

clean:
	find ${kerndir}/. drivers/. -type f \( -name '*.o' -o -name '*.asm' -o -name '*.sym' -o -name '*.d' \) -delete
	rm -rf ${kerndir}/pl/vectors.S ${kerndir}/boot/asm/entryother \
	${kerndir}/asm/initcode ${kerndir}/asm/initcode.out ${kerndir}/triunix xv6.img ${kerndir}/fs.img ${kerndir}/kernelmemfs \
	xv6memfs.img ${kerndir}/mkfs/mkfs .gdbinit triunix.iso
	rm -rf isotree/

iso: ${kerndir}/fs.img xv6.img
	./build/makeiso.sh

qemu: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS)

qemu-debug: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS) -S -s

qemu-nox: iso
	$(QEMU) -display curses $(QEMUOPTS)

drvdir=drivers
kerndir=sys
tooldir=tools
kernel=xbsd
kernel_location=${kerndir}/${kernel}
iso=vxbsd-bootable.iso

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
QEMUOPTS += -accel tcg -cdrom ${iso} -boot d -drive file=${kerndir}/fs.img,index=0,media=disk,format=raw

C_SRCS := $(shell find $(kerndir) $(drvdir) -name '*.c')
S_SRCS := $(shell find $(kerndir) $(drvdir) -name '*.S')
OBJS := $(C_SRCS:.c=.o) $(S_SRCS:.S=.o)
OBJS += ${kerndir}/pl/vectors.o

OBJS := $(filter-out \
	${kerndir}/boot/asm/entry.o \
	${kerndir}/boot/asm/entryother.o \
	${kerndir}/asm/initcode.o, \
	$(OBJS))

xv6.img: ${kerndir}/${kernel}
	dd if=/dev/zero of=xv6.img count=10000
	dd if=${kerndir}/${kernel} of=xv6.img seek=1 conv=notrunc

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

${kerndir}/${kernel}: $(OBJS) ${kerndir}/boot/asm/entry.o ${kerndir}/boot/asm/entryother ${kerndir}/asm/initcode ${kerndir}/boot/kernel.ld
	$(LD) $(LDFLAGS) -T ${kerndir}/boot/kernel.ld -o ${kerndir}/${kernel} ${kerndir}/boot/asm/entry.o $(OBJS) -b binary $(kerndir)/asm/initcode ${kerndir}/boot/asm/entryother
	$(OBJDUMP) -S ${kerndir}/${kernel} > ${kerndir}/asm/kernel.asm
	$(OBJDUMP) -t ${kerndir}/${kernel} | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${kerndir}/kernel.sym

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

${tooldir}/mkfs: ${tooldir}/mkfs.c ${kerndir}/../include/fs.h
	echo -e "\n\n\n\n\n\n\n\nteast\n\n\n\n"
	build/version.sh
	$(CPP) -o ${tooldir}/mkfs ${tooldir}/mkfs.c

${kerndir}/fs.img: ${tooldir}/mkfs
	build/build.sh
	${tooldir}/mkfs ${kerndir}/fs.img root

-include *.d

clean:
	find ${kerndir} drivers/. -type f \( -name '*.o' -o -name '*.asm' -o -name '*.sym' -o -name '*.d' \) -delete
	rm -rf ${kerndir}/pl/vectors.S ${kerndir}/boot/asm/entryother \
	${kerndir}/asm/initcode ${kerndir}/asm/initcode.out ${kerndir}/${kernel} xv6.img ${kerndir}/fs.img ${kerndir}/kernelmemfs \
	xv6memfs.img ${tooldir}/mkfs .gdbinit ${iso}
	rm -rf isotree/
	rm -f include/version.h
	touch include/version.h

iso: ${kerndir}/fs.img xv6.img
	./build/makeiso.sh

qemu: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS)

qemu-debug: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS) -S -s

qemu-nox: iso
	$(QEMU) -display curses $(QEMUOPTS)

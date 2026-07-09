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
CFLAGS += $(shell $(CC) -fno-stack-protector -E -x c /dev/null >/dev/null 2>&1 && echo -fno-stack-protector) -std=gnu2x

ASFLAGS += -m32 -gdwarf-2 -Wa,--noexecstack -Iinclude -DASM_FILE=1
LDFLAGS += -m elf_i386 
QEMUOPTS += -accel tcg -cdrom ${iso} -boot d -drive file=${kerndir}/fs.img,index=0,media=disk,format=raw

C_SRCS := $(shell find $(kerndir) $(drvdir) -name '*.c')
S_SRCS := $(shell find $(kerndir) $(drvdir) -name '*.S')
OBJS := $(C_SRCS:.c=.o) $(S_SRCS:.S=.o)
OBJS += ${kerndir}/pl/vectors.o

OBJS := $(filter-out \
	${kerndir}/boot/asm/entry.o, \
	$(OBJS))

xv6.img: ${kerndir}/${kernel}
	dd if=/dev/zero of=xv6.img count=10000
	dd if=${kerndir}/${kernel} of=xv6.img seek=1 conv=notrunc

include $(wildcard ${kerndir}/*.d)
include $(wildcard ${drvdir}/*.d)

${kerndir}/${kernel}: $(OBJS) ${kerndir}/boot/asm/entry.o ${kerndir}/boot/kernel.ld
	$(LD) $(LDFLAGS) -T ${kerndir}/boot/kernel.ld -o ${kerndir}/${kernel} ${kerndir}/boot/asm/entry.o $(OBJS) -b binary
	$(OBJDUMP) -S ${kerndir}/${kernel} > ${kerndir}/asm/kernel.asm
	$(OBJDUMP) -t ${kerndir}/${kernel} | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${kerndir}/kernel.sym

${kerndir}/pl/vectors.S: ${kerndir}/pl/vectors.pl
	${kerndir}/pl/vectors.pl > ${kerndir}/pl/vectors.S

${tooldir}/mkfs: ${tooldir}/mkfs.c ${kerndir}/
	build/version.sh
	$(CPP) -o ${tooldir}/mkfs ${tooldir}/mkfs.c

${kerndir}/fs.img: ${tooldir}/mkfs
	build/build.sh
	${tooldir}/mkfs ${kerndir}/fs.img root

-include *.d

clean:
	find ${kerndir} drivers/. -type f \( -name '*.o' -o -name '*.asm' -o -name '*.sym' -o -name '*.d' \) -delete
	rm -rf ${kerndir}/pl/vectors.S ${kerndir}/${kernel} xv6.img ${kerndir}/fs.img \
	${tooldir}/mkfs ${iso}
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

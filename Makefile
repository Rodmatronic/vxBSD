kerndir=sys
tooldir=tools
kernel=xbsd
kernel_location=${kerndir}/${kernel}
iso=vxbsd-bootable.iso

TOOLPREFIX ?= i386-elf-
QEMU ?= qemu-system-i386
CC := $(TOOLPREFIX)gcc
AS := $(TOOLPREFIX)gas
LD := $(TOOLPREFIX)ld
OBJCOPY := $(TOOLPREFIX)objcopy
OBJDUMP := $(TOOLPREFIX)objdump

# this shall be reworked sometime
ifeq ($(ARCH),x86_64)
	CFLAGS += -MMD -MP -fno-pic -static -fno-builtin -Oz -Wall -MD -m32 -Wa,--noexecstack -Iinclude -Werror -Wpedantic -g -Wno-main -DARCH=ARCH_X86 \
	$(shell $(CC) -fno-stack-protector -E -x c /dev/null >/dev/null 2>&1 && echo -fno-stack-protector) -std=gnu2x
else ifeq ($(ARCH),aarch64)
	CFLAGS += -MMD -MP -fno-pic -static -fno-builtin -Oz -Wall -MD -Wa,--noexecstack -Iinclude -Werror -Wpedantic -g -Wno-main -DARCH=ARCH_ARM
else # assuming X86 if no arch is given
	CFLAGS += -MMD -MP -fno-pic -static -fno-builtin -Oz -Wall -MD -m32 -Wa,--noexecstack -Iinclude -Werror -Wpedantic -g -Wno-main -DARCH=ARCH_X86 \
	$(shell $(CC) -fno-stack-protector -E -x c /dev/null >/dev/null 2>&1 && echo -fno-stack-protector) -std=gnu2x
endif

ASFLAGS += -m32 -gdwarf-2 -Wa,--noexecstack -Iinclude -DASM_FILE=1
LDFLAGS += -m elf_i386
QEMUOPTS += -accel tcg -m 2G -cdrom ${iso} -boot d -drive file=./root_wd.img,index=0,media=disk,format=raw

C_SRCS := $(shell find $(kerndir) -name '*.c')
S_SRCS := $(shell find $(kerndir) -name '*.S')
OBJS := $(C_SRCS:.c=.o) $(S_SRCS:.S=.o)
OBJS += ${kerndir}/pl/vectors.o

OBJS := $(filter-out \
	${kerndir}/boot/asm/entry.o, \
	$(OBJS))

.DEFAULT_GOAL := iso

include $(wildcard ${kerndir}/*.d)
#include $(wildcard ${drvdir}/*.d)

version.h:
	sh ./build/newvers.sh

${kerndir}/${kernel}: version.h $(OBJS) ${kerndir}/boot/asm/entry.o ${kerndir}/boot/kernel.ld
	$(LD) $(LDFLAGS) -T ${kerndir}/boot/kernel.ld -o ${kerndir}/${kernel} ${kerndir}/boot/asm/entry.o $(OBJS) -b binary
	$(OBJDUMP) -S ${kerndir}/${kernel} > ${kerndir}/asm/kernel.asm
	$(OBJDUMP) -t ${kerndir}/${kernel} | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${kerndir}/kernel.sym

${kerndir}/pl/vectors.S: ${kerndir}/pl/vectors.pl
	${kerndir}/pl/vectors.pl > ${kerndir}/pl/vectors.S

-include *.d

clean:
	find ${kerndir} -type f \( -name '*.o' -o -name '*.asm' -o -name '*.sym' -o -name '*.d' \) -delete
	rm -rf ${kerndir}/pl/vectors.S ${kerndir}/${kernel} \
	${tooldir}/mkfs ${iso}
	rm -rf isotree/
	rm -f include/version.h
	touch include/version.h

iso: ${kerndir}/${kernel}
	./build/makeiso.sh

qemu: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS)

qemu-debug: iso
	$(QEMU) -serial mon:stdio $(QEMUOPTS) -S -s

qemu-nox: iso
	$(QEMU) -display curses $(QEMUOPTS)

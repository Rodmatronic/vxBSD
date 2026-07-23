# The xv6 kernel starts executing in this file. This file is linked with
# the kernel C code, so it can refer to kernel symbols such as main().
# The boot block (bootasm.S and bootmain.c) jumps to entry below.

# Multiboot header, for multiboot boot loaders like GNU Grub.
# http://www.gnu.org/software/grub/manual/multiboot/multiboot.html
#
# Using GRUB 2, you can boot xv6 from a file stored in a
# Linux file system by copying kernel or kernelmemfs to /boot
# and then adding this menu entry:
#
# menuentry "xv6" {
# 	insmod ext2
# 	set root='(hd0,msdos1)'
# 	set kernel='/boot/kernel'
# 	echo "Loading ${kernel}..."
# 	multiboot ${kernel} ${kernel}
# 	boot
# }

#include <kernel/asm.h>
#include <kernel/memlayout.h>
#include <kernel/mmu.h>
#include <kernel/param.h>
#include <kernel/multiboot.h>
#include <driver/screen.h>

# Multiboot header. Data to direct multiboot loader.
.p2align 2
.text
.globl multiboot_header
multiboot_header:
	.long MULTIBOOT2_HEADER_MAGIC
	.long MULTIBOOT_ARCHITECTURE_I386
	.long multiboot_header_end - multiboot_header
	.long -(MULTIBOOT2_HEADER_MAGIC + MULTIBOOT_ARCHITECTURE_I386 + (multiboot_header_end - multiboot_header))
multiboot_info_request_start:
	.short MULTIBOOT_HEADER_TAG_INFORMATION_REQUEST
	.short 0 # flags
	.long multiboot_info_request_end - multiboot_info_request_start
	.long MULTIBOOT_TAG_TYPE_MMAP
	.long MULTIBOOT_TAG_TYPE_FRAMEBUFFER
multiboot_info_request_end:
multiboot_info_framebuffer_tag_start:
	.short MULTIBOOT_HEADER_TAG_FRAMEBUFFER
	.short 0 # flags
	.long multiboot_info_framebuffer_tag_end - multiboot_info_framebuffer_tag_start # size = 20
	.long SCREEN_WIDTH	# width
	.long SCREEN_HEIGHT	# height
	.long SCREEN_BPP	# bpp
multiboot_info_framebuffer_tag_end:
	.short MULTIBOOT_HEADER_TAG_END
	.long 8
multiboot_header_end:

# By convention, the _start symbol specifies the ELF entry point.
# Since we haven't set up virtual memory yet, our entry point is
# the physical address of 'entry'.
.globl _start
_start = entry

# Entering xv6 on boot processor, with paging off.
.globl entry
entry:
	# Turn on page size extension for 4Mbyte pages
	movl	%cr4, %eax
	orl	$(CR4_PSE), %eax
	movl	%eax, %cr4
	# Set page directory
	movl	$(V2P_WO(entrypgdir)), %eax
	movl	%eax, %cr3

	# in order to have a ramdisk of great size the
	# multiboot MBI must be copied locally into mbi_buf,
	# or else paging will break.
	movl	%ebx, %esi
	movl	$(V2P_WO(mbi_buf)), %edi
	movl	(%esi), %ecx		# total_size is first dword of MBI
	rep movsb

	# Final sanity check to see if mbi_buf is correct
	movl	$(mbi_buf), %eax
	testl	$7, %eax
	jnz     bad_multiboot

	# Turn on paging.
	movl	%cr0, %eax
	orl	$(CR0_PG|CR0_WP), %eax
	movl	%eax, %cr0

	# Set up the stack pointer.
	movl	$(stack + KSTACKSIZE), %esp

	pushl	$0
	popfl

	# Jump to kmain(), and switch to executing at
	# high addresses. The indirect call is needed because
	# the assembler produces a PC-relative instruction
	# for a direct jump.
	pushl	$(mbi_buf)
	pushl	$0
	mov	$main, %eax
	jmp	*%eax

bad_multiboot:
	# can't talk much here, we are screwed
	jmp bad_multiboot

.comm stack, KSTACKSIZE

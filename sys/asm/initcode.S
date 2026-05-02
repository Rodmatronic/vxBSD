/*
 * This is the first userland process. Its job is to set up console and run /sbin/init.
 */

#include <syscall.h>
#include <traps.h>

.globl start
start:
	# mkdir /dev octal 700
	movl	$SYS_mkdir, %eax
	movl	$devdir, %ebx
	movl	$0700, %ecx
	int	$T_SYSCALL

	# mknod /dev/console
	movl    $SYS_mknod, %eax
	movl    $console, %ebx
	movl    $0x21B0, %ecx               # S_IFCHR=0x2000, 0660=0x1B0
	movl    $((28 << 8) | 1), %edx       # makedev(major=28, minor=1) /dev/tty1
	int     $T_SYSCALL

	# mknod /dev/tty
	movl    $SYS_mknod, %eax
	movl    $tty, %ebx
	movl    $0x21B0, %ecx               # S_IFCHR=0x2000, 0660=0x1B0
	movl    $((28 << 8) | 0), %edx       # makedev(major=28, minor=0) /dev/tty
	int     $T_SYSCALL

	# mknod /dev/tty0
	movl    $SYS_mknod, %eax
	movl    $tty0, %ebx
	movl    $0x21B0, %ecx               # S_IFCHR=0x2000, 0660=0x1B0
	movl    $((28 << 8) | 0), %edx       # makedev(major=28, minor=0) /dev/tty0
	int     $T_SYSCALL

	# mknod /dev/tty1
	movl    $SYS_mknod, %eax
	movl    $tty1, %ebx
	movl    $0x21B0, %ecx               # S_IFCHR=0x2000, 0660=0x1B0
	movl    $((28 << 8) | 1), %edx       # makedev(major=28, minor=1) /dev/tty1
	int     $T_SYSCALL

	# mknod /dev/null
	movl    $SYS_mknod, %eax
	movl    $null, %ebx
	movl    $0x21B0, %ecx               # S_IFCHR=0x2000, 0660=0x1B0
	movl    $((2 << 8) | 3), %edx       # makedev(major=28, minor=1) /dev/null
	int     $T_SYSCALL

	# setsid
	movl	$SYS_setsid, %eax
	int	$T_SYSCALL

	# open console
	movl	$SYS_open, %eax
	movl	$tty, %ebx
	movl	$0x002, %ecx
	int	$T_SYSCALL

	# dup 1
	movl	$SYS_dup, %eax
	movl	$0x0, %ebx
	int	$T_SYSCALL

	# dup 2
	movl	$SYS_dup, %eax
	movl	$0x0, %ebx
	int	$T_SYSCALL

	# write userland message
	movl	$SYS_write, %eax
	movl	$0x1, %ebx
	movl	$message, %ecx
	movl	$message_end - message -1, %edx
	int	$T_SYSCALL

	# execve("/sbin/init", argv, env)
	movl	$SYS_execve, %eax
	movl	$init, %ebx	# arg0 = path
	movl	$argv, %ecx	# arg1 = argv
	movl	$env,  %edx	# arg2 = env
	int	$T_SYSCALL

exit:
	movl	$SYS_exit, %eax
	movl	$0, %ebx
	int	$T_SYSCALL
	jmp	exit

init:
	.string "/sbin/init\0"
console:
	.string "/dev/console\0"
tty:
	.string "/dev/tty\0"
tty0:
	.string "/dev/tty0\0"
tty1:
	.string "/dev/tty1\0"
null:
	.string "/dev/null\0"
devdir:
	.string "/dev\0"
message:
	.string "initcode: trying /sbin/init\n"
message_end:

.p2align 2

home:
	.string "HOME=/root\0"
argv:
	.long init
	.long 0
env:
	.long home
	.long 0

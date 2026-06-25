/*
 * This is the first userland process. Its job is to set up console and run /sbin/init.
 */

#include <kernel/syscall.h>
#include <kernel/traps.h>

.globl start
start:
	# setsid();
	movl	$SYS_setsid, %eax
	int	$T_SYSCALL

	# open(tty, 0x002);
	movl	$SYS_open, %eax
	movl	$tty, %ebx
	movl	$0x002, %ecx
	int	$T_SYSCALL

	# dup(0);
	movl	$SYS_dup, %eax
	movl	$0x0, %ebx
	int	$T_SYSCALL

	# dup(0);
	movl	$SYS_dup, %eax
	movl	$0x0, %ebx
	int	$T_SYSCALL

	# write(stdout, message, strlen(message));
	movl	$SYS_write, %eax
	movl	$0x1, %ebx
	movl	$message, %ecx
	movl	$message_end - message -1, %edx
	int	$T_SYSCALL

	# execve(init, argv, env);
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
tty:
	.string "/dev/tty1\0"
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

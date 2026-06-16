/*
 * signal.c - signal handling code.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/x86.h>
#include <kernel/tty.h>
#include <kernel/param.h>
#include <kernel/file.h>
#include <kernel/pipe.h>

/*
 * preform any pending signals
 */
void dosignal(void){
	struct proc *p = myproc();
	struct trapframe *tf = p->tf;
	uint32_t sp, handler, restorer;
	if (p->sigpending)
		//debug("dosignal entry: pid=%d pending=%x mask=%x top=%d\n", p->pid, p->sigpending, p->sigmask, p->saved_trapframe_top);

	for (int signo = 1; signo < NSIG; signo++){
		if (!(p->sigpending & (1 << signo)))
			continue;

		if (signo != SIGKILL && (p->sigmask & (1 << signo)))
			continue;

		p->sigpending &= ~(1 << signo);
		handler = p->sighandlers[signo];

		if (signo == SIGQUIT){
			debug("handler %s:%x for SIGQUIT\n", p->name, p->sighandlers[signo]);
		}

		if (signo == SIGTTOU){
			p->pgrp = 0;
		}

		if (signo == SIGKILL || handler == (uint32_t)SIG_DFL){
			p->termsig = signo;
			p->killed = 1;
			return;
		}

		if (handler == (uint32_t)SIG_IGN)
			continue;
		restorer = p->sigrestorers[signo];
		if (restorer == 0){
			// Would return to garbage. Kill cleanly instead.
			p->sigpending = 0;
			p->killed = 1;
			return;
		}

		sp = tf->esp;
		//debug("dosignal: delivering signo=%d top=%d eip=%x esp=%x\n",signo, p->saved_trapframe_top, tf->eip, tf->esp);

		// Save trapframe so rt_sigreturn can restore it
		p->saved_frames[p->saved_trapframe_top].tf = *tf;
		p->saved_frames[p->saved_trapframe_top].sigmask = p->sigmask;
		p->saved_trapframe_top++;

		// sigrestorer
		sp -= 4;
		if(copyout(p->pgdir, sp, (char*)&p->sigrestorers[signo], 4) < 0)
			goto deliver_failed;

		// signo
		sp -= 4;
		if(copyout(p->pgdir, sp, (char*)&signo, 4) < 0)
			goto deliver_failed;

		// Fake return address
		sp -= 4;
		if(copyout(p->pgdir, sp, (char*)&p->sigrestorers[signo], 4) < 0)
			goto deliver_failed;

		p->sigmask |= (1 << signo);
		tf->esp = sp;
		tf->eip = handler;
		return;
	}
	return;

deliver_failed:
	// Signal cannot be written and the userspace stack is wildly broken.
	// The process must be immidiately terminated to stop it from destroying
	// things even further.
//	p->sigpending = 0;
	p->killed = 1;
}

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <kernel/pipe.h>
#include <kernel/errno.h>

struct pipe *pipe_alloc_raw(void){
	struct pipe *p;

	if ((p = (struct pipe*)kalloc()) == 0)
		return NULL;
	p->readopen = 1;
	p->writeopen = 1;
	p->nwrite = 0;
	p->nread = 0;
	initlock(&p->lock, "sockpipe");
	return p;
}

int pipe_alloc(struct file **f0, struct file **f1){
	struct pipe *p;

	p = 0;
	*f0 = *f1 = 0;
	if ((*f0 = file_alloc()) == 0 || (*f1 = file_alloc()) == 0)
		goto bad;
	if ((p = (struct pipe*)kalloc()) == 0)
		goto bad;
	p->readopen = 1;
	p->writeopen = 1;
	p->nwrite = 0;
	p->nread = 0;
	initlock(&p->lock, "pipe");
	(*f0)->type = FD_PIPE;
	(*f0)->readable = 1;
	(*f0)->writable = 0;
	(*f0)->pipe = p;
	(*f1)->type = FD_PIPE;
	(*f1)->readable = 0;
	(*f1)->writable = 1;
	(*f1)->pipe = p;
	return 0;

 bad:
	if (p)
		kfree((char*)p);
	if (*f0)
		file_close(*f0);
	if (*f1)
		file_close(*f1);
	return -1;
}

void pipe_close(struct pipe *p, int writable){
	acquire(&p->lock);
	if (writable){
		p->writeopen = 0;
		wakeup(&p->nread);
	} else {
		p->readopen = 0;
		wakeup(&p->nwrite);
	}
	if (p->readopen == 0 && p->writeopen == 0){
		release(&p->lock);
		kfree((char*)p);
	} else
		release(&p->lock);
}

int pipe_write(struct pipe *p, char *addr, int n){
	int i;
	debug("pipe_write n=%d before avail=%u\n", n, p->nwrite - p->nread);
	acquire(&p->lock);
	for (i = 0; i < n; i++){
		while (p->nwrite == p->nread + PIPESIZE){	//DOC: pipe_write-full
			if (myproc()->killed|| p->readopen == 0 || myproc()->sigpending){
				release(&p->lock);
				return -EINTR;
			}
			wakeup(&p->nread);
			sleep(&p->nwrite, &p->lock);	//DOC: pipe_write-sleep
		}
		p->data[p->nwrite++ % PIPESIZE] = addr[i];
	}
	wakeup(&p->nread);	//DOC: pipe_write-wakeup1
	release(&p->lock);
	return n;
}

int pipe_read(struct pipe *p, char *addr, int n){
	int i;
	debug("pipe_read want=%d avail=%u\n", n, p->nwrite - p->nread);
	acquire(&p->lock);
	while (p->nread == p->nwrite && p->writeopen){	//DOC: pipe-empty
		if (myproc()->killed || myproc()->sigpending){
			release(&p->lock);
			return -EINTR;
		}
		wakeup(&p->nwrite);
		sleep(&p->nread, &p->lock); //DOC: pipe_read-sleep
	}
	for (i = 0; i < n; i++){	//DOC: pipe_read-copy
		if (p->nread == p->nwrite)
			break;
		addr[i] = p->data[p->nread++ % PIPESIZE];
	}
	wakeup(&p->nwrite);	//DOC: pipe_read-wakeup
	release(&p->lock);
	return i;
}

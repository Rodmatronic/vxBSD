#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/poll.h>
#include <kernel/spinlock.h>
#include <kernel/sleeplock.h>
#include <kernel/fs.h>
#include <kernel/pipe.h>
#include <kernel/tty.h>
#include <kernel/stat.h>
#include <net/socket.h>

/*
 * wait on an event on file descriptor.
 * TODO: surely this has to be fixed up. i'm going to
 * write some tests later...
 */
int poll_check(struct file * f, struct pollfd *fds, nfds_t nfds, int i, int * ready){
    if (fds[i].events & POLLIN){
        if (f->type == FD_PIPE && f->readable){
            struct pipe *p = f->pipe;
            acquire(&p->lock);
            if (p->nread != p->nwrite){
                fds[i].revents |= POLLIN;
                (*ready)++;
            }
            release(&p->lock);
        } else if (f->type == FD_SOCKET){
            struct socket *sock = f->sock;
            if (sock->state == SS_LISTENING){
                acquire(&sock->lock);
                if (sock->accept_queue != NULL){
                    fds[i].revents |= POLLIN;
                    (*ready)++;
                }
                release(&sock->lock);
            } else if (sock->state == SS_CONNECTED){
                struct pipe *p = sock->recv;
                acquire(&p->lock);
                if (p->nread != p->nwrite){
                    fds[i].revents |= POLLIN;
                    (*ready)++;
                }
                release(&p->lock);
            }
        } else if (f->type == FD_INODE){
            if (S_ISCHR(f->ip->mode)){
                struct tty *tty = &ttys[myproc()->tty];
                acquire(&tty->lock);
                if (tty->input_w != tty->input_r){
                    fds[i].revents |= POLLIN;
                    (*ready)++;
                }
                release(&tty->lock);
            } else {
                // regular files are always ready
                fds[i].revents |= POLLIN;
                (*ready)++;
            }
        }
    }

    if (fds[i].events & POLLOUT){
        if (f->type == FD_PIPE && f->writable){
            struct pipe *p = f->pipe;
            acquire(&p->lock);
            if (p->nwrite != p->nread + PIPESIZE){
                fds[i].revents |= POLLOUT;
                (*ready)++;
            }
            release(&p->lock);
        } else if (f->type == FD_SOCKET && f->sock->state == SS_CONNECTED){
            struct pipe *p = f->sock->send;
            acquire(&p->lock);
            if (p->nwrite != p->nread + PIPESIZE){
                fds[i].revents |= POLLOUT;
                (*ready)++;
            }
            release(&p->lock);
        } else {
            fds[i].revents |= POLLOUT;
            (*ready)++;
        }
    }

    return (int)ready;
}

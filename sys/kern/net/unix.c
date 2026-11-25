#include <kernel/kernel.h>
#include <kernel/fcntl.h>
#include <kernel/file.h>
#include <kernel/proc.h>
#include <kernel/stat.h>
#include <kernel/errno.h>
#include <net/socket.h>

extern int errno;
extern struct socket sockets[NSOCKETS];

// in the case of AF_UNIX, we spit the socket pathname (sun_path) onto
// the actual socket.
int sock_bind_unix(struct socket * sock, struct sockaddr *umyaddr, int addrlen){
    struct inode * ip;
    struct file *file;
    struct sockaddr_un *addr = (struct sockaddr_un *)umyaddr;

    debug("sock_bind_unix: binding %s onto %s (AF_LOCAL)\n", myproc()->name, addr->sun_path);
    if (addr->sun_path[0] != 0){
        ip = create(addr->sun_path, S_IFSOCK | (0666 & ~S_IFMT & ~myproc()->umask), -1);
        if (IS_ERR(ip)){
            //iunlock(ip);
            return PTR_ERR(ip);
        }
        sock->file->ip = ip;
        file = sock->file;
        iupdate(ip);
        iunlock(ip);
        file->off = 0;
        file->type = FD_SOCKET;
        file->ip = ip;
        file->sock = sock;
        file->readable = !(0666 & O_WRONLY);
        file->writable = (0666 & O_WRONLY) | (0666 & O_RDWR);
        file->flags = O_RDWR | O_NONBLOCK;
        strncpy(file->path, addr->sun_path, DIRSIZ);
        strncpy(sock->sun_path, addr->sun_path, DIRSIZ);
        debug("sock_bind_unix: %s bound to %s\n", file->path, addr->sun_path);
        return 0;
    } else {
        return -EADDRINUSE;
    }
}

int sock_connect_unix(struct socket * sock, struct sockaddr *umyaddr, int addrlen){
    struct socket *listener, *server;
    struct inode *ip;
    struct proc * p = myproc();

    if (sock->state != SS_UNCONNECTED)
        return -EISCONN;

    switch (umyaddr->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
            struct sockaddr_un *addr = (struct sockaddr_un *)umyaddr;
            debug("%s connecting on %s\n", p->name, addr->sun_path);

            if ((ip = namei(addr->sun_path)) == 0)
                return -ENOENT;
            if ((errno = ilock(ip)))
		        return errno;
            if (!S_ISSOCK(ip->mode)){   // not a socket file
                iunlock(ip);
                return -ECONNREFUSED;
            }
            iunlockput(ip);

            // what socket is at the filepath given by namei?
            listener = NULL;
            for (struct socket *s = sockets; s <= last_socket; ++s){
                if (s->state == SS_LISTENING && strncmp(s->sun_path, addr->sun_path, DIRSIZ) == 0){
                    listener = s;    // found it!
                    break;
                }
            }
            if (!listener)
                return -ECONNREFUSED;

            if (!(server = sock_alloc(1)))
                return -ENFILE;
            strncpy(server->sun_path, addr->sun_path, 64);

            // with all the sockets in place, allocate pipes for IPC
            sock->recv = pipe_alloc_raw();
            sock->send = pipe_alloc_raw();
            if (!sock->recv || !sock->send){
                if (sock->recv)
                    kfree((char*)sock->recv);
                if (sock->send)
                    kfree((char*)sock->send);
                server->state = SS_FREE;
                return -ENOMEM;
            }

            // pipe wiring
            server->recv = sock->send;
            server->send = sock->recv;

            // peer wiring
            sock->peer = server;
            server->peer = sock;

            sock->state = SS_CONNECTED;
            server->state = SS_CONNECTED;

            // set up server/listener queue (accept)
            acquire(&listener->lock);
            server->next = listener->accept_queue;
            listener->accept_queue = server;
            wakeup(&listener->accept_queue);
            release(&listener->lock);

            debug("connected %s to %s! yay\n", myproc()->name, addr->sun_path);
            return 0;
        default:
            debug("sock_connect: I don't know family name %d\n", umyaddr->sa_family);
            return -EAFNOSUPPORT;
    }
}

int sock_accept_unix(struct socket * server, struct sockaddr *umyaddr, int addrlen, int flags){
    struct file *newfile;
    int fd;

    if ((newfile = file_alloc()) == 0)
        return -ENFILE;
    if ((fd = fdalloc(newfile)) < 0){
        file_close(newfile);
        return -ENFILE;
    }

    newfile->type = FD_SOCKET;
    newfile->readable = 1;
    newfile->writable = 1;
    newfile->sock = server;
    server->file = newfile;
    newfile->flags = flags;

    if (umyaddr){
        struct sockaddr_un *un = (struct sockaddr_un *)umyaddr;
        un->sun_family = AF_LOCAL;
        strncpy(un->sun_path, server->sun_path, DIRSIZ);
        if (addrlen)
            addrlen = sizeof(struct sockaddr_un);
    }
    return fd;
}
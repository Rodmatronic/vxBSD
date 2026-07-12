// socket FOPS. Only supports AF_UNIX (local)

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <net/socket.h>
#include <kernel/errno.h>
#include <kernel/param.h>
#include <kernel/stat.h>
#include <kernel/err.h>
#include <kernel/fcntl.h>
#include <kernel/dirent.h>

struct socket sockets[NSOCKETS];

struct socket * sock_alloc(int wait){
    struct socket * sock;
    while (1){
        for (sock = sockets; sock <= last_socket; ++sock){
            if (sock->state == SS_FREE) {
                sock->state = SS_UNCONNECTED;
                return sock;
            }
        }
        return NULL;
    }
}

// name a socket.
int sock_bind(int sockfd, struct sockaddr *umyaddr, int addrlen){
    struct inode *ip;
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;

    switch (umyaddr->sa_family){
        // in the case of AF_UNIX, we spit the socket pathname (sun_path) onto
        // the actual socket.
        case PF_UNSPEC:
        case AF_UNIX:
            struct sockaddr_un *addr = (struct sockaddr_un *)umyaddr;
            debug("%s binding on %s (AF_LOCAL)\n", myproc()->name, addr->sun_path);
            if (addr->sun_path[0] != 0){
                begin_op();
                ip = create(addr->sun_path, S_IFSOCK | (0666 & ~S_IFMT & ~myproc()
                ->umask), 0);
                if (IS_ERR(ip)){
                    end_op();
                    return PTR_ERR(ip);
                }
                iupdate(ip);
                iunlock(ip);
                end_op();
                file->off = 0;
                file->type = FD_SOCKET;
                file->ip = ip;
                file->sock = sock;
                file->readable = !(0666 & O_WRONLY);
                file->writable = (0666 & O_WRONLY) || (0666 & O_RDWR);
                file->flags = O_RDWR | O_NONBLOCK;
                strncpy(file->path, addr->sun_path, DIRSIZ);
                strncpy(sock->sun_path, addr->sun_path, DIRSIZ);
                debug("%s bound to %s\n", file->path, addr->sun_path);
                return 0;
            } else {
                return -EADDRINUSE;
            }
            return 0;
        default:
           debug("sock_bind: I don't know family name %d\n", umyaddr->sa_family);
           return -EAFNOSUPPORT;
    }
    return 0;
}

// mark socket as listening
int sock_listen(int sockfd, int backlog){
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    if (sock->state != SS_UNCONNECTED)
        return -EINVAL;

    sock->state = SS_LISTENING;
    return 0;
}

// wire up proccesses to talk on eachother's sock/pipes
int sock_connect(int sockfd, struct sockaddr *umyaddr, int addrlen){
    struct socket *sock, *listener, *server;
    struct inode *ip;
    struct file *file;
    struct proc * p = myproc();

    // what socket are we trying to connect to?
    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    if (sock->state != SS_UNCONNECTED)
        return -EISCONN;

    switch (umyaddr->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
            struct sockaddr_un *addr = (struct sockaddr_un *)umyaddr;
            debug("%s connecting on %s\n", p->name, addr->sun_path);

            if ((ip = namei(addr->sun_path)) == 0)
                return -ENOENT;
            ilock(ip);
            if (!S_ISSOCK(ip->mode)){   // not a socket file
                iunlockput(ip);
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
    return 0;
}

// return a new non-listening socket from accepting queue
int sock_accept4(int sockfd, struct sockaddr * addr, socklen_t addrlen, int flags){
    struct file *file, *newfile;
    struct socket *sock, *server;
    int fd;

    // what socket are we trying to connect to?
    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;

    // accept has to block until queue is not NULL
    acquire(&sock->lock);
    while (sock->accept_queue == NULL){
        if (file->flags & SOCK_NONBLOCK){
            release(&sock->lock);
            return -EWOULDBLOCK;
        } else {
            if  (myproc()->killed || myproc()->sigpending){
                release(&sock->lock);
                return -EAGAIN;
            }
            sleep(&sock->accept_queue, &sock->lock);
        }
    }
    release(&sock->lock);

    // should bounds check here... server might be null if accept was called really weirdly
    acquire(&sock->lock);
    server = sock->accept_queue;
    sock->accept_queue = server->next;
    server->next = NULL;
    release(&sock->lock);

    switch (addr->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
        case PF_SECURITY:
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

            if (addr){
                struct sockaddr_un *un = (struct sockaddr_un *)addr;
                un->sun_family = AF_LOCAL;
                strncpy(un->sun_path, server->sun_path, DIRSIZ);
                if (addrlen)
                    addrlen = sizeof(struct sockaddr_un);
            }
            return fd;
        default:
            debug("sock_accept: I don't know family name %d\n", addr->sa_family);
            return -EAFNOSUPPORT;
    }
    return 0;
}

int sock_getsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len){
    return 0;
}

int sock_setsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len){
    return 0;
}

// fancy wrappers for sending data
int sock_recv(int sockfd, void *buf, size_t len, int flags, struct sockaddr *dest_addr, int addrlen){
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    if (sock->state != SS_CONNECTED)
        return -ENOTCONN;

    return pipe_read(sock->recv, buf, len, file->flags);
}

int sock_sendto(int sockfd, void *buf, size_t len, int flags, struct sockaddr *dest_addr, int addrlen){
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    if (sock->state != SS_CONNECTED)
        return -ENOTCONN;

    return pipe_write(sock->send, buf, len, file->flags);
}

// TODO: this too
int sock_sendmsg(int fd, struct msghdr *msg, int flags){
    int total = 0;

    for (int i = 0; i < msg->msg_iovlen; i++) {
        int n = sock_sendto(fd, msg->msg_iov[i].iov_base, msg->msg_iov[i].iov_len, flags, msg->msg_name, msg->msg_namelen);
        if (n < 0)
            return n;

        total += n;
    }

    return total;
}

// TODO: this was hacked together at a solid 2:00 AM, definitely not correct
int sock_recvmsg(int fd, struct msghdr *msg, int flags){
    int total = 0;

    for (int i = 0; i < msg->msg_iovlen; i++){
        int n = sock_recv(fd, msg->msg_iov[i].iov_base, msg->msg_iov[i].iov_len, flags, msg->msg_name, (int)&msg->msg_namelen);
        if (n < 0)
            return n;

        total += n;

        if ((size_t)n < msg->msg_iov[i].iov_len)
            break; // EOF / partial read
    }

    return total;
}

int socket_read(struct file *f, char *addr, int n){
    if (f->sock->recv == NULL)
        return -ENOTCONN;
    return pipe_read(f->sock->recv, addr, n, f->flags);
}

int socket_write(struct file *f, char *addr, int n){
    if (f->sock->send == NULL)
        return -ENOTCONN;
    return pipe_write(f->sock->send, addr, n, f->flags);
}

int sock_shutdown(int sockfd, int how){
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    sock_release(sock);
    return 0;
}

// probably not correct-ish but whatever
void sock_release(struct socket * sock){
    if (sock != NULL){
        sock->state = SS_FREE;
        wakeup(&sock->lock);
    }
}

void sock_init(void){
    struct socket * sock;

    for (sock = sockets; sock <= last_socket; ++sock){
        sock->state = SS_FREE;
        initlock(&sock->lock, "socket");
    }
}

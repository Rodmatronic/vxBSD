/*
 * socket file operations. each socket acts as
 * an endpoint for communication, currently
 * only supports UNIX file sockets.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/file.h>
#include <kernel/errno.h>
#include <kernel/stat.h>
#include <net/socket.h>

extern int errno;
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
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    sock->sa_family = umyaddr->sa_family;
    switch (sock->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
            return sock_bind_unix(sock, umyaddr, addrlen);
        default:
           debug("sock_bind: I don't know family name %d\n", sock->sa_family);
           return -EAFNOSUPPORT;
    }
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
    struct file *file;
    struct socket *sock;

    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;
    switch (umyaddr->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
            return sock_connect_unix(sock, umyaddr, addrlen);
        default:
           debug("sock_connect: I don't know family name %d\n", umyaddr->sa_family);
           return -EAFNOSUPPORT;
    }
}

// return a new non-listening socket from accepting queue
int sock_accept4(int sockfd, struct sockaddr * umyaddr, socklen_t addrlen, int flags){
    struct file *file;
    struct socket *sock, *server;

    // what socket are we trying to connect to?
    if (verify_fd(sockfd) == false || (file = myproc()->ofile[sockfd]) == 0)
        return -EBADF;
    if (file->type != FD_SOCKET)
        return -ENOTSOCK;
    sock = file->sock;

    // accept has to block until queue is not NULL
    acquire(&sock->lock);
    while (sock->accept_queue == NULL){
        /*if (file->flags & SOCK_NONBLOCK){
            release(&sock->lock);
            return -EWOULDBLOCK;
        } else {*/
            if  (myproc()->killed || myproc()->sigpending){
                release(&sock->lock);
                return -EAGAIN;
            }
            sleep(&sock->accept_queue, &sock->lock);
        //}
    }

    server = sock->accept_queue;
    sock->accept_queue = server->next;
    server->next = NULL;
    release(&sock->lock);

    switch (server->sa_family){
        case PF_UNSPEC:
        case AF_UNIX:
        case PF_SECURITY:
           return sock_accept_unix(server, umyaddr, addrlen, flags);
        default:
            debug("sock_accept: I don't know family name %d\n", umyaddr->sa_family);
            return -EAFNOSUPPORT;
    }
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

/*
 * initialize default state for all sockets
 */
void sock_init(void){
    struct socket * sock;

    for (sock = sockets; sock <= last_socket; ++sock){
        sock->state = SS_FREE;
        initlock(&sock->lock, "socket");
    }
}

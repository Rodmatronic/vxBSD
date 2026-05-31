/*
 * networking is based on Linux 1.0
 */

#include <types.h>
#include <defs.h>
#include <proc.h>
#include <fs.h>
#include <file.h>
#include <socket.h>
#include <errno.h>
#include <param.h>
#include <stat.h>

struct socket sockets[NSOCKETS];
struct proto_ops *pops[NPROTO];

struct socket * sock_alloc(int wait){
    struct socket *sock;
    struct file *f;

    while (1){
        cli();
        for (sock = sockets; sock <= last_socket; ++sock){
            if (sock->state == SS_FREE){
                sock->state = SS_UNCONNECTED;
                sti();
                sock->flags = 0;
                sock->ops = NULL;
                sock->data = NULL;
                sock->conn = NULL;
                sock->iconn = NULL;
                sock->flags = SO_ACCEPTCON;
                if (!(f = file_alloc())){
                    printf("sock_alloc: no more files\n");
                    sock->state = SS_FREE;
                    return NULL;
                }
                f->ip = NULL;
                f->readable = 1;
                f->writable = 1;
                f->type = FD_SOCKET;
                SOCK_INODE(sock) = f->ip;
                SOCK_INODE(sock)->mode = S_IFSOCK;
                SOCK_INODE(sock)->uid = myproc()->euid;
                SOCK_INODE(sock)->gid = myproc()->egid;
                SOCK_INODE(sock)->socket = sock;
                return sock;
            }
        }
    }
}

struct socket * sockfd_lookup(int fd){
    struct file *file = myproc()->ofile[fd];

    if (verify_fd(fd))
        return NULL;

    return (file->ip->socket);
}

int socket_connect(int fd, struct sockaddr * addr, int len){
    struct socket * sock;

    printf("[%d] net: connecting socket %d\n", myproc()->pid, fd);

    if (!(sock = sockfd_lookup(fd)))
        return -ENOTSOCK;
    switch(sock->state){
        case SS_UNCONNECTED:
            break;
        case SS_CONNECTED:  // socket is already connected
            return -EISCONN;
        case SS_CONNECTING: // already connected
            break;
        default:    // shouldn't be this
            return -EINVAL;
    }

    return 0;
}

int socket_bind(int fd, struct sockaddr *umyaddr, int addrlen){
    struct socket * sock;
   // int i;

    printf ("socket_bind: fd %d\n", fd);

    if (verify_fd(fd))
        return -EBADF;

    if (!(sock = sockfd_lookup(fd)))
        return -ENOTSOCK;
    return 0;
}

int socket_accept(int fd, struct sockaddr * upeer_sockaddr, int * upeer_addrlen){
    struct socket *sock, *newsock;

    printf("[%d] net: accepting socket %d\n", myproc()->pid, fd);

    if (!(sock = sockfd_lookup(fd)))
        return -ENOTSOCK;

    if (sock->state != SS_UNCONNECTED){
        return -EINVAL;
    }
    if (!(newsock = sock_alloc(0))) {
        printf("NET: sock_accept: no more sockets\n");
        return(-EAGAIN);
    }
    newsock->type = sock->type;
    newsock->ops = sock->ops;
    if (!(sock->flags & SO_ACCEPTCON)){
        printf("sock_accept: socket is not accepting connections\n");
        return -EINVAL;
    }
    return fd;
}

int socket_read(struct file *f, char *addr, int n){
    return n;
}

void socket_init(void){
    struct socket *sock;
    int i;

    // Release all sockets
    for (sock = sockets; sock <= last_socket; ++sock)
        sock->state = SS_FREE;

    // Initialize all address (porotocol) families.
    for (i = 0; i < NPROTO; ++i)
        pops[i] = NULL;
}

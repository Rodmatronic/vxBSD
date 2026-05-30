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

                if (!(f = file_alloc())){
                    if (f)
                        file_close(f);
                    printf("sock_alloc: no more files\n");
                    sock->state = SS_FREE;
                    return NULL;
                }
                f->readable = 1;
                f->writable = 1;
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

    printf("[%d] net: connecting socket %d\n", myproc()->pid ,fd);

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

int socket_accept(int fd, struct sockaddr * upeer_sockaddr, int * upeer_addrlen){
   // struct file *file = myproc()->ofile[fd];

    //if (verify_fd(fd))
        //return -EBADF;

    printf("[%d] net: accepting socket %d\n", myproc()->pid, fd);
    //if (file->sock->state != SS_UNCONNECTED){
    //    return -EINVAL;
    //}
    /*if (!(file->sock->flags & SO_ACCEPTCON)){
        return -EINVAL;
    }*/
    return fd;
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

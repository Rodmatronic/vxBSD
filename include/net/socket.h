// socket defs

#ifndef _SOCKET_H
#define _SOCKET_H

#include <kernel/wait.h>

#define SYS_SOCKET      1               /* sys_socket(2)                */
#define SYS_BIND        2               /* sys_bind(2)                  */
#define SYS_CONNECT     3               /* sys_connect(2)               */
#define SYS_LISTEN      4               /* sys_listen(2)                */
#define SYS_ACCEPT      5               /* sys_accept(2)                */
#define SYS_GETSOCKNAME 6               /* sys_getsockname(2)           */
#define SYS_GETPEERNAME 7               /* sys_getpeername(2)           */
#define SYS_SOCKETPAIR  8               /* sys_socketpair(2)            */
#define SYS_SEND        9               /* sys_send(2)                  */
#define SYS_RECV        10              /* sys_recv(2)                  */
#define SYS_SENDTO      11              /* sys_sendto(2)                */
#define SYS_RECVFROM    12              /* sys_recvfrom(2)              */
#define SYS_SHUTDOWN    13              /* sys_shutdown(2)              */
#define SYS_SETSOCKOPT  14              /* sys_setsockopt(2)            */
#define SYS_GETSOCKOPT  15              /* sys_getsockopt(2)            */

#define SO_ACCEPTCON	(1<<16)		/* performed a listen		*/
#define last_socket	(sockets + NSOCKETS - 1)

typedef unsigned int    sa_family_t;    // address family
typedef uint32_t        socklen_t;      // socket length

typedef enum {
    SS_FREE = 0,                          /* not allocated                */
    SS_UNCONNECTED,                       /* unconnected to any socket    */
    SS_CONNECTING,                        /* in process of connecting     */
    SS_CONNECTED,                         /* connected to socket          */
    SS_DISCONNECTING                      /* in process of disconnecting  */
} socket_state;

struct sockaddr {
    sa_family_t sa_family;
    char        sa_data[];    // socket address
};

struct sockaddr_storage {
    sa_family_t ss_family;
};

struct socket {
    short type;             /* SOCK_STREAM, ...             */
    socket_state state;
    long flags;
    struct proto_ops *ops;  /* protocols do most everything */
    void *data;             /* protocol data                */
    struct socket *conn;    /* server socket connected to   */
    struct socket *iconn;   /* incomplete client conn.s     */
    struct socket *next;
    struct wait_queue **wait;   /* ptr to place to wait on      */
    struct inode * inode;
};

#define SOCK_INODE(S)	((S)->inode)

struct proto_ops {
    int   family;

    int   (*create)       (struct socket *sock, int protocol);
    int   (*dup)          (struct socket *newsock, struct socket *oldsock);
    int   (*release)      (struct socket *sock, struct socket *peer);
    int   (*bind)         (struct socket *sock, struct sockaddr *umyaddr,
                           int sockaddr_len);
    int   (*connect)      (struct socket *sock, struct sockaddr *uservaddr,
                           int sockaddr_len, int flags);
    int   (*socketpair)   (struct socket *sock1, struct socket *sock2);
    int   (*accept)       (struct socket *sock, struct socket *newsock,
                           int flags);
    int   (*getname)      (struct socket *sock, struct sockaddr *uaddr,
                           int *usockaddr_len, int peer);
    int   (*read)         (struct socket *sock, char *ubuf, int size,
                           int nonblock);
    int   (*write)        (struct socket *sock, char *ubuf, int size,
                           int nonblock);
    int   (*select)       (struct socket *sock, int sel_type,
                           select_table *wait);
    int   (*ioctl)        (struct socket *sock, unsigned int cmd,
                           unsigned long arg);
    int   (*listen)       (struct socket *sock, int len);
    int   (*send)         (struct socket *sock, void *buff, int len, int nonblock,
                           unsigned flags);
    int   (*recv)         (struct socket *sock, void *buff, int len, int nonblock,
                           unsigned flags);
    int   (*sendto)       (struct socket *sock, void *buff, int len, int nonblock,
                           unsigned flags, struct sockaddr *, int addr_len);
    int   (*recvfrom)     (struct socket *sock, void *buff, int len, int nonblock,
                           unsigned flags, struct sockaddr *, int *addr_len);
    int   (*shutdown)     (struct socket *sock, int flags);
    int   (*setsockopt)   (struct socket *sock, int level, int optname,
                           char *optval, int optlen);
    int   (*getsockopt)   (struct socket *sock, int level, int optname,
                           char *optval, int *optlen);
    int   (*fcntl)        (struct socket *sock, unsigned int cmd,
                           unsigned long arg);
};

int socket_accept(int fd, struct sockaddr * upeer_sockaddr, int * upeer_addrlen);
int socket_bind(int fd, struct sockaddr *umyaddr, int addrlen);
int socket_connect(int fd, struct sockaddr * addr, int len);

struct socket * sock_alloc(int wait);
int socket_read(struct file *f, char *addr, int n);
#endif

// socket defs

#ifndef _SOCKET_H
#define _SOCKET_H

#include <kernel/wait.h>
#include <kernel/spinlock.h>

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

/* Protocol families.  */
#define PF_UNSPEC       0       /* Unspecified.  */
#define PF_LOCAL        1       /* Local to host (pipes and file-domain).  */
#define PF_UNIX         PF_LOCAL /* POSIX name for PF_LOCAL.  */
#define PF_FILE         PF_LOCAL /* Another non-standard name for PF_LOCAL.  */
#define PF_INET         2       /* IP protocol family.  */
#define PF_AX25         3       /* Amateur Radio AX.25.  */
#define PF_IPX          4       /* Novell Internet Protocol.  */
#define PF_APPLETALK    5       /* Appletalk DDP.  */
#define PF_NETROM       6       /* Amateur radio NetROM.  */
#define PF_BRIDGE       7       /* Multiprotocol bridge.  */
#define PF_ATMPVC       8       /* ATM PVCs.  */
#define PF_X25          9       /* Reserved for X.25 project.  */
#define PF_INET6        10      /* IP version 6.  */
#define PF_ROSE         11      /* Amateur Radio X.25 PLP.  */
#define PF_DECnet       12      /* Reserved for DECnet project.  */
#define PF_NETBEUI      13      /* Reserved for 802.2LLC project.  */
#define PF_SECURITY     14      /* Security callback pseudo AF.  */
#define PF_KEY          15      /* PF_KEY key management API.  */
#define PF_NETLINK      16
#define PF_ROUTE        PF_NETLINK /* Alias to emulate 4.4BSD.  */
#define PF_PACKET       17      /* Packet family.  */
#define PF_ASH          18      /* Ash.  */
#define PF_ECONET       19      /* Acorn Econet.  */
#define PF_ATMSVC       20      /* ATM SVCs.  */
#define PF_RDS          21      /* RDS sockets.  */
#define PF_SNA          22      /* Linux SNA Project */
#define PF_IRDA         23      /* IRDA sockets.  */
#define PF_PPPOX        24      /* PPPoX sockets.  */
#define PF_WANPIPE      25      /* Wanpipe API sockets.  */
#define PF_LLC          26      /* Linux LLC.  */
#define PF_IB           27      /* Native InfiniBand address.  */
#define PF_MPLS         28      /* MPLS.  */
#define PF_CAN          29      /* Controller Area Network.  */
#define PF_TIPC         30      /* TIPC sockets.  */
#define PF_BLUETOOTH    31      /* Bluetooth sockets.  */
#define PF_IUCV         32      /* IUCV sockets.  */
#define PF_RXRPC        33      /* RxRPC sockets.  */
#define PF_ISDN         34      /* mISDN sockets.  */
#define PF_PHONET       35      /* Phonet sockets.  */
#define PF_IEEE802154   36      /* IEEE 802.15.4 sockets.  */
#define PF_CAIF         37      /* CAIF sockets.  */
#define PF_ALG          38      /* Algorithm sockets.  */
#define PF_NFC          39      /* NFC sockets.  */
#define PF_VSOCK        40      /* vSockets.  */
#define PF_KCM          41      /* Kernel Connection Multiplexor.  */
#define PF_QIPCRTR      42      /* Qualcomm IPC Router.  */
#define PF_SMC          43      /* SMC sockets.  */
#define PF_XDP          44      /* XDP sockets.  */
#define PF_MCTP         45      /* Management component transport protocol.  */
#define PF_MAX          46      /* For now..  */

/* Address families.  */
#define AF_UNSPEC       PF_UNSPEC
#define AF_LOCAL        PF_LOCAL
#define AF_UNIX         PF_UNIX
#define AF_FILE         PF_FILE
#define AF_INET         PF_INET
#define AF_AX25         PF_AX25
#define AF_IPX          PF_IPX
#define AF_APPLETALK    PF_APPLETALK
#define AF_NETROM       PF_NETROM
#define AF_BRIDGE       PF_BRIDGE
#define AF_ATMPVC       PF_ATMPVC
#define AF_X25          PF_X25
#define AF_INET6        PF_INET6
#define AF_ROSE         PF_ROSE
#define AF_DECnet       PF_DECnet
#define AF_NETBEUI      PF_NETBEUI
#define AF_SECURITY     PF_SECURITY
#define AF_KEY          PF_KEY
#define AF_NETLINK      PF_NETLINK
#define AF_ROUTE        PF_ROUTE
#define AF_PACKET       PF_PACKET
#define AF_ASH          PF_ASH
#define AF_ECONET       PF_ECONET
#define AF_ATMSVC       PF_ATMSVC
#define AF_RDS          PF_RDS
#define AF_SNA          PF_SNA
#define AF_IRDA         PF_IRDA
#define AF_PPPOX        PF_PPPOX
#define AF_WANPIPE      PF_WANPIPE
#define AF_LLC          PF_LLC
#define AF_IB           PF_IB
#define AF_MPLS         PF_MPLS
#define AF_CAN          PF_CAN
#define AF_TIPC         PF_TIPC
#define AF_BLUETOOTH    PF_BLUETOOTH
#define AF_IUCV         PF_IUCV
#define AF_RXRPC        PF_RXRPC
#define AF_ISDN         PF_ISDN
#define AF_PHONET       PF_PHONET
#define AF_IEEE802154   PF_IEEE802154
#define AF_CAIF         PF_CAIF
#define AF_ALG          PF_ALG
#define AF_NFC          PF_NFC
#define AF_VSOCK        PF_VSOCK
#define AF_KCM          PF_KCM
#define AF_QIPCRTR      PF_QIPCRTR
#define AF_SMC          PF_SMC
#define AF_XDP          PF_XDP
#define AF_MCTP         PF_MCTP
#define AF_MAX          PF_MAX

#define SOCK_NONBLOCK 00004000      /* Atomically mark descriptor(s) as
non-blocking.  */
#define SOCK_CLOEXEC 02000000      /* Atomically set close-on-exec flag for the
new descriptor(s).  */

typedef unsigned short    sa_family_t;    // address family
typedef uint32_t        socklen_t;      // socket length
typedef uint16_t in_port_t;
typedef uint32_t in_addr_t;

typedef enum {
    SS_FREE = 0,                          /* not allocated                */
    SS_UNCONNECTED,                       /* unconnected to any socket    */
    SS_CONNECTING,                        /* in process of connecting     */
    SS_LISTENING,                         /* listening for data           */
    SS_CONNECTED,                         /* connected to socket          */
    SS_DISCONNECTING                      /* in process of disconnecting  */
} socket_state;

struct in_addr { in_addr_t s_addr; };

struct sockaddr_un{
    sa_family_t sun_family;
    char sun_path[108];
};

struct sockaddr_in{
    sa_family_t sin_family;
    in_port_t sin_port;
    struct in_addr sin_addr;
    uint8_t sin_zero[8];
};

struct sockaddr {
    sa_family_t sa_family;
    char        sa_data[];    // socket address
};

struct sockaddr_storage {
    sa_family_t ss_family;
};

struct socket {
    short type;             /* SOCK_STREAM, ...             */
    sa_family_t sa_family;
    socket_state state;
    char sun_path[64];  // HACK: should be the standard size of a file
    long flags;
    struct spinlock lock;
    struct file *file;          /* the file this socket owns    */
    struct socket *peer;        /* connected peer socket        */
    struct socket *accept_queue;/* incoming connections (listener only) */
    struct socket *next;        /* next in accept queue         */
    struct pipe *send;          /* this socket writes here      */
    struct pipe *recv;          /* this socket reads from here  */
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

struct iovec {
    caddr_t iov_base;
    int iov_len;
};

/* Structure describing messages sent by
 *   `sendmsg' and received by `recvmsg'.  */
struct msghdr {
    void *msg_name;             /* Address to send to/receive from.  */
    socklen_t msg_namelen;      /* Length of address data.  */

    struct iovec *msg_iov;      /* Vector of data to send/receive into.  */
    size_t msg_iovlen;          /* Number of elements in the vector.  */

    void *msg_control;          /* Ancillary data (eg BSD filedesc passing). */
    size_t msg_controllen;      /* Ancillary data buffer length.
    !! The type should be socklen_t but the
    definition of the kernel is incompatible
    with this.  */

    int msg_flags;              /* Flags on received message.  */
};


int socket_accept(int fd, struct sockaddr * upeer_sockaddr, int * upeer_addrlen);
int sock_bind(int fd, struct sockaddr *umyaddr, int addrlen);
int sock_listen(int sockfd, int backlog);
int sock_connect(int fd, struct sockaddr *umyaddr, int addrlen);
int sock_accept4(int sockfd, struct sockaddr * addr, socklen_t addrlen, int flags);
int sock_recv(int sockfd, void *buf, size_t len, int flags, struct sockaddr *dest_addr, int addrlen);
int sock_sendto(int sockfd, void *buf, size_t len, int flags, struct sockaddr *dest_addr, int addrlen);
int sock_getsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len);
int sock_setsockopt(int socket, int level, int option_name, const void *option_value, socklen_t option_len);
int sock_shutdown(int sockfd, int how);

int sock_sendmsg(int fd, struct msghdr *msg, int flags);
int sock_recvmsg(int fd, struct msghdr *msg, int flags);

struct socket * sock_alloc(int wait);

int socket_read(struct file *f, char *addr, int n);
int socket_write(struct file *f, char *addr, int n);
void sock_release(struct socket * sock);
void sock_init(void);

int sock_bind_unix(struct socket * sock, struct sockaddr *umyaddr, int addrlen);
int sock_connect_unix(struct socket * sock, struct sockaddr *umyaddr, int addrlen);
int sock_accept_unix(struct socket * server, struct sockaddr *umyaddr, int addrlen, int flags);

#endif

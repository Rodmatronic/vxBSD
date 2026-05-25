// socket defs

#ifndef _SOCKET_H
#define _SOCKET_H

typedef unsigned int    sa_family_t;    // address family
typedef uint32_t        socklen_t;      // socket length

struct sockaddr {
    sa_family_t sa_family;
    char        sa_data[];    // socket address
}

struct sockaddr_storage {
    sa_family_t ss_family;
}

#endif

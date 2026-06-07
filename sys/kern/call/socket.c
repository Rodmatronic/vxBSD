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

/*
 * hoping someone smarter than me can add sockets
 */

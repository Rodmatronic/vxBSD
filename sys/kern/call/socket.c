#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/proc.h>
#include <kernel/fs.h>
#include <kernel/file.h>
#include <net/socket.h>
#include <kernel/errno.h>
#include <kernel/param.h>
#include <kernel/stat.h>

struct socket sockets[NSOCKETS];
struct proto_ops *pops[NPROTO];

/*
 * hoping someone smarter than me can add sockets
 */

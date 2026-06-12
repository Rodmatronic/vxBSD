#ifndef __PIPE_H
#define __PIPE_H

#define PIPESIZE 2048

struct pipe {
    struct spinlock lock;
    char data[PIPESIZE];
    unsigned int nread;	// number of bytes read
    unsigned int nwrite;	// number of bytes written
    int readopen;	// read fd is still open
    int writeopen;	// write fd is still open
};

#endif

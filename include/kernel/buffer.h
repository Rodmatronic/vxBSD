#ifndef _BUF_H
#define _BUF_H

#include <kernel/sleeplock.h>

#define MAX_BUFFER 4096
#define B_VALID 0x2  // buffer has been read from disk
#define B_DIRTY 0x4  // buffer needs to be written to disk

struct buf {
  int flags;
  int block_size;
  unsigned int blockno;
  struct sleeplock lock;
  unsigned int dev; // device we are on
  unsigned int refcnt;
  struct buf *prev; // LRU cache list
  struct buf *next;
  struct buf *qnext; // disk queue
  unsigned char data[MAX_BUFFER];
};

#endif

#ifndef _BUF_H
#define _BUF_H

struct buf {
  int flags;
  unsigned int dev;
  unsigned int blockno;
  struct sleeplock lock;
  unsigned int refcnt;
  struct buf *prev; // LRU cache list
  struct buf *next;
  struct buf *qnext; // disk queue
  u_char data[XV6_BSIZE];
};
#define B_VALID 0x2  // buffer has been read from disk
#define B_DIRTY 0x4  // buffer needs to be written to disk

#endif

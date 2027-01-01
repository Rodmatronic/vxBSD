#ifndef __DEVICES_H
#define __DEVICES_H

int entropy_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int entropy_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);
int framebuffer_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int framebuffer_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);
int ide_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int ide_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);
int mem_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int mem_write(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int pcmouse_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int pcmouse_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);
int serial_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int serial_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);
int tty_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size);
int tty_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size);

#endif

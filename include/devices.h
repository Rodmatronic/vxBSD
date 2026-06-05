#ifndef __DEVICES_H
#define __DEVICES_H


int mem_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int mem_write(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int ide_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int ide_write(int minor, struct inode *ip, char *src, int n, uint32_t off);
int tty_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int tty_write(int minor, struct inode *ip, char *src, int n, uint32_t off);
//int ttyauxread(int minor, struct inode *ip, char *src, int n, uint32_t off);
//int ttyauxwrite(int minor, struct inode *ip, char *src, int n, uint32_t off);
int entropy_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int entropy_write(int minor, struct inode *ip, char *src, int n, uint32_t off);
int serial_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int serial_write(int minor, struct inode *ip, char *src, int n, uint32_t off);
int screen_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int screen_write(int minor, struct inode *ip, char *src, int n, uint32_t off);

#endif

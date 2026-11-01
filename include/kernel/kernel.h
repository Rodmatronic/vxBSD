#include <config/defs_config.h>

#ifndef __KERNEL_H
#define __KERNEL_H

#include <stdarg.h>
#include <kernel/param.h>
#include <kernel/types.h>
#include <kernel/multiboot.h>

// common functions, some from early Linux
#define suser() (myproc()->euid == 0)
#define NELEM(x) (sizeof(x)/sizeof((x)[0])) // number of elements in fixed-size array
#define min(a, b) ((a) < (b) ? (a) : (b))

#define PROBE_OK 0
#define PROBE_FAILED 1

struct buf;
struct context;
struct file;
struct inode;
struct pipe;
struct proc;
struct tty;
struct rtcdate;
struct spinlock;
struct sleeplock;
struct stat;
struct superblock;
struct multiboot_tag_framebuffer;
struct trapframe;

// misc
uint16_t pit_i8253_read(void);

// ansi.c
void        enable_cursor(void);
void        hide_cursor(void);
int         on_display(struct tty* tty);
void        set_cursor(struct tty *tty, int x, int y);
void        update_cursor(struct tty *tty);
void        handle_ansi_clear(struct tty *tty, int param);
void        handle_vga_ansi_sgr(struct tty *tty, int param);
void        handle_vga_ansi_sgr_sequence(struct tty *tty, int params[], int count);
void        termio_putc(struct tty *tty, char c);

// autoconf.c
void autoconf(void);

// bio.c
void		buffer_init(void);
struct buf*     buffer_read(uint32_t, uint32_t);
void		buffer_release(struct buf*);
void		buffer_write(struct buf*);
void		sync(void);

// cmdline.c
int cmdline_apply(void);

// console.c
void		color_change(int);
extern int	current_color;
void		console_init(void);
void		console_putchar(int);
void		debug(const char * fmt, ...);
void		kprintf(const char *format, va_list args);
void		printf(const char *fmt, ...);
void		vprintf(const char *format, va_list args);
void		console_interrupt(int(*)(void));

// exec.c
int		execve(char*, char**, char**);

// file.c
struct file*    file_alloc(void);
void		file_close(struct file*);
struct file*    file_dup(struct file*);
void		file_init(void);
int		file_read(struct file*, char*, int n);
int		file_stat(struct file*, struct stat*);
int		file_write(struct file*, char*, int n);

// fs.c
void        bfree(int dev, uint32_t b);
uint32_t 	bmap(struct inode *ip, uint32_t bn);
int		dirlink(struct inode*, char*, uint32_t);
struct inode*   dirlookup(struct inode*, char*, uint32_t*);
struct inode*   ialloc(uint32_t, short);
struct inode*   idup(struct inode*);
struct inode*   iget(uint32_t dev, uint32_t inum);
void		iinit(int dev);
int		ilock(struct inode*);
void		iput(struct inode*);
void		iunlock(struct inode*);
void		iunlockput(struct inode*);
void		iupdate(struct inode*);
int		namecmp(const char*, const char*);
struct inode*   namei(char*);
struct inode*   namei_at(struct inode *base, char *path);
struct inode*   nameiparent(char*, char*);
struct inode*   nameiparent_at(struct inode * base, char *path, char *name);
int		readi(struct inode*, char*, uint32_t, uint32_t);
void		readsb(int dev, struct superblock *sb);
void		stati(struct inode*, struct stat*);
int		writei(struct inode*, char*, uint32_t, uint32_t);
void		itrunc(struct inode *ip);

// func.c
void        arch_to_name(int, char *);
void cpuid(uint32_t code, uint32_t * a, uint32_t * b, uint32_t * c, uint32_t * d);
int         oct2bin(unsigned char *str, int size);
uint64_t rdtsc(void);
int         readable(struct inode *ip);
uint16_t reverse_uint16(uint16_t x);
int         writeable(struct inode *ip);
uint32_t xorshift32(uint32_t *state);

// ide.c
int		ide_block_write(int minor, struct buf *b);
int		ide_block_read(int minor, struct buf *b);
void		ide_interrupt(void);

// kalloc.c
char*           kalloc(void);
void		kfree(char*);
void		kinit1(void*, void*);
void		kinit2(void*, void*);

// kbd.c
extern int	mouse_enable;
int		getchar(void);

// lapic.c
void		cmostime(struct rtcdate *r);
void		microdelay(int);

// minixfs.c
int			minix_read_super(int dev, struct superblock *sb);

// mmap.c
int         do_mmap(struct file * file, uint32_t addr, uint32_t length, uint32_t prot, uint32_t flags, uint32_t pgoffset);
int         do_munmap(uint32_t addr, uint32_t size);

// pcmouse.c
extern int  sigio_rec;
int         pcmouse_read(int minor, struct inode *ip, char *dst, int n, uint32_t off);
int         pcmouse_write(int minor, struct inode *ip, char *src, int n, uint32_t off);

// machdep.c
void cpu_startup(void);

// multiboot.c
extern char	cmdline[256];
void		multiboot_init(unsigned long);
void		set_memlimit(void);
struct multiboot_tag_framebuffer * get_framebuffer(void);

// mp.c
extern int      ismp;
void		mpinit(void);

// panic.c
void		panic(char *fmt, ...) __attribute__((noreturn));

// picirq.c
void		pic_enable(int);

// pipe.c
int         pipe_alloc(struct file**, struct file**);
struct pipe *pipe_alloc_raw(void);
void        pipe_close(struct pipe*, int);
int         pipe_read(struct pipe*, char*, int, int);
int         pipe_write(struct pipe*, char*, int, int);

// proc.c
int		cpunum(void);
void		exit(int);
struct proc*	find_proc(int, struct proc *parent);
int		fork(void);
int		grow_proc(int);
int		kill(int, int);
void		kill_pgrp(int pgrp, int sig);
struct cpu*     mycpu(void);
struct proc*    myproc(void);
void		pause(void);
void		process_init(void);
void		scheduler(void) __attribute__((noreturn));
void		sched(void);
void		setproc(struct proc*);
void		sleep(void*, struct spinlock*);
void        update_itimers(void);
void		user_init(void);
int         waitpid(int pid, int *status, int options);
void		wakeup(void*);
void		yield(void);

// ramdisk.c
int         ramdisk_block_read(int minor, struct buf *b);
int         ramdisk_block_write(int minor, struct buf *b);

// reboot.c
void		reboot(int arg);

// signal.c
void		dosignal(void);

// swtch.S
void		swtch(struct context**, struct context*);

// spinlock.c
void		acquire(struct spinlock*);
void		getcallerpcs(void*, uint32_t*);
int		holding(struct spinlock*);
void		initlock(struct spinlock*, char*);
void		release(struct spinlock*);
void		pushcli(void);
void		popcli(void);

// sleeplock.c
void		acquiresleep(struct sleeplock*);
void		releasesleep(struct sleeplock*);
int		holdingsleep(struct sleeplock*);
void		initsleeplock(struct sleeplock*, char*);

// string.c
int         isalpha(int c);
int         isdigit(int c);
int         isspace(int c);
int         isupper(int c);
void		itoa(char *, int, long long);
int         memcmp(const void*, const void*, uint32_t);
void*       memmove(void*, const void*, uint32_t);
void*       memset(void*, int, uint32_t);
char*       safestrcpy(char*, const char*, int);
char *strchr(const char *s, int c);
size_t      strcspn(const char *s, const char *c);
int         strlen(const char*);
char*       strncat(char *, char *, int);
int         strncmp(const char*, const char*, uint32_t);
char*       strncpy(char*, const char*, int);
size_t      strspn(const char *s, const char *c);
char*       strtok(char *restrict s, const char *restrict sep);
unsigned long long strtoull(const char *nptr, char **endptr, register int base);
char*       strtok_r(char *restrict s, const char *restrict sep, char **restrict p);
char*       trim_whitespace(char *string);

// sys.c
void		ctrl_alt_del(void);
int         fdalloc(struct file *f);
bool        verify_fd(int);

// sys_ops.c
char*       at_decode_path(int dirfd, char * path, char * new);
struct inode* create(char *path, mode_t type, unsigned int dev);
int         do_access(char * path, mode_t mode);
int         do_chmod(char * path, mode_t mode);
int         do_chown(char * path, uid_t owner, gid_t group);
int         do_open(char * path, mode_t omode, mode_t mode);
int         do_unlink(char * path);
int         isdirempty(struct inode *dp);
int         permission(struct inode * inode,int mask);

// syscall.c
int         argint(int, int*);
int         argptr(int, char**, int);
int         argstr(int, char**);
int         fetchint(uint32_t, int*);
int         fetchstr(uint32_t, char**);
void        syscall(void);

// rtc.c
uint8_t		cmos_read(uint8_t);
time_t		epoch_mktime(void);
extern time_t	system_time;

// trap.c
void		idt_init(void);
void		register_irq(int irq, void (*trap_op)(struct trapframe *tf));
extern uint32_t     ticks;
void		trap_init();
void		tvinit(void);
extern struct	spinlock tickslock;

// tsc.c
uint64_t clock_now_ns(void);
uint64_t clock_to_us(uint64_t);
uint64_t clock_to_ns(uint64_t);

// tty.c
int         change_tty(int);
void        tty_init(void);
int tty_putc(struct tty *, int);
uint8_t     tty_screen_get(struct tty *tty, uint32_t x, uint32_t y);
void        tty_screen_set(struct tty *tty, uint32_t x, uint32_t y, uint8_t c, uint32_t fg, uint32_t bg);
void        tty_sgr(struct tty *, int);

// uart.c
int         num_to_uart(uint16_t num);

// ustar.c
int         ustar_read_super(int dev, struct superblock *sb);

// vesa.c
void        put_pixel(uint32_t x, uint32_t y, uint32_t color);
multiboot_uint32_t get_pixel(uint32_t x, uint32_t y);
void        screen_init(void);
void        vesa_clear_screen(uint32_t bg);
void        vesa_scroll_up(uint16_t lines);
extern void vesa_cursor(struct tty * tty);
void        vesa_putc(uint16_t x, uint16_t y, unsigned char c, uint32_t fg, uint32_t bg);

// vfs.c
char*       DEVTONAME(int);
int         MKNAME(char * dev);
int         NAMETONUM(char * dev);
int		vfs_mount_root(void);
struct superblock * get_superblock(int);

// vm.c
void		segment_init(void);
void		kvm_alloc(void);
pde_t*          setupkvm(void);
char*           uva2ka(pde_t*, char*);
int		allocuvm(pde_t*, uint32_t, uint32_t);
int		deallocuvm(pde_t*, uint32_t, uint32_t);
void		freevm(pde_t*);
void		inituvm(pde_t*, char*, uint32_t);
int		loaduvm(pde_t*, char*, struct inode*, uint32_t, uint32_t);
pde_t*          copyuvm(pde_t*, uint32_t);
void		switchuvm(struct proc*);
void		switchkvm(void);
int		copyout(pde_t*, uint32_t, void*, uint32_t);
void		clearpteu(pde_t *pgdir, char *uva);
uint32_t		mappages(pde_t *pgdir, void *va, uint32_t size, uint32_t pa, int perm);

// vga_text.c
void        vga_putc(struct tty *tty, int c);

// xv6fs.c
int         xv6fs_read_super(int dev, struct superblock *sb);

#endif

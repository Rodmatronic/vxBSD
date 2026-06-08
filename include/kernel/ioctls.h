/*
 * from MUSL
 */

#ifndef _IOCTLS_H
#define _IOCTLS_H

#include <kernel/termios.h>
#include <kernel/tty.h>

#define _IOC(a,b,c,d) ( ((a)<<30) | ((b)<<8) | (c) | ((d)<<16) )
#define _IOC_NONE  0U
#define _IOC_WRITE 1U
#define _IOC_READ  2U

#define _IO(a,b) _IOC(_IOC_NONE,(a),(b),0)
#define _IOW(a,b,c) _IOC(_IOC_WRITE,(a),(b),sizeof(c))
#define _IOR(a,b,c) _IOC(_IOC_READ,(a),(b),sizeof(c))
#define _IOWR(a,b,c) _IOC(_IOC_READ|_IOC_WRITE,(a),(b),sizeof(c))

#define FBIOGET_VSCREENINFO     0x4600
#define FBIOPUT_VSCREENINFO     0x4601
#define FBIOGET_FSCREENINFO     0x4602
#define FBIOGETCMAP             0x4604
#define FBIOPUTCMAP             0x4605
#define FBIOPAN_DISPLAY         0x4606

#define FB_TYPE_PACKED_PIXELS           0       /* Packed Pixels        */
#define FB_TYPE_PLANES                  1       /* Non interleaved planes */
#define FB_TYPE_INTERLEAVED_PLANES      2       /* Interleaved planes   */
#define FB_TYPE_TEXT                    3       /* Text/attributes      */
#define FB_TYPE_VGA_PLANES              4       /* EGA/VGA planes       */
#define FB_TYPE_FOURCC                  5       /* Type identified by a V4L2 FOURCC */

#define FB_VISUAL_MONO01                0       /* Monochr. 1=Black 0=White */
#define FB_VISUAL_MONO10                1       /* Monochr. 1=White 0=Black */
#define FB_VISUAL_TRUECOLOR             2       /* True color   */
#define FB_VISUAL_PSEUDOCOLOR           3       /* Pseudo color (like atari) */
#define FB_VISUAL_DIRECTCOLOR           4       /* Direct color */
#define FB_VISUAL_STATIC_PSEUDOCOLOR    5       /* Pseudo color readonly */
#define FB_VISUAL_FOURCC                6       /* Visual identified by a V4L2 FOURCC */

#define FB_ACTIVATE_NOW         0       /* set values immediately (or vbl)*/
#define FB_ACTIVATE_NXTOPEN     1       /* activate on next open        */
#define FB_ACTIVATE_TEST        2       /* don't set, round up impossible */
#define FB_ACTIVATE_MASK       15
#define FB_ACTIVATE_VBL        16       /* activate values on next vbl  */
#define FB_ACTIVATE_ALL        64       /* change all VCs on this fb    */
#define FB_ACTIVATE_FORCE     128       /* force apply even when no change*/
#define FB_ACTIVATE_INV_MODE  256       /* invalidate videomode */
#define FB_ACTIVATE_KD_TEXT   512       /* for KDSET vt ioctl */

#define FB_SYNC_HOR_HIGH_ACT    1       /* horizontal sync high active  */
#define FB_SYNC_VERT_HIGH_ACT   2       /* vertical sync high active    */
#define FB_SYNC_EXT             4       /* external sync                */
#define FB_SYNC_COMP_HIGH_ACT   8       /* composite sync high active   */
#define FB_SYNC_BROADCAST       16      /* broadcast video timings      */
#define FB_SYNC_ON_GREEN        32      /* sync on green */

#define FB_ACCEL_NONE           0       /* no hardware accelerator      */
#define FB_ACCEL_ATARIBLITT     1       /* Atari Blitter                */
#define FB_ACCEL_AMIGABLITT     2       /* Amiga Blitter                */
#define FB_ACCEL_S3_TRIO64      3       /* Cybervision64 (S3 Trio64)    */
#define FB_ACCEL_NCR_77C32BLT   4       /* RetinaZ3 (NCR 77C32BLT)      */
#define FB_ACCEL_S3_VIRGE       5       /* Cybervision64/3D (S3 ViRGE)  */
#define FB_ACCEL_ATI_MACH64GX   6       /* ATI Mach 64GX family         */
#define FB_ACCEL_DEC_TGA        7       /* DEC 21030 TGA                */
#define FB_ACCEL_ATI_MACH64CT   8       /* ATI Mach 64CT family         */

#define FB_VMODE_NONINTERLACED  0       /* non interlaced */
#define FB_VMODE_INTERLACED     1       /* interlaced   */
#define FB_VMODE_DOUBLE         2       /* double scan */
#define FB_VMODE_ODD_FLD_FIRST  4       /* interlaced: top line first */
#define FB_VMODE_MASK           255
#define FB_VMODE_YWRAP          256     /* ywrap instead of panning     */
#define FB_VMODE_SMOOTH_XPAN    512     /* smooth xpan possible (internally used) */
#define FB_VMODE_CONUPDATE      512     /* don't update x/yoffset       */

/* Interpretation of offset for color fields: All offsets are from the right,
 * inside a "pixel" value, which is exactly 'bits_per_pixel' wide (means: you
 * can use the offset as right argument to <<). A pixel afterwards is a bit
 * stream and is written to video memory as that unmodified.
 *
 * For pseudocolor: offset and length should be the same for all color
 * components. Offset specifies the position of the least significant bit
 * of the palette index in a pixel value. Length indicates the number
 * of available palette entries (i.e. # of entries = 1 << length).
 */
struct fb_bitfield {
	__u32 offset;                   /* beginning of bitfield        */
	__u32 length;                   /* length of bitfield           */
	__u32 msb_right;                /* != 0 : Most significant bit is */
	/* right */
};

struct fb_fix_screeninfo {
	char id[16];                    /* identification string eg "TT Builtin" */
	unsigned long smem_start;       /* Start of frame buffer mem */
	/* (physical address) */
	__u32 smem_len;                 /* Length of frame buffer mem */
	__u32 type;                     /* see FB_TYPE_*                */
	__u32 type_aux;                 /* Interleave for interleaved Planes */
	__u32 visual;                   /* see FB_VISUAL_*              */
	__u16 xpanstep;                 /* zero if no hardware panning  */
	__u16 ypanstep;                 /* zero if no hardware panning  */
	__u16 ywrapstep;                /* zero if no hardware ywrap    */
	__u32 line_length;              /* length of a line in bytes    */
	unsigned long mmio_start;       /* Start of Memory Mapped I/O   */
	/* (physical address) */
	__u32 mmio_len;                 /* Length of Memory Mapped I/O  */
	__u32 accel;                    /* Indicate to driver which     */
	/*  specific chip/card we have  */
	__u16 capabilities;             /* see FB_CAP_*                 */
	__u16 reserved[2];              /* Reserved for future compatibility */
};

struct fb_var_screeninfo {
	__u32 xres;                     /* visible resolution           */
	__u32 yres;
	__u32 xres_virtual;             /* virtual resolution           */
	__u32 yres_virtual;
	__u32 xoffset;                  /* offset from virtual to visible */
	__u32 yoffset;                  /* resolution                   */

	__u32 bits_per_pixel;           /* guess what                   */
	__u32 grayscale;                /* 0 = color, 1 = grayscale,    */
	/* >1 = FOURCC                  */
	struct fb_bitfield red;         /* bitfield in fb mem if true color, */
	struct fb_bitfield green;       /* else only length is significant */
	struct fb_bitfield blue;
	struct fb_bitfield transp;      /* transparency                 */

	__u32 nonstd;                   /* != 0 Non standard pixel format */

	__u32 activate;                 /* see FB_ACTIVATE_*            */

	__u32 height;                   /* height of picture in mm    */
	__u32 width;                    /* width of picture in mm     */

	__u32 accel_flags;              /* (OBSOLETE) see fb_info.flags */

	/* Timing: All values in pixclocks, except pixclock (of course) */
	__u32 pixclock;                 /* pixel clock in ps (pico seconds) */
	__u32 left_margin;              /* time from sync to picture    */
	__u32 right_margin;             /* time from picture to sync    */
	__u32 upper_margin;             /* time from sync to picture    */
	__u32 lower_margin;
	__u32 hsync_len;                /* length of horizontal sync    */
	__u32 vsync_len;                /* length of vertical sync      */
	__u32 sync;                     /* see FB_SYNC_*                */
	__u32 vmode;                    /* see FB_VMODE_*               */
	__u32 rotate;                   /* angle we rotate counter clockwise */
	__u32 colorspace;               /* colorspace for FOURCC-based modes */
	__u32 reserved[4];              /* Reserved for future compatibility */
};


#define TCGETS          0x5401
#define TCSETS          0x5402
#define TCSETSW         0x5403
#define TCSETSF         0x5404
#define TCGETA          0x5405
#define TCSETA          0x5406
#define TCSETAW         0x5407
#define TCSETAF         0x5408
#define TCSBRK          0x5409
#define TCXONC          0x540A
#define TCFLSH          0x540B
#define TIOCEXCL        0x540C
#define TIOCNXCL        0x540D
#define TIOCSCTTY       0x540E
#define TIOCGPGRP       0x540F
#define TIOCSPGRP       0x5410
#define TIOCOUTQ        0x5411
#define TIOCSTI         0x5412
#define TIOCGWINSZ      0x5413
#define TIOCSWINSZ      0x5414
#define TIOCMGET        0x5415
#define TIOCMBIS        0x5416
#define TIOCMBIC        0x5417
#define TIOCMSET        0x5418
#define TIOCGSOFTCAR    0x5419
#define TIOCSSOFTCAR    0x541A
#define FIONREAD        0x541B
#define TIOCINQ         FIONREAD
#define TIOCLINUX       0x541C
#define TIOCCONS        0x541D
#define TIOCGSERIAL     0x541E
#define TIOCSSERIAL     0x541F
#define TIOCPKT         0x5420
#define FIONBIO         0x5421
#define TIOCNOTTY       0x5422
#define TIOCSETD        0x5423
#define TIOCGETD        0x5424
#define TCSBRKP         0x5425
#define TIOCSBRK        0x5427
#define TIOCCBRK        0x5428
#define TIOCGSID        0x5429
#define TIOCGRS485      0x542E
#define TIOCSRS485      0x542F
#define TIOCGPTN        0x80045430
#define TIOCSPTLCK      0x40045431
#define TIOCGDEV        0x80045432
#define TCGETX          0x5432
#define TCSETX          0x5433
#define TCSETXF         0x5434
#define TCSETXW         0x5435
#define TIOCSIG         0x40045436
#define TIOCVHANGUP     0x5437
#define TIOCGPKT        0x80045438
#define TIOCGPTLCK      0x80045439
#define TIOCGEXCL       0x80045440
#define TIOCGPTPEER     0x5441
#define TIOCGISO7816    0x80285442
#define TIOCSISO7816    0xc0285443

#define FIONCLEX        0x5450
#define FIOCLEX         0x5451
#define FIOASYNC        0x5452
#define TIOCSERCONFIG   0x5453
#define TIOCSERGWILD    0x5454
#define TIOCSERSWILD    0x5455
#define TIOCGLCKTRMIOS  0x5456
#define TIOCSLCKTRMIOS  0x5457
#define TIOCSERGSTRUCT  0x5458
#define TIOCSERGETLSR   0x5459
#define TIOCSERGETMULTI 0x545A
#define TIOCSERSETMULTI 0x545B

#define TIOCMIWAIT      0x545C
#define TIOCGICOUNT     0x545D
#define FIOQSIZE        0x5460

#define VT_OPENQRY      0x5600


#define VT_OPENQRY	0x5600	/* find available vt */

struct vt_mode {
	char mode;		/* vt mode */
	char waitv;		/* if set, hang on writes if not active */
	short relsig;		/* signal to raise on release req */
	short acqsig;		/* signal to raise on acquisition */
	short frsig;		/* unused (set to 0) */
};
#define VT_GETMODE	0x5601	/* get mode of active vt */
#define VT_SETMODE	0x5602	/* set mode of active vt */
#define		VT_AUTO		0x00	/* auto vt switching */
#define		VT_PROCESS	0x01	/* process controls switching */
#define		VT_ACKACQ	0x02	/* acknowledge switch */

struct vt_stat {
	unsigned short v_active;	/* active vt */
	unsigned short v_signal;	/* signal to send */
	unsigned short v_state;		/* vt bitmask */
};
#define VT_GETSTATE	0x5603	/* get global vt state info */
#define VT_SENDSIG	0x5604	/* signal to send to bitmask of vts */

#define VT_RELDISP	0x5605	/* release display */

#define VT_ACTIVATE	0x5606	/* make vt active */
#define VT_WAITACTIVE	0x5607	/* wait for vt active */
#define VT_DISALLOCATE	0x5608  /* free memory associated to vt */

struct vt_sizes {
	unsigned short v_rows;		/* number of rows */
	unsigned short v_cols;		/* number of columns */
	unsigned short v_scrollsize;	/* number of lines of scrollback */
};
#define VT_RESIZE	0x5609	/* set kernel's idea of screensize */

struct vt_consize {
	unsigned short v_rows;	/* number of rows */
	unsigned short v_cols;	/* number of columns */
	unsigned short v_vlin;	/* number of pixel rows on screen */
	unsigned short v_clin;	/* number of pixel rows per character */
	unsigned short v_vcol;	/* number of pixel columns on screen */
	unsigned short v_ccol;	/* number of pixel columns per character */
};
#define VT_RESIZEX      0x560A  /* set kernel's idea of screensize + more */
#define VT_LOCKSWITCH   0x560B  /* disallow vt switching */
#define VT_UNLOCKSWITCH 0x560C  /* allow vt switching */
#define VT_GETHIFONTMASK 0x560D  /* return hi font mask */

struct vt_event {
	unsigned int event;
#define VT_EVENT_SWITCH		0x0001	/* Console switch */
#define VT_EVENT_BLANK		0x0002	/* Screen blank */
#define VT_EVENT_UNBLANK	0x0004	/* Screen unblank */
#define VT_EVENT_RESIZE		0x0008	/* Resize display */
#define VT_MAX_EVENT		0x000F
	unsigned int oldev;		/* Old console */
	unsigned int newev;		/* New console (if changing) */
	unsigned int pad[4];		/* Padding for expansion */
};

#define VT_WAITEVENT	0x560E	/* Wait for an event */

struct vt_setactivate {
	unsigned int console;
	struct vt_mode mode;
};

#define VT_SETACTIVATE	0x560F	/* Activate and set the mode of a console */

#define TIOCM_LE        0x001
#define TIOCM_DTR       0x002
#define TIOCM_RTS       0x004
#define TIOCM_ST        0x008
#define TIOCM_SR        0x010
#define TIOCM_CTS       0x020
#define TIOCM_CAR       0x040
#define TIOCM_RNG       0x080
#define TIOCM_DSR       0x100
#define TIOCM_CD        TIOCM_CAR
#define TIOCM_RI        TIOCM_RNG
#define TIOCM_OUT1      0x2000
#define TIOCM_OUT2      0x4000
#define TIOCM_LOOP      0x8000

#define FIOSETOWN       0x8901
#define SIOCSPGRP       0x8902
#define FIOGETOWN       0x8903
#define SIOCGPGRP       0x8904
#define SIOCATMARK      0x8905
#if __LONG_MAX == 0x7fffffff
#define SIOCGSTAMP      _IOR(0x89, 6, char[16])
#define SIOCGSTAMPNS    _IOR(0x89, 7, char[16])
#else
#define SIOCGSTAMP      0x8906
#define SIOCGSTAMPNS    0x8907
#endif

#define KDSETMODE       0x4B3A  /* set text/graphics mode */
#define         KD_TEXT         0x00
#define         KD_GRAPHICS     0x01
#define         KD_TEXT0        0x02    /* obsolete */
#define         KD_TEXT1        0x03    /* obsolete */
#define KDGETMODE       0x4B3B  /* get current mode */

#define KDGKBMODE	0x4B44	/* gets current keyboard mode */
#define KDSKBMODE	0x4B45	/* sets current keyboard mode */

extern int ioctl_get_winsize(struct winsize *ws);
extern int ioctl_get_termios(struct tty *tty, struct termios *termios);
extern int ioctl_set_termios(struct tty *tty, struct termios *termios);
extern int ioctl_fix_screeninfo(struct fb_fix_screeninfo *finfo);
extern int ioctl_var_screeninfo(struct fb_var_screeninfo *vinfo);
extern int ioctl_fill_vstat(struct vt_stat *vt_stat);

#endif

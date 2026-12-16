#ifndef _TYPES_H
#define _TYPES_H

#define _Int64 long long
#define true 1
#define false 0
#define NULL ((void *)0)
#define	UINTPTR_MAX		0xffffffffUL

#ifndef	SIZE_MAX
#define	SIZE_MAX		UINTPTR_MAX
#endif

typedef unsigned short u_short;
typedef unsigned char  u_char;
typedef unsigned long  u_long;

typedef int dev_t;
typedef int uid_t;
typedef int gid_t;
typedef int wchar_t;
typedef unsigned pid_t;
typedef unsigned mode_t;
typedef unsigned int pde_t;
typedef unsigned long size_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned short u_int16_t;
typedef unsigned int uint32_t;
typedef unsigned int u_int32_t;
typedef unsigned long long uint64_t;
typedef long long intmax_t;
typedef long int32_t;
typedef long long int64_t;
typedef int64_t time_t;
typedef _Int64 suseconds_t;
typedef unsigned _Int64 ino_t;
typedef unsigned long uintptr_t;
typedef _Int64 off_t;
typedef unsigned int __u16;
typedef unsigned long __u32;
typedef unsigned long int nfds_t;
#if ARCH==ARCH_X86
    typedef unsigned char bool;
#endif
typedef void * caddr_t;

#endif

/*
 * System call numbers
 *
 * 2026-04-04 rodmatronic
 * mind the warzone going on in here, changing from linux to BSD
 */

#define SYS_exit	1
#define SYS_fork	2
#define SYS_read	3
#define SYS_write	4
#define SYS_open	5
#define SYS_close	6
#define SYS_waitpid	7
#define SYS_creat	8 // old in BSD
#define SYS_link	9
#define SYS_unlink	10
#define SYS_execve	11   // old in BSD
#define SYS_chdir	12
#define SYS_time	13 // TODO: should be fchdir
#define SYS_mknod	14
#define SYS_chmod	15
#define SYS_chown	16
#define SYS_break	17 // TODO
#define SYS_stat	18
#define SYS_lseek	19
#define SYS_getpid	20
#define SYS_mount	21 // TODO
#define SYS_umount	22 // TODO
#define SYS_setuid	23
#define SYS_getuid	24
#define SYS_stime	25    // TODO: should be SYS_geteuid
#define SYS_ptrace	26 // TODO
#define SYS_alarm	27    // TODO: should be SYS_recvmsg
#define SYS_fstat	28    // TODO: should be SYS_sendmsg
#define SYS_pause	29    // TODO: should be SYS_recvfrom
#define SYS_utime	30    // TODO: should be SYS_accept
#define SYS_stty	31    // TODO: should be SYS_getpeername
#define SYS_gtty	32    // TODO: should be SYS_getsockname
#define SYS_access	33
#define SYS_nice	34    // TODO: should be SYS_chflags
#define SYS_ftime	35    // TODO: should be SYS_fchflags
#define SYS_sync	36
#define SYS_kill	37
#define SYS_rename	38    // TODO: should be proper stat
#define SYS_mkdir	39    // TODO: should be SYS_stat
#define SYS_rmdir	40    // TODO: should be SYS_lstat
#define SYS_dup		41
#define SYS_pipe	42
#define SYS_times	43    // TODO: should be SYS_getegid
#define SYS_prof	44    // TODO: rename to profil
#define SYS_brk		45    // TODO: should be SYS_ktrace
#define SYS_setgid	46    // TODO: should be SYS_sigaction
#define SYS_getgid	47
#define SYS_signal	48    // TODO: should be SYS_sigprocmask
#define SYS_geteuid	49    // TODO: should be SYS_getlogin
#define SYS_getegid	50    // TODO: should be SYS_setlogin
#define SYS_acct	51 // TODO
#define SYS_phys	52    // TODO: should be SYS_sigpending
#define SYS_lock	53    // TODO: should be SYS_sigaltstack
#define SYS_ioctl	54
#define SYS_fcntl	55    // TODO: should be SYS_reboot
#define SYS_mpx		56    // TODO: should be SYS_revoke
#define SYS_setpgid	57    // TODO: should be SYS_symlink
#define SYS_ulimit	58    // TODO: should be SYS_readlink
#define SYS_oldolduname	59  // TODO: should be execve
#define SYS_umask	60 // TODO
#define SYS_chroot	61 // TODO
#define SYS_ustat	62    // TODO: should be SYS_fstat
#define SYS_dup2	63    // TODO: should be SYS_getkerninfo
#define SYS_getppid	64    // TODO: should be SYS_getpagesize
#define SYS_getpgrp	65    // TODO: should be SYS_msync
#define SYS_setsid	66    // TODO: should be SYS_vfork
#define SYS_sigaction	67    // TODO: unused in BSD, vread
#define SYS_sgetmask	68    // TODO: unused in BSD, vwrite
#define SYS_ssetmask	69    // TODO: should be SYS_sbrk
#define SYS_setreuid	70    // TODO: should be SYS_sstk
#define SYS_setregid	71    // TODO: should be SYS_mmap
// #define SYS_vadvise  72
// #define SYS_munmap   73
#define SYS_sethostname	74    // TODO: should be SYS_mprotect
// #define SYS_madvise   75
// 76 obsolete in BSD, vhangup
#define SYS_getrusage	77    // obsolete in BSD, vlimit
// #define SYS_mincore  78
// #define SYS_getgroups    79
// #define SYS_setgroups    80
#define SYS_setgroups	81    // TODO: should be SYS_getpgrp
#define SYS_select	82        // TODO: should be SYS_setpgid
#define SYS_symlink	83        // TODO: should be SYS_setitimer
#define SYS_oldlstat	84    // obsolete in BSD, wait
#define SYS_readlink	85    // TODO: should be swapon
// #define SYS_getitimer    86
// #define SYS_gethostname  87
#define SYS_reboot	88        // TODO: should be sethostname
// #define SYS_getdtablesize    89
// #define SYS_dup2 90
#define SYS_munmap	91   // unused in bsd
// #define SYS_fcntl    92
// #define SYS_select   93
#define SYS_fchmod	94   // unused in bsd
// #define SYS_fsync    95
#define SYS_fchown	96   // TODO: should be setpriority
// #define SYS_socket   97
// #define SYS_connect  98
// 99 is obsolete in BSD, accept
// #define SYS_getpriority  100
// 101 is obsolete in BSD, send
//#define SYS_socketcall	102  // obsolete in BSD, recv
// #define SYS_sigreturn    103
#define SYS_setitimer   104
// #define SYS_bind 104
// #define SYS_setsockopt   105
// #define SYS_listen   106
// obsolete vtimes  107
// obsolete sigvec  108
// obsolete sigblock    109
#define SYS_iopl	110    // obsolete in BSD, sigsetmask
#define SYS_vhangup	111    // TODO: should be SYS_sigsuspend
#define SYS_idle	112    // TODO: should be SYS_sigstack
// 113 is old recvmsg
#define SYS_wait4	114    // obsolete in BSD, sendmsg
// obsolete vtrace 115
// #define	SYS_gettimeofday	116
// #define	SYS_getrusage	117
// #define	SYS_getsockopt	118
#define SYS_fsync   118
#define SYS_sigreturn	119   // TODO: should be SYS_resuba
// #define	SYS_readv	120
#define SYS_setdomainname	121   // TODO: should be SYS_writev
#define SYS_uname	122    // TODO: should be SYS_settimeofday
// #define	SYS_fchown	123
// #define	SYS_fchmod	124
// unused recvfrom 125
// #define	SYS_setreuid	126	/* compatibility; still used by libc */
// #define	SYS_setregid	127	/* compatibility; still used by libc */
// #define	SYS_rename	128
// #define	SYS_truncate	129
// #define	SYS_ftruncate	130
// #define	SYS_flock	131
#define SYS_getpgid	132    // TODO: should be SYS_mkfifo
#define SYS_fchdir  133
// #define	SYS_sendto	133
// #define	SYS_shutdown	134
// #define	SYS_socketpair	135
// #define	SYS_mkdir	136
// #define	SYS_rmdir	137
//  #define	SYS_utimes	138
/* 139 is obsolete 4.2 sigreturn */
#define SYS__llseek	140    // TODO: should be SYS_adjtime
#define SYS_getdents	141    // unused in BSD, old getpeername
#define SYS__newselect	142  // TODO: should be SYS_gethostid
// #define	SYS_sethostid	143
// #define	SYS_getrlimit	144
#define SYS_readv	145   // TODO: should be SYS_setrlimit
#define SYS_writev	146   // unused in BSD, old killpg
#define SYS_getsid  147
// #define	SYS_setsid	147
// #define	SYS_quotactl	148
/* 149 is old quota */
/* 150 is old getsockname */
// 151 is unused
// 152 is unused
// 153 is unused
// 154 is unused
// #define	SYS_nfssvc	155
// #define	SYS_getdirentries	156
// #define	SYS_statfs	157
// #define	SYS_fstatfs	158
// #define	SYS_async_daemon	160
// #define	SYS_getfh	161
#define SYS_nanosleep	162   // not in BSD
// 163 is unused
#define SYS_setresuid	164
#define SYS_getresuid	165
#define SYS_poll        168
#define SYS_setresgid	170
// #define	SYS_shmsys	171
#define SYS_getresgid	171   // TODO: should be SYS_shmsys

#define SYS_rt_sigreturn	173   // unused in bsd
#define SYS_rt_sigaction	174   // unused in bsd
#define SYS_rt_sigprocmask	175   // unused in bsd
#define SYS_rt_sigsuspend	179   // unused in bsd
// #define	SYS_setgid	181
// #define	SYS_setegid	182
#define SYS_getcwd	183  // TODO: should be SYS_setreuid

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
// everything below here are numbers unused by BSD
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

#define SYS_vfork	190
#define SYS_ugetrlimit  191
#define SYS_mmap2	192
#define SYS_getuid32	199
#define SYS_getgid32	200
#define SYS_geteuid32	201
#define SYS_getegid32	202
#define SYS_setgroups32	206
#define SYS_fchown32    207
#define SYS_setresuid32	208
#define SYS_getresuid32	209
#define SYS_setresgid32	210
#define SYS_getresgid32	211
#define SYS_chown32	212
#define SYS_setuid32	213
#define SYS_setgid32	214
#define SYS_getdents64	220
#define SYS_fcntl64	221
#define SYS_set_thread_area	243
/*
 * rather large gap
 */
#define SYS_exit_group	252
#define SYS_set_tid_address	258
#define SYS_clock_settime32	264
#define SYS_clock_gettime	265
/*
 * another rather large gap
 */
#define SYS_openat      295
#define SYS_fchownat    298
#define SYS_unlinkat    301
#define SYS_linkat      303
#define SYS_fchmodat    306
#define SYS_faccessat	307
#define SYS_pselect6	308
#define SYS_pipe2	331
#define SYS_prlimit64 340
#define SYS_socket	359
#define SYS_bind    361
#define SYS_connect 362
#define SYS_listen  363
#define SYS_accept4 364
#define SYS_getsockopt	365
#define SYS_setsockopt	366
#define SYS_sendto  369
#define SYS_recvfrom    371
#define SYS_recvmsg 372
#define SYS_shutdown    373
#define SYS_statx	383
/*
 * mind the gap
 */
#define SYS_clock_gettime64	403
#define SYS_clock_settime64	404
#define SYS_faccessat2	439

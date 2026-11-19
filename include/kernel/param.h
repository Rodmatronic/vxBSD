#define NPROC		64	// maximum number of processes
#define KSTACKSIZE	4096	// size of per-process kernel stack
#define NCPU		1	// maximum number of CPUs
#define NOFILE		256	// open files per process
#define NFILE		100	// open files per system
#define NINODE		50	// maximum number of active i-nodes
#define NDEV		255	// maximum major device number
#define MAXARG		100	// max exec arguments
#define MAXOPBLOCKS	10	// max # of blocks any FS op writes
#define NBUF		(MAXOPBLOCKS*3)	// size of disk block cache
#define NTTYS		65	// number of TTYs (last 8 are emulated, 56 normal ttys), last tty is the current tty
#define NETTYS	    8
#define NTRAPS		32
#define NGROUPS		32
#define NOGROUP		(-1)
#define NMOUNT		64
#define NSOCKETS	128
#define NPROTO      16

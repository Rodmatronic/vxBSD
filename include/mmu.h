// This file contains definitions for the
// x86 memory management unit (MMU).

#ifndef _MMU_H
#define _MMU_H

// Eflags register
#define FL_IF           0x00000200      // Interrupt Enable

// Control Register flags
#define CR0_PE          0x00000001      // Protection Enable
#define CR0_WP          0x00010000      // Write Protect
#define CR0_PG          0x80000000      // Paging

#define CR4_PSE         0x00000010      // Page size extension

#define PROT_READ       0x1             /* Page can be read.  */
#define PROT_WRITE      0x2             /* Page can be written.  */
#define PROT_EXEC       0x4             /* Page can be executed.  */
#define PROT_NONE       0x0             /* Page can not be accessed.  */
#define PROT_GROWSDOWN  0x01000000      /* Extend change to start of
growsdown vma (mprotect only).  */
#define PROT_GROWSUP    0x02000000      /* Extend change to start of
growsup vma (mprotect only).  */

/* Sharing types (must choose one and only one of these).  */
#define MAP_SHARED      0x01            /* Share changes */
#define MAP_PRIVATE     0x02            /* Changes are private */
#define MAP_SHARED_VALIDATE 0x03        /* share + validate extension flags */
#define MAP_DROPPABLE   0x08            /* Zero memory under memory pressure. */
#define MAP_FIXED       0x10            /* Interpret addr exactly.  */
#define MAP_FILE        0
#define MAP_ANONYMOUS   0x20            /* Don't use a file.  */
#define MAP_TYPE        0x0f            /* Mask for type of mapping.  */

// various segment selectors.
#define SEG_KCODE 2  // kernel code
#define SEG_KDATA 3  // kernel data+stack
#define SEG_UCODE 4  // user code
#define SEG_UDATA 5  // user data+stack
#define SEG_TSS   6  // this process's task state
#define SEG_TLS   7  // process's thread local storage

// cpu->gdt[NSEGS] holds the above segments.
#define NSEGS     8

#ifndef __ASSEMBLER__
// Segment Descriptor
struct segdesc {
  unsigned int lim_15_0 : 16;  // Low bits of segment limit
  unsigned int base_15_0 : 16; // Low bits of segment base address
  unsigned int base_23_16 : 8; // Middle bits of segment base address
  unsigned int type : 4;       // Segment type (see STS_ constants)
  unsigned int s : 1;          // 0 = system, 1 = application
  unsigned int dpl : 2;        // Descriptor Privilege Level
  unsigned int p : 1;          // Present
  unsigned int lim_19_16 : 4;  // High bits of segment limit
  unsigned int avl : 1;        // Unused (available for software use)
  unsigned int rsv1 : 1;       // Reserved
  unsigned int db : 1;         // 0 = 16-bit segment, 1 = 32-bit segment
  unsigned int g : 1;          // Granularity: limit scaled by 4K when set
  unsigned int base_31_24 : 8; // High bits of segment base address
};

// Normal segment
#define SEG(type, base, lim, dpl) (struct segdesc)    \
{ ((lim) >> 12) & 0xffff, (unsigned int)(base) & 0xffff,      \
  ((unsigned int)(base) >> 16) & 0xff, type, 1, dpl, 1,       \
  (unsigned int)(lim) >> 28, 0, 0, 1, 1, (unsigned int)(base) >> 24 }
#define SEG16(type, base, lim, dpl) (struct segdesc)  \
{ (lim) & 0xffff, (unsigned int)(base) & 0xffff,              \
  ((unsigned int)(base) >> 16) & 0xff, type, 1, dpl, 1,       \
  (unsigned int)(lim) >> 16, 0, 0, 1, 0, (unsigned int)(base) >> 24 }
#endif

#define DPL_USER    0x3     // User DPL

// Application segment type bits
#define STA_X       0x8     // Executable segment
#define STA_W       0x2     // Writeable (non-executable segments)
#define STA_R       0x2     // Readable (executable segments)

// System segment type bits
#define STS_T32A    0x9     // Available 32-bit TSS
#define STS_IG32    0xE     // 32-bit Interrupt Gate
#define STS_TG32    0xF     // 32-bit Trap Gate

// A virtual address 'la' has a three-part structure as follows:
//
// +--------10------+-------10-------+---------12----------+
// | Page Directory |   Page Table   | Offset within Page  |
// |      Index     |      Index     |                     |
// +----------------+----------------+---------------------+
//  \--- PDX(va) --/ \--- PTX(va) --/

// page directory index
#define PDX(va)         (((unsigned int)(va) >> PDXSHIFT) & 0x3FF)

// page table index
#define PTX(va)         (((unsigned int)(va) >> PTXSHIFT) & 0x3FF)

// construct virtual address from indexes and offset
#define PGADDR(d, t, o) ((unsigned int)((d) << PDXSHIFT | (t) << PTXSHIFT | (o)))

// Page directory and page table constants.
#define NPDENTRIES      1024    // # directory entries per page directory
#define NPTENTRIES      1024    // # PTEs per page table
#define PGSIZE          4096    // bytes mapped by a page

#define PTXSHIFT        12      // offset of PTX in a linear address
#define PDXSHIFT        22      // offset of PDX in a linear address

#define PGROUNDUP(sz)  (((sz)+PGSIZE-1) & ~(PGSIZE-1))
#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE-1))

// Page table/directory entry flags.
#define PTE_P           0x001   // Present
#define PTE_W           0x002   // Writeable
#define PTE_U           0x004   // User
#define PTE_PS          0x080   // Page Size
#define PTE_D           0x100   // special device area

// Address in page table or page directory entry
#define PTE_ADDR(pte)   ((unsigned int)(pte) & ~0xFFF)
#define PTE_FLAGS(pte)  ((unsigned int)(pte) &  0xFFF)

#ifndef __ASSEMBLER__
typedef unsigned int pte_t;

// Task state segment format
struct taskstate {
  unsigned int link;         // Old ts selector
  unsigned int esp0;         // Stack pointers and segment selectors
  u_short ss0;        //   after an increase in privilege level
  u_short padding1;
  unsigned int *esp1;
  u_short ss1;
  u_short padding2;
  unsigned int *esp2;
  u_short ss2;
  u_short padding3;
  void *cr3;         // Page directory base
  unsigned int *eip;         // Saved state from last task switch
  unsigned int eflags;
  unsigned int eax;          // More saved state (registers)
  unsigned int ecx;
  unsigned int edx;
  unsigned int ebx;
  unsigned int *esp;
  unsigned int *ebp;
  unsigned int esi;
  unsigned int edi;
  u_short es;         // Even more saved state (segment selectors)
  u_short padding4;
  u_short cs;
  u_short padding5;
  u_short ss;
  u_short padding6;
  u_short ds;
  u_short padding7;
  u_short fs;
  u_short padding8;
  u_short gs;
  u_short padding9;
  u_short ldt;
  u_short padding10;
  u_short t;          // Trap on task switch
  u_short iomb;       // I/O map base address
};

// Gate descriptors for interrupts and traps
struct gatedesc {
  unsigned int off_15_0 : 16;   // low 16 bits of offset in segment
  unsigned int cs : 16;         // code segment selector
  unsigned int args : 5;        // # args, 0 for interrupt/trap gates
  unsigned int rsv1 : 3;        // reserved(should be zero I guess)
  unsigned int type : 4;        // type(STS_{IG32,TG32})
  unsigned int s : 1;           // must be 0 (system)
  unsigned int dpl : 2;         // descriptor(meaning new) privilege level
  unsigned int p : 1;           // Present
  unsigned int off_31_16 : 16;  // high bits of offset in segment
};

// Set up a normal interrupt/trap gate descriptor.
// - istrap: 1 for a trap (= exception) gate, 0 for an interrupt gate.
//   interrupt gate clears FL_IF, trap gate leaves FL_IF alone
// - sel: Code segment selector for interrupt/trap handler
// - off: Offset in code segment for interrupt/trap handler
// - dpl: Descriptor Privilege Level -
//        the privilege level required for software to invoke
//        this interrupt/trap gate explicitly using an int instruction.
#define SETGATE(gate, istrap, sel, off, d)                \
{                                                         \
  (gate).off_15_0 = (unsigned int)(off) & 0xffff;                \
  (gate).cs = (sel);                                      \
  (gate).args = 0;                                        \
  (gate).rsv1 = 0;                                        \
  (gate).type = (istrap) ? STS_TG32 : STS_IG32;           \
  (gate).s = 0;                                           \
  (gate).dpl = (d);                                       \
  (gate).p = 1;                                           \
  (gate).off_31_16 = (unsigned int)(off) >> 16;                  \
}

#endif
#endif

// See MultiProcessor Specification Version 1.[14]

#ifndef _MP_H
#define _MP_H

struct mp {             // floating pointer
  u_char signature[4];           // "_MP_"
  void *physaddr;               // phys addr of MP config table
  u_char length;                 // 1
  u_char specrev;                // [14]
  u_char checksum;               // all bytes must add up to 0
  u_char type;                   // MP system config type
  u_char imcrp;
  u_char reserved[3];
};

struct mpconf {         // configuration table header
  u_char signature[4];           // "PCMP"
  u_short length;                // total table length
  u_char version;                // [14]
  u_char checksum;               // all bytes must add up to 0
  u_char product[20];            // product id
  unsigned int *oemtable;               // OEM table pointer
  u_short oemlength;             // OEM table length
  u_short entry;                 // entry count
  unsigned int *lapicaddr;              // address of local APIC
  u_short xlength;               // extended table length
  u_char xchecksum;              // extended table checksum
  u_char reserved;
};

struct mpproc {         // processor table entry
  u_char type;                   // entry type (0)
  u_char apicid;                 // local APIC id
  u_char version;                // local APIC verison
  u_char flags;                  // CPU flags
    #define MPBOOT 0x02           // This proc is the bootstrap processor.
  u_char signature[4];           // CPU signature
  unsigned int feature;                 // feature flags from CPUID instruction
  u_char reserved[8];
};

struct mpioapic {       // I/O APIC table entry
  u_char type;                   // entry type (2)
  u_char apicno;                 // I/O APIC id
  u_char version;                // I/O APIC version
  u_char flags;                  // I/O APIC flags
  unsigned int *addr;                  // I/O APIC address
};

// Table entry types
#define MPPROC    0x00  // One per processor
#define MPBUS     0x01  // One per bus
#define MPIOAPIC  0x02  // One per I/O APIC
#define MPIOINTR  0x03  // One per bus interrupt source
#define MPLINTR   0x04  // One per system interrupt source

#endif

#include <config/defs_config.h>

/*
 * kernel configuration
 */

//#define DIAGNOSTIC // slows system for extra debugging help (don't use with gdb!)
#define DEBUG_PORT 0x3f8 // serial port to export diagnostic information to
#define ARCH ARCH_I386 // target platform

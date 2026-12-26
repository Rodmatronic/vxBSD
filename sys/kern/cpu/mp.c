/*
 * TODO: SMP later, not today.
 */

#include <kernel/types.h>
#include <kernel/mp.h>
#include <kernel/proc.h>

struct cpu cpus[NCPU];

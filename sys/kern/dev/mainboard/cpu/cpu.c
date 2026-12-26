#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/var.h>
#include <version.h>

int cpu_probe(int minor){
	if (minor != 0) // will be changed for SMP
		return PROBE_FAILED;
	return PROBE_OK;
}

void cpu_attach(int minor){
	// TODO: are all the cpu name shenanigans
	// really worth it? clean up or remove.
#if ARCH == ARCH_X86

	uint32_t registers[12];
	char brand_string[49], vendor_string[13];

	segment_init();	// Segment descriptors

	cpuid(0x80000000, &registers[0], &registers[1], &registers[2], &registers[3]);

	if (registers[0] < 0x80000004)
		return;   // not supported

	// fetch cpu vendor name
	cpuid(0, &registers[0], &registers[1], &registers[2], &registers[3]);
	memmove(vendor_string+0, &registers[1], 4);
	memmove(vendor_string+4, &registers[3], 4);
	memmove(vendor_string+8, &registers[2], 4);
	vendor_string[12] = '\0';

	// fetch cpu brand name
	cpuid(0x80000002, &registers[0], &registers[1], &registers[2], &registers[3]);
	cpuid(0x80000003, &registers[4], &registers[5], &registers[6], &registers[7]);
	cpuid(0x80000004, &registers[8], &registers[9], &registers[10], &registers[11]);

	// should already be null-terminated
	memmove(brand_string, registers, sizeof(registers));
	safestrcpy(vars.cpu, trim_whitespace(brand_string), sizeof(brand_string));
	printf(" %s model %s", vendor_string, vars.cpu);

	vars.clocksource = CLOCKSOURCE_NONE; // no cpu clocksource (yet)

#endif
}
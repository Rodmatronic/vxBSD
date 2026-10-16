#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/traps.h>
#include <config/config.h>

int cpu_probe(int minor){
	if (minor != 0) // will be changed for SMP
		return PROBE_FAILED;
	return PROBE_OK;
}

void cpu_attach(int minor){
	uint32_t registers[12];
	char brand_string[49];

	cpuid(0x80000000, &registers[0], &registers[1], &registers[2], &registers[3]);

	if (registers[0] < 0x80000004)
		return;   // not supported

	printf(" pentium+");

	// fetch cpu brand name
	cpuid(0x80000002, &registers[0], &registers[1], &registers[2], &registers[3]);
	cpuid(0x80000003, &registers[4], &registers[5], &registers[6], &registers[7]);
	cpuid(0x80000004, &registers[8], &registers[9], &registers[10], &registers[11]);

	// should already be null-terminated
	memmove(brand_string, registers, sizeof(registers));
	safestrcpy(config.cpu, trim_whitespace(brand_string), sizeof(brand_string));
	printf(" model %s", config.cpu);

	config.clocksource = CLOCKSOURCE_NONE; // no cpu clocksource (yet)
}

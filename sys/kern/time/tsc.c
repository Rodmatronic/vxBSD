/*
 * Granular timekeeping using the TSC
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>

uint64_t tsc_freq_hz = 0;
uint64_t tsc_offset = 0;
uint64_t tsc_realtime = 0;

uint64_t rdtsc(void){
    uint64_t ret;
    asm volatile ( "rdtsc" : "=A"(ret) );
    return ret;
}

// calibrate the TSC using the stable clocksource provided by the PIT
void tsc_init(void){
calibrate:
	uint64_t tsc_start = 0, tsc_end = 0;

	outb(0x61, (inb(0x61) & ~0x02) | 0x01);
	outb(0x43, 0xB0);
	outb(0x42, 0x9B);	// Low byte
	outb(0x42, 0x2E);	// High byte

	tsc_start = rdtsc();

	// Wait for PIT to count down
	while(!(inb(0x61) & 0x20));
	tsc_end = rdtsc();
	tsc_freq_hz = (tsc_end - tsc_start) * 100;

	tsc_offset = rdtsc();

	if (tsc_freq_hz == 0) // happened to calibrate at a bad time so try again.
		goto calibrate; // sorry for interrupting you tsc

	printf(" @ %dMHz", (tsc_freq_hz / 1000000));
	debug("\ntsc_freq_hz  : %lld\n", tsc_freq_hz);
	debug("tsc_offset   : %lld\n", tsc_offset);
	debug("tsc_realtime : %lld\n", tsc_realtime);
}

uint64_t tsc_to_us(uint64_t tsc){
	return ((tsc - tsc_offset) * 1000000LL) / tsc_freq_hz;
}

uint64_t tsc_to_ns(uint64_t tsc){
	return ((tsc - tsc_offset) * 1000000000LL) / tsc_freq_hz;
}

uint64_t tsc_now_ns(void){
	return (rdtsc() / (tsc_freq_hz / 1000000ULL)) * 1000ULL;
}

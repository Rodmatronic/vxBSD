/*
 * Granular timekeeping using the TSC
 * only available on pentiums and above
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/x86.h>
#include <driver/module.h>
#include <config/config.h>

int tsc_probe(int minor){
	uint32_t registers[3];
        if (minor != 0)
                return PROBE_FAILED;
        cpuid(0x80000000, &registers[0], &registers[1], &registers[2], &registers[3]);
        if (registers[0] < 0x80000004)
                return PROBE_FAILED;   // not supported (older than pentium)

        return PROBE_OK;
}


// calibrate the TSC using the stable clocksource provided by the PIT
// assumes existence of the PIT
void tsc_attach(int minor){
	config.clocksource = CLOCKSOURCE_TSC;
	config.raw_clock_freq_hz = 0;
	config.raw_clock_offset = 0;
	config.raw_clock_realtime = 0;
calibrate:
        uint64_t tsc_start = 0, tsc_end = 0;

        // PIT setup
        outb(0x61, (inb(0x61) & ~0x02) | 0x01); // disable pc-speaker gate
        outb(0x43, 0xB0); // issue command PIT (one-shot 16-bit binary)
        outb(0x42, 0x9B); // low byte to 1st r/w port 
        outb(0x42, 0x2E); // high byte to 2nd r/w port

        tsc_start = rdtsc();

        // Wait for PIT to count down
        while(!(inb(0x61) & 0x20));
        tsc_end = rdtsc();
        config.raw_clock_freq_hz = (tsc_end - tsc_start) * 100;

        config.raw_clock_offset = rdtsc();

        if (config.raw_clock_freq_hz == 0) // happened to calibrate at a bad time so try again.
                goto calibrate; // sorry for interrupting you tsc

        printf(" @ %dMHz", (config.raw_clock_freq_hz / 1000000));
        debug("\nraw_clock_freq_hz  : %lld\n", config.raw_clock_freq_hz);
        debug("raw_clock_offset   : %lld\n", config.raw_clock_offset);
        debug("raw_clock_realtime : %lld\n", config.raw_clock_realtime);
}

uint64_t clock_to_us(uint64_t tsc){
	return ((tsc - config.raw_clock_offset) * 1000000LL) / config.raw_clock_freq_hz;
}

uint64_t clock_to_ns(uint64_t tsc){
	return ((tsc - config.raw_clock_offset) * 1000000000LL) / config.raw_clock_freq_hz;
}

/*
 * entropy pool.
 *
 * TODO: overkill, not hardware independant,
 * doing too much.
 */

#include <kernel/types.h>
#include <kernel/kernel.h>
#include <kernel/errno.h>
#include <kernel/x86.h>

uint32_t rng_state;

// very simple entropy
int entropy(char *dst, int n){
	uint32_t entropy = pit_i8253_read();
	rng_state ^= entropy; // Mix entropy into existing state

	uint32_t *buf32 = (uint32_t*)dst;
	int num_words = n / sizeof(uint32_t), remainder = n % sizeof(uint32_t);

	for (int i = 0; i < num_words; i++)
		buf32[i] = xorshift32(&rng_state);

	uint32_t val = xorshift32(&rng_state);
	char *tail = (char*)(buf32 + num_words);
	for (int i = 0; i < remainder; i++)
		tail[i] = (val >> (i * 8)) & 0xFF;

	return n;
}

int entropy_read(int minor, struct inode *ip, char *dst, int n, uint32_t off, int block_size){
	switch (minor){
		case 0: // random/urandom
			return entropy(dst, n);
		default:
			return -ENXIO;
	}
}

int entropy_write(int minor, struct inode *ip, char *src, int n, uint32_t off, int block_size){
	switch (minor){
		case 0: // random/urandom
			return n;	// the number should be added to the entropy pool, but whatever
		default:
			return -ENXIO;
	}
}

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "bloom_filter.h"

// Fast hash functions for bloom filter
// Using FNV-1a variants with different seeds for independent hash functions

static inline u64 hash_fnv1a_64(const u8 *data, size_t len, u64 seed)
{
	u64 hash = 0xcbf29ce484222325ULL ^ seed;
	for (size_t i = 0; i < len; i++) {
		hash ^= data[i];
		hash *= 0x100000001b3ULL;
	}
	return hash;
}

static inline u32 hash_murmur3_32(const u8 *data, size_t len, u32 seed)
{
	u32 h = seed;
	const u32 c1 = 0xcc9e2d51;
	const u32 c2 = 0x1b873593;
	
	const size_t nblocks = len / 4;
	const u32 *blocks = (const u32 *)data;
	
	for (size_t i = 0; i < nblocks; i++) {
		u32 k = blocks[i];
		k *= c1;
		k = (k << 15) | (k >> 17);
		k *= c2;
		h ^= k;
		h = (h << 13) | (h >> 19);
		h = h * 5 + 0xe6546b64;
	}
	
	const u8 *tail = data + nblocks * 4;
	u32 k = 0;
	switch (len & 3) {
		case 3: k ^= tail[2] << 16; // fallthrough
		case 2: k ^= tail[1] << 8;  // fallthrough
		case 1: k ^= tail[0];
			k *= c1;
			k = (k << 15) | (k >> 17);
			k *= c2;
			h ^= k;
	}
	
	h ^= len;
	h ^= h >> 16;
	h *= 0x85ebca6b;
	h ^= h >> 13;
	h *= 0xc2b2ae35;
	h ^= h >> 16;
	
	return h;
}

int bloom_init(bloom_filter_t *bf)
{
	bf->bits = (u8 *)calloc(BLOOM_FILTER_BYTES, 1);
	if (!bf->bits)
		return -1;
	bf->size_bits = BLOOM_FILTER_SIZE;
	bf->count = 0;
	return 0;
}

void bloom_free(bloom_filter_t *bf)
{
	if (bf->bits) {
		free(bf->bits);
		bf->bits = NULL;
	}
}

void bloom_add(bloom_filter_t *bf, const u8 *data, size_t len)
{
	// Use different hash functions by varying seeds
	for (int i = 0; i < BLOOM_HASH_COUNT; i++) {
		u64 hash;
		if (i < 4) {
			hash = hash_fnv1a_64(data, len, (u64)i * 0x9e3779b97f4a7c15ULL);
		} else {
			hash = hash_murmur3_32(data, len, (u32)(i * 0x7feb352d));
		}
		
		size_t bit_pos = hash % bf->size_bits;
		size_t byte_pos = bit_pos / 8;
		size_t bit_offset = bit_pos % 8;
		
		bf->bits[byte_pos] |= (1 << bit_offset);
	}
	bf->count++;
}

int bloom_check(bloom_filter_t *bf, const u8 *data, size_t len)
{
	// Check all hash functions - if any bit is not set, definitely not present
	for (int i = 0; i < BLOOM_HASH_COUNT; i++) {
		u64 hash;
		if (i < 4) {
			hash = hash_fnv1a_64(data, len, (u64)i * 0x9e3779b97f4a7c15ULL);
		} else {
			hash = hash_murmur3_32(data, len, (u32)(i * 0x7feb352d));
		}
		
		size_t bit_pos = hash % bf->size_bits;
		size_t byte_pos = bit_pos / 8;
		size_t bit_offset = bit_pos % 8;
		
		if (!(bf->bits[byte_pos] & (1 << bit_offset))) {
			return 0;  // Definitely not present
		}
	}
	
	return 1;  // Possibly present
}

void bloom_clear(bloom_filter_t *bf)
{
	memset(bf->bits, 0, BLOOM_FILTER_BYTES);
	bf->count = 0;
}

double bloom_false_positive_rate(bloom_filter_t *bf)
{
	// FPR = (1 - e^(-k*n/m))^k
	// where k = hash functions, n = elements, m = bits
	if (bf->count == 0)
		return 0.0;
	
	double k = (double)BLOOM_HASH_COUNT;
	double n = (double)bf->count;
	double m = (double)bf->size_bits;
	
	return pow(1.0 - exp(-k * n / m), k);
}

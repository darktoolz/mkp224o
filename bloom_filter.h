#ifndef BLOOM_FILTER_H
#define BLOOM_FILTER_H

#include <stdint.h>
#include <stddef.h>
#include "types.h"

// Bloom filter for fast pattern pre-filtering
// Uses multiple hash functions to reduce false positives
// Optimal size calculated as: m = -n * ln(p) / (ln(2)^2)
// where n = expected elements, p = false positive rate

#define BLOOM_FILTER_SIZE (1 << 24)  // 16MB bit array (2MB bytes)
#define BLOOM_FILTER_BYTES (BLOOM_FILTER_SIZE / 8)
#define BLOOM_HASH_COUNT 7  // Optimal for ~1% false positive rate

typedef struct {
	u8 *bits;
	size_t size_bits;
	size_t count;  // number of elements added
} bloom_filter_t;

// Initialize bloom filter
int bloom_init(bloom_filter_t *bf);

// Free bloom filter
void bloom_free(bloom_filter_t *bf);

// Add a pattern to the bloom filter
void bloom_add(bloom_filter_t *bf, const u8 *data, size_t len);

// Check if a pattern might be in the filter
// Returns 1 if possibly present, 0 if definitely not present
int bloom_check(bloom_filter_t *bf, const u8 *data, size_t len);

// Clear all bits in the filter
void bloom_clear(bloom_filter_t *bf);

// Get false positive probability estimate
double bloom_false_positive_rate(bloom_filter_t *bf);

#endif // BLOOM_FILTER_H

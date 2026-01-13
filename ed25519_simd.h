#ifndef ED25519_SIMD_H
#define ED25519_SIMD_H

#include "types.h"

// SIMD-optimized ED25519 operations for parallel key generation
// Processes multiple keys simultaneously using AVX2/AVX-512 instructions

// Check for AVX2 support at runtime
int ed25519_simd_available(void);

// SIMD batch size - how many keys to process in parallel
#ifdef __AVX512F__
#define SIMD_BATCH_SIZE 8
#elif defined(__AVX2__)
#define SIMD_BATCH_SIZE 4
#else
#define SIMD_BATCH_SIZE 1
#endif

// SIMD-optimized scalar multiplication for multiple keys
// Processes SIMD_BATCH_SIZE keys in parallel
// Input: seeds[SIMD_BATCH_SIZE][32] - array of random seeds
// Output: public_keys[SIMD_BATCH_SIZE][32] - generated public keys
//         secret_keys[SIMD_BATCH_SIZE][64] - expanded secret keys
void ed25519_simd_scalarmult_base_batch(
	u8 public_keys[][32],
	u8 secret_keys[][64],
	const u8 seeds[][32],
	size_t batch_count
);

// SIMD-optimized point addition for batch processing
// Adds the 8-point to multiple points in parallel
void ed25519_simd_add_eightpoint_batch(
	u8 points[][32],
	size_t batch_count
);

// SIMD-optimized SHA512 for key expansion
// Processes multiple seeds in parallel
void ed25519_simd_sha512_batch(
	u8 outputs[][64],
	const u8 inputs[][32],
	size_t batch_count
);

#endif // ED25519_SIMD_H

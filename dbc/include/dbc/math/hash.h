#ifndef DBC_HASH_H
#define DBC_HASH_H

#include "dbc/core/core.h"

CPPGUARD

/** Fowler-Noll-Vo hash arbitrary data. Most effective on strings.
 * The len provided version is about the same speed as the one without,
 * however this one allows hashing sub-strings
 *
 * @param data The data to hash
 * @param len How much data to hash
 * @return the hash
*/
uint64_t fnv64(const void* data, size_t len);

/** Fowler-Noll-Vo hash a null-terminated string
 *
 * @param data The string to hash
 * @return the hash
*/
uint64_t fnv64Str(const char* data);

/** xxHash, 64 bit variant. Very fast binary hashing algorithm,
 * this variant takes a seed for the purposes of biasing the hashing,
 * to help prevent collisions in some cases.
 *
 * @param data The data to hash
 * @param len The length of the data
 * @param seed The bias seed
 * @return the hash
*/
uint64_t xx64Seed(const void* data, size_t len, uint64_t seed);

/** xxHash, 64 bit variant. Very fast binary hashing algorithm.
 *
 * @param data The data to hash
 * @param len The length of the data
*/
uint64_t xx64(const void* data, size_t len);

uint64_t crc64(const void* data, size_t len);

uint32_t murmur32u(uint32_t x);
uint64_t splitMix64u(uint64_t x);

static inline uint32_t murmur32i(int32_t x) {
    uint32_t y;
    memcpy(&y, &x, sizeof(y));
    return murmur32u(y);
}

static inline uint64_t splitMix64i(int64_t x) {
    uint64_t y;
    memcpy(&y, &x, sizeof(y));
    return splitMix64u(y);
}

CPPEND
#endif //DBC_HASH_H

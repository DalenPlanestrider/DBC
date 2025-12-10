#include "dbc/math/hash.h"

CPPGUARD

#define FNV_PRIME_64 1099511628211ULL
#define FNV_OFFSET_BASIS_64 14695981039346656037ULL

uint64_t fnv64(const void* data, size_t len) {
    uint64_t hash = FNV_OFFSET_BASIS_64;
    const unsigned char* bytes = (const unsigned char*) data;

    for (size_t i = 0; i < len; i++) {
        hash ^= (uint64_t) bytes[i];
        hash *= FNV_PRIME_64;
    }

    return hash;
}

uint64_t fnv64Str(const char* data) {
    uint64_t hash = FNV_OFFSET_BASIS_64;
    const unsigned char* bytes = (const unsigned char*) data;

    while(*bytes) {
        hash ^= (uint64_t) bytes[0];
        hash *= FNV_PRIME_64;
        bytes++;
    }

    return hash;
}

#define PRIME64_1 11400714785074694791ULL
#define PRIME64_2 14029467366897019727ULL
#define PRIME64_3  1609587929392839161ULL
#define PRIME64_4  9650029242287828579ULL
#define PRIME64_5  2870177450012600261ULL

static uint64_t rotl64(uint64_t x, int r) {
    return ((x << r) | (x >> (64 - r)));
}

uint64_t xx64(const void* data, size_t len) {
    return xx64Seed(data, len, 0);
}

uint64_t xx64Seed(const void* data, size_t len, uint64_t seed) {
    const uint8_t* p = (const uint8_t*)data;
    const uint8_t* end = p + len;
    uint64_t h64;

    if (len >= 32) {
        const uint8_t* limit = end - 32;
        uint64_t v1 = seed + PRIME64_1 + PRIME64_2;
        uint64_t v2 = seed + PRIME64_2;
        uint64_t v3 = seed + 0;
        uint64_t v4 = seed - PRIME64_1;

        do {
            v1 += *(uint64_t*)p * PRIME64_2;
            v1 = rotl64(v1, 31);
            v1 *= PRIME64_1;
            p += 8;
            v2 += *(uint64_t*)p * PRIME64_2;
            v2 = rotl64(v2, 31);
            v2 *= PRIME64_1;
            p += 8;
            v3 += *(uint64_t*)p * PRIME64_2;
            v3 = rotl64(v3, 31);
            v3 *= PRIME64_1;
            p += 8;
            v4 += *(uint64_t*)p * PRIME64_2;
            v4 = rotl64(v4, 31);
            v4 *= PRIME64_1;
            p += 8;
        } while (p <= limit);

        h64 = rotl64(v1, 1) + rotl64(v2, 7) + rotl64(v3, 12) + rotl64(v4, 18);

        v1 *= PRIME64_2;
        v1 = rotl64(v1, 31);
        v1 *= PRIME64_1;
        h64 ^= v1;
        h64 = h64 * PRIME64_1 + PRIME64_4;

        v2 *= PRIME64_2;
        v2 = rotl64(v2, 31);
        v2 *= PRIME64_1;
        h64 ^= v2;
        h64 = h64 * PRIME64_1 + PRIME64_4;

        v3 *= PRIME64_2;
        v3 = rotl64(v3, 31);
        v3 *= PRIME64_1;
        h64 ^= v3;
        h64 = h64 * PRIME64_1 + PRIME64_4;

        v4 *= PRIME64_2;
        v4 = rotl64(v4, 31);
        v4 *= PRIME64_1;
        h64 ^= v4;
        h64 = h64 * PRIME64_1 + PRIME64_4;
    } else {
        h64 = seed + PRIME64_5;
    }

    h64 += (uint64_t)len;

    while (p + 8 <= end) {
        uint64_t k1 = *(uint64_t*)p;
        k1 *= PRIME64_2;
        k1 = rotl64(k1, 31);
        k1 *= PRIME64_1;
        h64 ^= k1;
        h64 = rotl64(h64, 27) * PRIME64_1 + PRIME64_4;
        p += 8;
    }

    if (p + 4 <= end) {
        h64 ^= (uint64_t)(*(uint32_t*)p) * PRIME64_1;
        h64 = rotl64(h64, 23) * PRIME64_2 + PRIME64_3;
        p += 4;
    }

    while (p < end) {
        h64 ^= (*p) * PRIME64_5;
        h64 = rotl64(h64, 11) * PRIME64_1;
        p++;
    }

    h64 ^= h64 >> 33;
    h64 *= PRIME64_2;
    h64 ^= h64 >> 29;
    h64 *= PRIME64_3;
    h64 ^= h64 >> 32;

    return h64;
}

#define POLYNOMIAL 0xC96C5795D7870F42ULL

// CRC64 table
uint64_t crcTable[256];
static bool crcTableInit = false;

// Initialize the CRC64 table
void initCRCTable() {
    for (int i = 0; i < 256; i++) {
        uint64_t crc = i;
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ POLYNOMIAL;
            } else {
                crc >>= 1;
            }
        }
        crcTable[i] = crc;
    }
}

// Calculate CRC64
uint64_t crc64(const void* data, size_t length) {
    if (!crcTableInit) {
        initCRCTable();
        crcTableInit = true;
    }

    uint64_t crc = 0xFFFFFFFFFFFFFFFFULL;
    const uint8_t* buffer = (const uint8_t*)data;

    while (length--) {
        crc = crcTable[(crc ^ *buffer++) & 0xFF] ^ (crc >> 8);
    }

    return crc ^ 0xFFFFFFFFFFFFFFFFULL;
}

uint32_t murmur32u(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x;
}

uint64_t splitMix64u(uint64_t x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9;
    x ^= x >> 27;
    x *= 0x94d049bb133111eb;
    x ^= x >> 31;
    return x;
}

CPPEND
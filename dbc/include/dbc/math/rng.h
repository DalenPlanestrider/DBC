#ifndef DBC_RNG_H
#define DBC_RNG_H

#include "dbc/math/math.h"
#include "dbc/system/time.h"
#include "dbc/core/log.h"

#define DBC_MERSENNE_MT_N 624
#define DBC_MERSENNE_MT_M 397
#define DBC_MERSENNE_MATRIX_A 0x9908b0dfUL
#define DBC_MERSENNE_UPPER_MASK 0x80000000UL
#define DBC_MERSENNE_LOWER_MASK 0x7fffffffUL

typedef struct DBCMersenne {
    uint32_t mt[DBC_MERSENNE_MT_N];
    int32_t mti;
} DBCMersenne;

/** Seed a Mersenne Twister random number generator
 * @param mersenne The rng to seed
 * @param seed The value to seed with
 */
DBC_MATH_PREAMBLE void dbc_mersenneSeed(DBCMersenne* mersenne, uint32_t seed) {
    mersenne->mt[0] = seed & 0xffffffffUL;
    for (mersenne->mti = 1; mersenne->mti < DBC_MERSENNE_MT_N; mersenne->mti++) {
        mersenne->mt[mersenne->mti] = (1812433253UL * (mersenne->mt[mersenne->mti - 1] ^ (mersenne->mt[mersenne->mti - 1] >> 30)) + mersenne->mti);
        mersenne->mt[mersenne->mti] &= 0xffffffffUL;
    }
}

DBC_MATH_PREAMBLE uint32_t dbc_mersenneDefault(DBCMersenne* mersenne) {
    const uint32_t seed = dbc_timestamp();
    dbc_mersenneSeed(mersenne, seed);
    return seed;
}

/** Generate a 32-bit integer from a Mersenne Twister
 * @param mersenne The rng
 * @return a random 32 bit integer
 */
DBC_MATH_PREAMBLE int32_t dbc_mersennei32(DBCMersenne* mersenne) {
    uint32_t y;
    static uint32_t mag01[2] = {0x0UL, DBC_MERSENNE_MATRIX_A};
    if (mersenne->mti >= DBC_MERSENNE_MT_N) {
        int kk;

        for (kk = 0; kk < DBC_MERSENNE_MT_N - DBC_MERSENNE_MT_M; kk++) {
            y = (mersenne->mt[kk] & DBC_MERSENNE_UPPER_MASK) | (mersenne->mt[kk + 1] & DBC_MERSENNE_LOWER_MASK);
            mersenne->mt[kk] = mersenne->mt[kk + DBC_MERSENNE_MT_M] ^ (y >> 1) ^ mag01[y & 0x1UL];
        }
        for (; kk < DBC_MERSENNE_MT_N - 1; kk++) {
            y = (mersenne->mt[kk] & DBC_MERSENNE_UPPER_MASK) | (mersenne->mt[kk + 1] & DBC_MERSENNE_LOWER_MASK);
            mersenne->mt[kk] = mersenne->mt[kk + (DBC_MERSENNE_MT_M - DBC_MERSENNE_MT_N)] ^ (y >> 1) ^ mag01[y & 0x1UL];
        }
        y = (mersenne->mt[DBC_MERSENNE_MT_N - 1] & DBC_MERSENNE_UPPER_MASK) | (mersenne->mt[0] & DBC_MERSENNE_LOWER_MASK);
        mersenne->mt[DBC_MERSENNE_MT_N - 1] = mersenne->mt[DBC_MERSENNE_MT_M - 1] ^ (y >> 1) ^ mag01[y & 0x1UL];

        mersenne->mti = 0;
    }

    y = mersenne->mt[mersenne->mti++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680UL;
    y ^= (y << 15) & 0xefc60000UL;
    y ^= (y >> 18);

    return (int64_t)y;
}

/** Generate a random float in the range [0, 1) from a Mersenne Twister
 * @param mersenne The rng
 * @return a random float
 */
DBC_MATH_PREAMBLE float dbc_mersennef32(DBCMersenne* mersenne) {
    uint32_t i = dbc_mersennei32(mersenne);
    return i / (float)(UINT32_MAX + 1.0);
}

DBC_MATH_PREAMBLE int32_t dbc_mersennei32Range(DBCMersenne* mersenne, int32_t min, int32_t max) {
    int32_t rangeSize = max - min + 1;
    if (rangeSize <= 0) {
        DBC_ERROR("Invalid range for generation");
        return 0;
    }

    int32_t maxValid = (INT32_MAX / rangeSize) * rangeSize;

    while (true) {
        int32_t x = dbc_mersennei32(mersenne);
        if (x < maxValid) {
            return min + dbc_modi32(x, rangeSize);
        }
    }
}

DBC_MATH_PREAMBLE uint32_t dbc_mersenneu32(DBCMersenne* mersenne) {
    int32_t i = dbc_mersennei32(mersenne);
    return *(uint32_t*)&i;
}

#endif //DBC_RNG_H

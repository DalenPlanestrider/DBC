#ifndef DBC_VECTOR_H
#define DBC_VECTOR_H

#include "dbc/core/core.h"


#include <immintrin.h>

#if defined(__SSE__)
#define DBC_SSE 1
#endif

#if defined(__AVX2__)
#define DBC_AVX2 1
#endif

// Specifically only guarantees the byte/word extension
#if defined(__AVX512BW__)
#define DBC_AVX512_BW 1
#endif


#if DBC_SSE
typedef __m128i vec128i; // a 128-bit wide vector of integer values
typedef __m128d vec128d; // a 128-bit wide vector of double values
typedef __m128 vec128f; // a 128-bit wide vector of floating point values
typedef __m128 vec128;  // a 128-bit wide vector of bits

#define dbc_vec128_asbits(vec) ((union { vec128 v; vec128 b; }){ vec }).b
#define dbc_vec128_asint(vec) ((union { vec128 v; vec128i i; }){ vec }).i
#define dbc_vec128_asfloat(vec) ((union { vec128 v; vec128f f; }){ vec }).f
#define dbc_vec128_asdouble(vec) ((union { vec128 v; vec128d d; }){ vec }).d

/** Return a vec128i of all zeros */
DBC_FORCE_INLINE vec128i dbc_vec128i_zero() { return _mm_setzero_si128(); }
/** Return a vec128i with each byte set to the specified value */
DBC_FORCE_INLINE vec128i dbc_vec128i_set8(int8_t a, int8_t b, int8_t c, int8_t d, int8_t e, int8_t f, int8_t g, int8_t h, int8_t i, int8_t j, int8_t k, int8_t l, int8_t m, int8_t n, int8_t o, int8_t p) { return _mm_setr_epi8(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p); }
/** Return a vec128i with 4 integer values set */
DBC_FORCE_INLINE vec128i dbc_vec128i_set32(int32_t a, int32_t b, int32_t c, int32_t d) { return _mm_set_epi32(a, b, c, d); }
/** Return a vec128i with 2 long values set */
DBC_FORCE_INLINE vec128i dbc_vec128i_set64(int64_t a, int64_t b) { return _mm_set_epi64x(a, b); }
/** Return a vec128i with each byte set to the one value */
DBC_FORCE_INLINE vec128i dbc_vec128i_fill8(int8_t value) { return _mm_set1_epi8(value); }
/** Return a vec128i with each 16 bit section set to the one value */
DBC_FORCE_INLINE vec128i dbc_vec128i_fill16(int16_t value) { return _mm_set1_epi16(value); }
/** Return a vec128i with each 32 bit section set to the one value */
DBC_FORCE_INLINE vec128i dbc_vec128i_fill32(int32_t value) { return _mm_set1_epi32(value); }
/** Load from regular memory into a vec128i */
DBC_FORCE_INLINE vec128i dbc_vec128i_load(const void* ptr) { return _mm_load_si128((const __m128i*)ptr); }
/** Load from regular memory into a vec128i - it must be aligned by 16 */
DBC_FORCE_INLINE vec128i dbc_vec128i_loadu(const void* ptr) { return _mm_loadu_si128((const __m128i*)ptr); }
/** Store a vec128i into regular memory - it may be unaligned */
DBC_FORCE_INLINE void dbc_vec128i_store(void* ptr, vec128i v) { _mm_store_si128((__m128i*)ptr, v); }
/** Compare two vec128i values byte wise - returning in each byte 0xFF if equal, 0x00 otherwise */
DBC_FORCE_INLINE vec128i dbc_vec128i_cmp8(vec128i a, vec128i b) { return _mm_cmpeq_epi8(a, b); }
/** Take the top bit of every byte of a vec128i and return it as uint32_t mask (only the bottom 16 bits are set) */
DBC_FORCE_INLINE uint32_t dbc_vec128i_msbmask(vec128i a) { return _mm_movemask_epi8(a); }

#define DBC_VEC128I_MASK_ALL 0xFFFF
#endif

#if DBC_AVX2
typedef __m256i vec256i;

/** Return a vec256i of all zeros */
DBC_FORCE_INLINE vec256i dbc_vec256i_zero() { return _mm256_setzero_si256(); }
/** Load from regular memory into a vec256i - it must be aligned by 32 */
DBC_FORCE_INLINE vec256i dbc_vec256i_load(const void* ptr) { return _mm256_load_si256((__m256i const*)ptr); }
/** Load from regular memory into a vec256i - it may be unaligned */
DBC_FORCE_INLINE vec256i dbc_vec256i_loadu(const void* ptr) { return _mm256_loadu_si256((__m256i const*)ptr); }
/** Compare two vec256i values byte wise - returning in each byte 0xFF if equal, 0x00 otherwise */
DBC_FORCE_INLINE vec256i dbc_vec256i_cmp8(vec256i a, vec256i b) { return _mm256_cmpeq_epi8(a, b); }
/** Take the top bit of every byte of a vec256i and return it as uint32_t mask */
DBC_FORCE_INLINE uint32_t dbc_vec256i_msbmask(vec256i a) { return _mm256_movemask_epi8(a); }

#define DBC_VEC256I_MASK_ALL 0xFFFFFFFFu
#endif

#if DBC_AVX512_BW
typedef __m512i vec512i;

/** Return a vec256i of all zeros */
DBC_FORCE_INLINE vec512i dbc_vec512i_zero() { return _mm512_setzero_si512(); }
/** Load from regular memory into a vec512i - it must be aligned by 64 */
DBC_FORCE_INLINE vec512i dbc_vec512i_load(const void* ptr) { return _mm512_load_si512((__m512i const*)ptr); }
/** Load from regular memory into a vec512i - it may be unaligned */
DBC_FORCE_INLINE vec512i dbc_vec512i_loadu(const void* ptr) { return _mm512_loadu_si512((__m512i const*)ptr); }
/** Compare two vec512i values byte wise - returning in each byte 0xFF if equal, 0x00 otherwise */
DBC_FORCE_INLINE vec512i dbc_vec512i_cmp8(vec512i a, vec512i b) { return _mm512_movm_epi8(_mm512_cmpeq_epi8_mask(a, b)); }
/** Take the top bit of every byte of a vec512i and return it as uint64_t mask */
DBC_FORCE_INLINE uint64_t dbc_vec512i_msbmask(vec512i a) { return _mm512_movepi8_mask(a); }

#define DBC_VEC512I_MASK_ALL ((uint64_t)0xFFFFFFFFFFFFFFFFu)
#endif

#endif //DBC_VECTOR_H

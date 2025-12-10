#ifndef DBC_MATH_H
#define DBC_MATH_H

#include "dbc/core/core.h"
#include "dbc/math/float.h"

#ifndef DBC_MATH_PREAMBLE
    #define DBC_MATH_PREAMBLE static inline
#endif

#ifndef MIN
    #define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
    #define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

#ifndef CLAMP
    #define CLAMP(v, min, max) (MIN(MAX(v, min), max))
#endif

#ifndef SIGN
    #define SIGN(x) (int8_t)(((1u << (sizeof(x) * 8 - 1)) & x) | !!(x))
#endif

#ifndef INRANGE
    #define INRANGE(x, min, max) (x >= min ? (x <= max ? 1 : 0) : 0)
#endif

DBC_MATH_PREAMBLE float dbc_degToRad(float degrees) { return degrees * (DBC_FLOAT_PI / 180.0f); }
DBC_MATH_PREAMBLE float dbc_radToDeg(float radians) { return radians * (180.0f / DBC_FLOAT_PI); }

#define INTERVAL_EPSILON 1.19e-07
#define ROUNDING_EPSILON 5.96e-08

#ifndef FLOAT_EPSILON
    #define FLOAT_EPSILON INTERVAL_EPSILON
#endif


DBC_MATH_PREAMBLE double dbc_lerpd(double a, double b, double t) {
    return a * (1.0 - t) + (b * t);
}

DBC_MATH_PREAMBLE double dbc_invLerpd(double a, double b, double v) {
    return (v - a) / (b - a); 
}

DBC_MATH_PREAMBLE double dbc_remapd(double iMin, double iMax, double oMin, double oMax, double v) {
    return dbc_lerpd(oMin, oMax, dbc_invLerpd(iMin, iMax, v));
}

DBC_MATH_PREAMBLE float dbc_lerpf(float a, float b, float t) {
    return a * (1.0f - t) + (b * t);
}

DBC_MATH_PREAMBLE float dbc_invLerpf(float a, float b, float v) {
    return (v - a) / (b - a);
}

DBC_MATH_PREAMBLE float dbc_remapf(float iMin, float iMax, float oMin, float oMax, float v) {
    return dbc_lerpd(oMin, oMax, dbc_invLerpd(iMin, iMax, v));
}

DBC_MATH_PREAMBLE size_t dbc_lerpus(size_t a, size_t b, double t) {
    return (size_t)(a * (1.0 - t) + (b * t));
}

DBC_MATH_PREAMBLE double dbc_invLerpus(size_t a, size_t b, size_t v) {
    return (double)(v - a) / (double)(b - a);
}

DBC_MATH_PREAMBLE size_t dbc_remapus(size_t iMin, size_t iMax, size_t oMin, size_t oMax, size_t v) {
    return dbc_lerpus(oMin, oMax, dbc_invLerpus(iMin, iMax, v));
}

DBC_MATH_PREAMBLE bool dbc_cmpf(float a, float b) {
    return dbc_absf(a - b) < FLOAT_EPSILON;
}

DBC_MATH_PREAMBLE bool dbc_cmpfEpsilon(float a, float b, float epsilon) {
    return dbc_absf(a - b) < epsilon;
}

DBC_MATH_PREAMBLE int32_t dbc_modi32(int32_t a, int32_t b) {
    if (b == 0) { return 0; }

    int32_t r = a % b;
    int32_t absB = b < 0 ? -b : b;
    return r < 0 ? r + absB : r;
}

/** Designed to handle strange edge cases around modulo in negative values
* @return a % b, mathematically speaking. 0 if b == 0
*/
DBC_MATH_PREAMBLE ssize_t dbc_modss(ssize_t a, ssize_t b) {
    if (b == 0) { return 0; }

    ssize_t r = a % b;
    ssize_t absB = b < 0 ? -b : b;
    return r < 0 ? r + absB : r;
}

DBC_MATH_PREAMBLE ErrorCode dbc_safeMulus(size_t* result, size_t a, size_t b) {
    if (a == 0 || b == 0) {
        *result = 0;
        return ERR_SUCCESS;
    }

    if (a > SIZE_MAX / b) {
        return ERR_NUMERIC_OVERFLOW;
    }

    *result = a * b;
    return ERR_SUCCESS;
}

DBC_MATH_PREAMBLE ErrorCode dbc_safeCastus(ssize_t* result, size_t v) {
    if (v <= SSIZE_MAX) {
        *result = v;
        return ERR_SUCCESS;
    }
    else {
        return ERR_NUMERIC_OVERFLOW;
    }
}

DBC_MATH_PREAMBLE int8_t dbc_signi8(int8_t v) { return (v > 0) - (v < 0); }
DBC_MATH_PREAMBLE int16_t dbc_signi16(int16_t v) { return (v > 0) - (v < 0); }
DBC_MATH_PREAMBLE int32_t dbc_signi32(int32_t v) { return (v > 0) - (v < 0); }
DBC_MATH_PREAMBLE int64_t dbc_signi64(int64_t v) { return (v > 0) - (v < 0); }

/** Get the sign of the a signed size type
* @param v The value to check
* @return -1 for negative values, 0 if 0, and 1 for positive values
*/
DBC_MATH_PREAMBLE ssize_t dbc_signss(ssize_t v) {
    return (v > 0) - (v < 0);
}

DBC_MATH_PREAMBLE size_t dbc_satSubus(size_t a, size_t b) {
    return b > a ? 0 : a - b;
}

DBC_MATH_PREAMBLE ssize_t dbc_satSubss(ssize_t a, ssize_t b) {
    if (a < 0 && b > 0) {
        ssize_t remain = -(SSIZE_MIN - a);
        return b <= remain ? a - b : SSIZE_MIN;
    }
    else if (a > 0 && b < 0) {
        ssize_t remain = SSIZE_MAX - a;
        return -b <= remain ? a - b : SSIZE_MAX;
    }
    else {
        return a - b; // One/both are zero, or their signs match
    }
}

DBC_MATH_PREAMBLE size_t dbc_satAddus(size_t a, size_t b) {
    return SIZE_MAX - a < b ? SIZE_MAX : a + b;
}

DBC_MATH_PREAMBLE uintptr_t dbc_uintPowUptr(uintptr_t val, size_t pow) {
    uintptr_t result = 1;

    while (pow > 0) {
        if (pow & 1) { result *= val; }
        val *= val;
        pow >>= 1;
    }

    return result;
}

#endif //DBC_MATH_H
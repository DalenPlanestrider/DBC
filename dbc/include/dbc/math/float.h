#ifndef DBC_FLOAT_H
#define DBC_FLOAT_H

#include "dbc/core/core.h"

#if !defined(DBC_USE_LIBC_MATH)

#if DBC_COMPILER_MSVC
union __dbc_ieee_union {
    float f;
    uint32_t i;
};

static const union __dbc_ieee_union __dbc_inf_inst = { .i = 0x7F800000 };
static const union __dbc_ieee_union __dbc_nanf_inst = { .i = 0x7F800000 };

#define DBC_INFINITY (__dbc_inf_inst.f)
#define DBC_NAN (__dbc_nanf_inst.f)

#else
#if 100 * __GNUC__ + __GNUC_MINOR__ >= 303
    #define DBC_NAN       __builtin_nanf("")
    #define DBC_INFINITY  __builtin_inff()
#else
    #define DBC_NAN       (0.0f/0.0f)
    #define DBC_INFINITY  1e5000f
#endif
#endif

#define DBC_FLOAT_PI 3.14159265358979323846f
#define DBC_DOUBLE_PI 3.14159265358979323846
#define DBC_FLOAT_TAU 6.28318530717958647692f
#define DBC_DOUBLE_TAU 6.28318530717958647692
#define DBC_FLOAT_EULER 2.71828182845904523536f
#define DBC_DOUBLE_EULER 2.71828182845904523536f
#define DBC_FLOAT_PHI 1.61803398874989484820f
#define DBC_DOUBLE_PHI 1.61803398874989484820
#define DBC_FLOAT_SQRT2 1.41421356237309504880f
#define DBC_DOUBLE_SQRT2 1.41421356237309504880

// Denormalized values are treated kinda special, so you may not actually wanna work with them
#define DBC_FLOAT_DENORMALIZED_MIN 1.40129846432481707092e-45F
#define DBC_FLOAT_MIN 1.17549435082228750796873653722224568e-38F
#define DBC_FLOAT_MAX 3.40282346638528859811704183484516925e+38F
#define DBC_FLOAT_EPSILON 1.1920928955078125e-07F

#define DBC_DOUBLE_DENORMALIZED_MIN 4.94065645841246544177e-324
#define DBC_DOUBLE_MIN 2.22507385850720138309e-308
#define DBC_DOUBLE_MAX 1.79769313486231570815e+308
#define DBC_DOUBLE_EPSILON 2.22044604925031308085e-16

#define DBC_FP_NAN 0
#define DBC_FP_INFINITE 1
#define DBC_FP_ZERO 2
#define DBC_FP_SUBNORMAL 3
#define DBC_FP_NORMAL 4


int32_t dbc_fpclassifyf(float f);
int32_t dbc_fpclassifyd(double d);

bool dbc_isnanf(float x);
bool dbc_isnand(double x);

bool dbc_isinff(float x);
bool dbc_isinfd(double x);

bool dbc_isnormalf(float x);
bool dbc_isnormald(double x);

bool dbc_isfinitef(float x);
bool dbc_isfinited(double x);

float dbc_floorf(float x);
double dbc_floord(double x);

float dbc_ceilf(float x);
double dbc_ceild(double x);

float dbc_powf(float x, float pow);
double dbc_powd(double x, double pow);

int32_t dbc_signf(float x);
int32_t dbc_signd(double x);

float dbc_absf(float x);
double dbc_absd(double x);

float dbc_sqrtf(float x);
double dbc_sqrtd(double x);

float dbc_sinf(float x);
double dbc_sind(double x);

float dbc_cosf(float x);
double dbc_cosd(double x);

float dbc_tanf(float x);
double dbc_tand(double x);

float dbc_acosf(float x);
double dbc_acosd(double x);

float dbc_asinf(float x);
double dbc_asind(double x);

float dbc_atanf(float x);
double dbc_atand(double x);

float dbc_atan2f(float y, float x);
double dbc_atan2d(double y, double x);

#else // USE LIBC MATH
#define _USE_MATH_DEFINES // MSVC requires this
#include <math.h>
#include <float.h>

#define DBC_INFINITY INFINITY
#define DBC_NAN NAN
#define DBC_FLOAT_PI M_PI
#define DBC_DOUBLE_PI M_PI
#define DBC_FLOAT_TAU (2*M_PI)
#define DBC_DOUBLE_TAU (2*M_PI)
#define DBC_FLOAT_EULER M_E
#define DBC_DOUBLE_EULER M_E
#define DBC_FLOAT_PHI 1.61803398874989484820f
#define DBC_DOUBLE_PHI 1.61803398874989484820
#define DBC_FLOAT_SQRT2 M_SQRT2
#define DBC_DOUBLE_SQRT2 M_SQRT2

// Denormalized values are treated kinda special, so you may not actually wanna work with them
#define DBC_FLOAT_DENORMALIZED_MIN FLT_TRUE_MIN
#define DBC_FLOAT_MIN FLT_MIN
#define DBC_FLOAT_MAX FLT_MAX
#define DBC_FLOAT_EPSILON FLT_EPSILON

#define DBC_DOUBLE_DENORMALIZED_MIN DBL_TRUE_MIN
#define DBC_DOUBLE_MIN DBL_MIN
#define DBC_DOUBLE_MAX DBL_MAX
#define DBC_DOUBLE_EPSILON DBL_EPSILON

DBC_FORCE_INLINE bool dbc_isnanf(float x) { return isnan(x); }
DBC_FORCE_INLINE bool dbc_isnand(double x) { return isnan(x);  }
DBC_FORCE_INLINE bool dbc_isinff(float x) { return isinf(x);  }
DBC_FORCE_INLINE bool dbc_isinfd(double x) { return isinf(x);  }
DBC_FORCE_INLINE bool dbc_isnormalf(float x) { return isnormal(x);  }
DBC_FORCE_INLINE bool dbc_isnormald(double x) { return isnormal(x);  }
DBC_FORCE_INLINE bool dbc_isfinitef(float x) { return isfinite(x);  }
DBC_FORCE_INLINE bool dbc_isfinited(double x) { return isfinite(x);  }
DBC_FORCE_INLINE float dbc_floorf(float x) { return floorf(x);  }
DBC_FORCE_INLINE double dbc_floord(double x) { return floor(x);  }
DBC_FORCE_INLINE float dbc_ceilf(float x) { return ceilf(x);  }
DBC_FORCE_INLINE double dbc_ceild(double x) { return ceil(x);  }
DBC_FORCE_INLINE float dbc_powf(float x, float y) { return powf(x, y);  }
DBC_FORCE_INLINE double dbc_powd(double x, double y) { return pow(x, y); }
DBC_FORCE_INLINE int32_t dbc_signf(float x) { return signbit(x) ? -1 : (x == 0.0f ? 0 : 1); }
DBC_FORCE_INLINE int32_t dbc_signd(double x) { return signbit(x) ? -1 : (x == 0.0 ? 0 : 1); }
DBC_FORCE_INLINE float dbc_absf(float x) { return fabsf(x); }
DBC_FORCE_INLINE double dbc_absd(double x) { return fabs(x); }
DBC_FORCE_INLINE float dbc_sqrtf(float x) { return sqrtf(x); }
DBC_FORCE_INLINE double dbc_sqrtd(double x) { return sqrt(x); }
DBC_FORCE_INLINE float dbc_sinf(float x) { return sinf(x); }
DBC_FORCE_INLINE double dbc_sind(double x) { return sin(x); }
DBC_FORCE_INLINE float dbc_cosf(float x) { return cosf(x); }
DBC_FORCE_INLINE double dbc_cosd(double x) { return cos(x); }
DBC_FORCE_INLINE float dbc_tanf(float x) { return tanf(x); }
DBC_FORCE_INLINE double dbc_tand(double x) { return tan(x); }
DBC_FORCE_INLINE float dbc_acosf(float x) { return acosf(x); }
DBC_FORCE_INLINE double dbc_acosd(double x) { return acos(x); }
DBC_FORCE_INLINE float dbc_asinf(float x) { return asinf(x); }
DBC_FORCE_INLINE double dbc_asind(double x) { return asin(x); }
DBC_FORCE_INLINE float dbc_atanf(float x) { return atanf(x); }
DBC_FORCE_INLINE double dbc_atand(double x) { return atan(x); }
DBC_FORCE_INLINE float dbc_atan2f(float y, float x) { return atan2f(y, x); }
DBC_FORCE_INLINE double dbc_atan2d(double y, double x) { return atan2(y, x); }
#endif



#if DBC_CSTD >= DBC_CSTD_11 && !defined(DBC_NO_GENERICS)
#define dbc_fpclassify(x) _Generic((x), \
    float: dbc_fpclassifyf, \
    double: dbc_fpclassifyd, \
)(x)

#define dbc_isnan(x) _Generic((x), \
    float: dbc_isnanf, \
    double: dbc_isnand, \
)(x)

#define dbc_isnormal(x) _Generic((x), \
    float: dbc_isnormalf, \
    double: dbc_isnormald, \
)(x)

#define dbc_isfinite(x) _Generic((x), \
    float: dbc_isfinitef, \
    double: dbc_isfinited, \
)(x)

#define dbc_floor(x) _Generic((x), \
    float: dbc_floorf, \
    double: dbc_floord, \
)(x)

#define dbc_ceil(x) _Generic((x), \
    float: dbc_ceilf, \
    double: dbc_ceild, \
)(x)

#define dbc_pow(x, y) _Generic((x), \
    float: dbc_powf, \
    double: dbc_powd, \
)(x, y)

#define dbc_sign(x) _Generic((x), \
    float: dbc_signf, \
    double: dbc_signd, \
)(x)

#define dbc_sqrt(x) _Generic((x), \
    float: dbc_sqrtf, \
    double: dbc_sqrtd, \
)(x)

#define dbc_sin(x) _Generic((x), \
    float: dbc_sinf, \
    double: dbc_sind, \
)(x)

#define dbc_cos(x) _Generic((x), \
    float: dbc_cosf, \
    double: dbc_cosd, \
)(x)

#define dbc_tan(x) _Generic((x), \
    float: dbc_tanf, \
    double: dbc_tand, \
)(x)

#define dbc_acos(x) _Generic((x), \
    float: dbc_acosf, \
    double: dbc_acosd \
)(x)

#define dbc_asin(x) _Generic((x), \
    float: dbc_asinf, \
    double: dbc_asind \
)(x)

#define dbc_atan(x) _Generic((x), \
    float: dbc_atanf, \
    double: dbc_atand \
)(x)

#define dbc_atan2(y, x) _Generic((x), \
    float: dbc_atan2f, \
    double: dbc_atan2d \
)(y, x)
#endif // CSTD == 11 && GENERICS


#endif //DBC_FLOAT_H

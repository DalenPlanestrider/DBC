#ifndef DBC_CORE_H
#define DBC_CORE_H

#if defined(__GNUC__) || defined(__clang__)
    #if defined(__clang__)
        #define DBC_COMPILER_CLANG 1
        #define nullable _Nullable
        #define nonnull _Nonnull
    #elif defined(__GNUC__)
        #define DBC_COMPILER_GCC 1
    #endif

    //#define PACKED_STRUCT(x) typedef struct __attribute__((packed)) x
    #define PACKED_STRUCT(name, body) typedef struct __attribute__((packed)) name body name
    #define DBC_GNU_INLINE_ASM 1
    #define DBC_FORCE_INLINE inline __attribute__((always_inline))
    #define DBC_NORETURN __attribute__((noreturn))
    #define DBC_API

    #ifdef __GNUC__
        #define DBC_GNU_EXTENSIONS 1
    #endif

    #ifndef alloca
        #define alloca __builtin_alloca
    #endif

    #define dbc_unreachable() __builtin_unreachable()
#elif defined(_MSC_VER)
    #define DBC_COMPILER_MSVC 1
    #define PACKED_STRUCT(name, body) __pragma(pack(push, 1)) typedef struct name body name; __pragma(pack(pop))
    #define DBC_USE_LIBC_MATH 1
    #define DBC_FORCE_INLINE __forceinline

    #if DBC_BUILD_DLL
    #define DBC_API __declspec(dllexport)
    #elif DBC_USE_DLL
    #define DBC_API __declspec(dllimport)
    #else
    #define DBC_API
    #endif

    #include <malloc.h>
    #define alloca _alloca
#else
    #error "Unrecognized compiler, add core.h defines"
#endif

#ifndef nullable
    #define nullable
#endif

#ifndef nonnull
    #define nonnull
#endif

#ifndef DBC_FORCE_INLINE
    #define DBC_FORCE_INLINE inline
#endif

#ifndef DBC_NORETURN
    #define DBC_NORETURN
#endif

#ifndef dbc_unreachable
    #define dbc_unreachable()
#endif

#include "config.h"

#if DBC_ARCH_X86_64
    #define DBC_PAGESIZE 4096
    #define DBC_ALIGNMENT 16
#elif DBC_ARCH_X86
    #define DBC_PAGESIZE 4096
    #define DBC_ALIGNMENT 4
#elif DBC_ARCH_ARM64
    #define DBC_PAGESIZE 
    // Tentative, from https://developer.arm.com/documentation/102376/0100/Alignment-and-endianness
    #define DBC_ALIGNMENT 8 
#else
    #error "Add core.h page size and alignment"
#endif

#define DBC_CSTD_99 1
#define DBC_CSTD_11 2
#define DBC_CSTD_17 3
#define DBC_CSTD_23 4

#if __STDC_VERSION__ >= 202000L
    #define DBC_CSTD DBC_CSTD_23
#elif __STDC_VERSION__ >= 201710L
    #define DBC_CSTD DBC_CSTD_17
#elif __STDC_VERSION__ >= 201112L
    #define DBC_CSTD DBC_CSTD_11
#elif __STDC_VERSION__ >= 199901L
    #define DBC_CSTD DBC_CSTD_99
    #error "DBC by default, requires C11+ - remove this if you're aware and willing to deal with the consequences"
#else
    #if !__cplusplus
        #error "Unrecognized C standard, add core.h defines"
    #endif
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>

#if __cplusplus
    #define DBC_CPP 1
    #define CPPGUARD extern "C" {
    #define CPPEND }
    #define DBC_NO_GENERICS 1
#else
    #if DBC_HAS_STDATOMIC
    #include <stdatomic.h>
    #endif

    #define CPPGUARD
    #define CPPEND

    #if DBC_CSTD < DBC_CSTD_23
        #ifndef thread_local
            #define thread_local _Thread_local
        #endif

        #ifndef alignas
            #define alignas(x) _Alignas(x)
        #endif

        #ifndef alignof
            #define alignof(x) _Alignof(x)
        #endif

        #ifndef static_assert
            #define static_assert(cond, msg) _Static_assert(cond, msg)
        #endif

        #ifndef bool
            #define bool _Bool
        #endif

        #ifndef true
            #define true 1
        #endif

        #ifndef false
            #define false 0
        #endif

        #ifndef nullptr
            #define nullptr NULL
        #endif
    #endif

    #ifndef DBC_UNHOSTED
        #if !defined(__STDC_HOSTED__) || __STDC_HOSTED__ == 0
            #define DBC_UNHOSTED 1
        #endif
    #endif

    #ifndef noexcept
        #define noexcept
    #endif
#endif

#if DBC_UNHOSTED && DBC_OS_LINUX
#define DBC_CUSTOM_POSIX 1
#endif

#if DBC_64_BIT
    typedef int64_t ssize_t;

    #ifndef SSIZE_MIN
    #define SSIZE_MIN INT64_MIN
    #endif

    #ifndef SSIZE_MAX
    #define SSIZE_MAX INT64_MAX
    #endif
#else
    typedef int32_t ssize_t;

    #ifndef SSIZE_MIN
    #define SSIZE_MIN INT32_MIN
    #endif

    #ifndef SSIZE_MAX
    #define SSIZE_MAX INT32_MAX
    #endif
#endif

#include "dbc/core/macros.h"

CPPGUARD

typedef int32_t ErrorCode;
#include "dbc/core/error.h"

/** Initialize DBC. Not required to call this if you're using dbc_main from entrypoint.h
 * @param argc main's argc
 * @param argv main's argv
 * @return (platform dependent)
 */
ErrorCode dbc_init(int argc, char** argv);

/** Deinitialize DBC. Not required to call this if you're using dbc_main from entrypoint.h
 * @return (platform dependent)
 */
ErrorCode dbc_deinit();

/** @return The stored argc from main */
int dbc_getStoredArgc();

/** @return The stored argv from main */
const char* const* dbc_getStoredArgv();

/** Given an error code, get a C-string representing the name of the error
 * @param code The code to get the name of
 * @return The name of the error, or "Unknown error code" if it's an unrecognized error
 */
const char* dbc_errName(ErrorCode code);

CPPEND

#endif //DBC_CORE_H

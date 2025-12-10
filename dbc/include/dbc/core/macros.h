#ifndef DBC_MACROS_H
#define DBC_MACROS_H

#include <stdbool.h>

#ifndef PARAM_CHECK
    /** Check a function's parameters for validity */
    #define PARAM_CHECK(condition, action) if (!(condition)) { action }
#endif

#ifndef concat
    #define concat(first, second) first ## second
#endif

#ifndef defer
    #define __defervar(name) concat(name, __LINE__)

    /** Create a block with code that will be called on block start, and end. NOTE: Does __NOT__ work if you return/goto/break inside the block! */
    #define defer(start, end) for (int __defervar(_i_) = (start, 0); !__defervar(_i_); (__defervar(_i_) += 1), end)
#endif

#ifndef arraylen
    #define arraylen(x) (sizeof(x) / sizeof((x)[0]))
#endif

#ifndef DBC_OPTDECL
    /** Declare an Opt type quickly */
    #define DBC_OPTDECL(name, content) typedef struct DBCOpt##name { bool valid; ErrorCode code; content } DBCOpt##name;
#endif

#ifndef DBC_STRING
    #define DBC_STRING(x) #x
#endif

// These predicate functions ONLY work on fixed-size arrays of bools
static inline size_t __dbc_countBoolImpl(const bool* arr, size_t len) { size_t count = 0; for(size_t i = 0; i < len; i++) { if (arr[i]) { count++; } } return count; }
static inline bool __dbc_anyBoolImpl(const bool* arr, size_t len) { for(size_t i = 0; i < len; i++) { if (arr[i]) { return true; } } return false; }
static inline bool __dbc_noneBoolImpl(const bool* arr, size_t len) { for(size_t i = 0; i < len; i++) { if (arr[i]) { return false; } } return true; }
static inline bool __dbc_allBoolImpl(const bool* arr, size_t len) { for(size_t i = 0; i < len; i++) { if (!arr[i]) { return false; } } return true; }

/** Returns true if any of the entries in a bool[] are true */
#define dbc_anyBool(array) __dbc_anyBoolImpl(array, sizeof(array) / sizeof(array[0]))

/** Returns true if all of the entries in a bool[] are false */
#define dbc_noneBool(array) __dbc_noneBoolImpl(array, sizeof(array) / sizeof(array[0]))

/** Returns true if all of the entries in a bool[] are true */
#define dbc_allBool(array) __dbc_allBoolImpl(array, sizeof(array) / sizeof(array[0]))

/** Counts the number of true values in a bool[] */
#define dbc_countBool(array) __dbc_countBoolImpl(array, sizeof(array) / sizeof(array[0]))

/** Sets result to true if value appears in array. */
#define dbc_matches(value, array, result) (result) = false; for(size_t i = 0; i < arraylen(array); i++) { if ((array)[i] == (value)) { (result) = true; break; } }
#define dbc_matchesExpr(array, result, expr) (result) = false; for(size_t i = 0; i < arraylen(array); i++) { if (expr) { (result) = true; break; } }

/** Check if a code falls into one of the "success" category codes */
#define dbc_success(code) (code == ERR_SUCCESS || code == ERR_SOFT_FAIL)

/** Initialize or double the size of a vector.
* Can catch allocation failures if you use an else block right after the macro, like
* dbc_vecExpand(...) else { error case }
*/
#define dbc_vecExpand(alloc, vec, cap) \
    size_t tgt = (cap) == 0 ? 10 : (cap) * 2; \
    void* newm = dbc_allocOrResize( \
        (alloc), \
        (vec), \
        (cap) * sizeof(*(vec)), \
        tgt * sizeof(*(vec)) \
    ); \
    if (newm) { \
        dbc_zeroNewMemory(newm, (cap) * sizeof(*(vec)), tgt * sizeof(*(vec))); \
        (vec) = newm; \
        (cap) = tgt; \
    }

#ifdef __cplusplus
    #define NO_COPY(typename) typename(const typename& other) = delete; typename& operator=(const typename& other) = delete;
    #define NO_MOVE(typename) typename(typename&& other) = delete; typename& operator=(typename&& other) = delete;
#else
    /** Try an operation, assigning the resulting code to the local code variable */
    #define try(expr) if ((code = (expr)))
#endif

#endif //DBC_MACROS_H

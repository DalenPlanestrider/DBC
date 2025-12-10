#ifndef DBC_OPTIONALS_H
#define DBC_OPTIONALS_H

#include "dbc/core/core.h"

/** Combined info about a number's size, signedness, and representation */
typedef enum DBCNumberType {
    DBC_NUMBER_NONE,
    DBC_NUMBER_BIT,
    DBC_NUMBER_U8,
    DBC_NUMBER_U16,
    DBC_NUMBER_U32,
    DBC_NUMBER_U64,
    DBC_NUMBER_I8,
    DBC_NUMBER_I16,
    DBC_NUMBER_I32,
    DBC_NUMBER_I64,
    DBC_NUMBER_F32,
    DBC_NUMBER_F64,
    DBC_NUMBER_SIZE,
    DBC_NUMBER_SSIZE,
    DBC_NUMBER_UINF,        // Later, if I decide to add some infinite length ints
    DBC_NUMBER_IINF,
} DBCNumberType;

/** A number, or an error. Use type field to verify the number type. */
typedef struct DBCOptNumber {
    bool valid;
    ErrorCode code;
    DBCNumberType type;
    union {
        uint8_t bit;
        uint8_t u8;
        uint16_t u16;
        uint32_t u32;
        uint64_t u64;
        int8_t i8;
        int16_t i16;
        int32_t i32;
        int64_t i64;
        float f32;
        double f64;
        size_t size;
        ssize_t ssize;
    } val;
} DBCOptNumber;

/** A pointer, or an error. Refer to the context received to know what type of pointer. */
typedef struct DBCOptPointer {
    bool valid;
    ErrorCode code;
    void* pointer;
} DBCOptPointer;

#endif //DBC_OPTIONALS_H

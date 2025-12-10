#ifndef DBC_BITFIELD_H
#define DBC_BITFIELD_H

#include "dbc/math/math.h"

DBC_MATH_PREAMBLE void dbc_bitfieldFill(void* field, uint8_t bit, size_t bitCount) {
    size_t byteCount = bitCount / 8;
    size_t bits = bitCount % 8;
    uint8_t* f = field;

    uint8_t byte = bit ? 0xFF : 0x00;

    for(size_t i = 0; i < byteCount; i++) {
        *f++ = byte;
    }

    for(size_t i = 0; i < bits; i++) {
        *f |= (bit << i);
    }
}

DBC_MATH_PREAMBLE bool dbc_bitfieldsBitEqual(void* field1, void* field2, size_t index) {
    size_t byteIndex = index / 8;
    size_t bitIndex = index % 8;

    uint8_t* f1 = field1;
    uint8_t* f2 = field2;

    f1 += byteIndex;
    f2 += byteIndex;

    return (*f1 & (1 << bitIndex)) == (*f2 & (1 << bitIndex));
}

DBC_MATH_PREAMBLE bool dbc_bitfieldsEqual(void* field1, void* field2, size_t bitLength) {
    size_t bytes = bitLength / 8;
    size_t bits = bitLength % 8;

    uint8_t* f1 = field1;
    uint8_t* f2 = field2;

    for(size_t i = 0; i < bytes; i++) {
        if (*f1++ != *f2++) { return false; }
    }

    for(size_t i = 0; i < bits; i++) {
        if (((*f1 >> i) & 1) != ((*f2 >> i) & 1)) { return false; }
    }

    return true;
}

DBC_MATH_PREAMBLE uint8_t dbc_bitfieldQuery(void* field, size_t index) {
    size_t byteIndex = index / 8;
    size_t bitIndex = index % 8;

    uint8_t* f = field;

    for(size_t i = 0; i < byteIndex; i++) { f++; }

    return (*f >> bitIndex) & 1;
}

DBC_MATH_PREAMBLE void dbc_bitfieldSet(void* field, size_t index, uint8_t bit) {
    size_t byteIndex = index / 8;
    size_t bitIndex = index % 8;

    uint8_t* f = field;
    f += byteIndex;

    if (bit) {
        *f |= (1 << bitIndex);
    }
    else {
        *f &= ~(1 << bitIndex);
    }
}

DBC_MATH_PREAMBLE ssize_t dbc_bitfieldNextZero(void* field, size_t bitLength) {
    size_t bytes = bitLength / 8;
    size_t bits = bitLength % 8;

    uint8_t* f = field;

    for(size_t i = 0; i < bytes; i++) {
        for(size_t j = 0; j < 8; j++) {
            uint8_t mask = (1 << j);

            if ((*f ^ mask) == mask) {
                return i * 8 + j;
            }
        }

        f++;
    }

    for(size_t i = 0; i < bits; i++) {
        uint8_t mask = (1 << i);

        if ((*f ^ mask) == mask) {
            return bytes * 8 + i;
        }
    }

    return -1;
}


#endif //DBC_BITFIELD_H

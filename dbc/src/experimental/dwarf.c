#include "dbc/experimental/dwarf.h"

uint32_t read_leb128(void** readHead) {
    uint32_t result = 0;
    int shift = 0;
    unsigned char byte;

    unsigned char** ptr = (unsigned char**)readHead;

    do {
        byte = *(*ptr)++;
        result |= (uint32_t)(byte & 0x7F) << shift;
        shift += 7;
    } while (byte & 0x80);

    return result;
}


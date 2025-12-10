#include "dbc/core.h"
#include "dbc/math.h"

PACKED_STRUCT(TestStruct_t {
    char x;
    uint64_t y;
} TestStruct);

bool paramChecker(void* p) {
    PARAM_CHECK(p, return false; )
    return true;
}

int main() {
    if (sizeof(TestStruct) != 9) {
        return 1;
    }

    // Not gonna test all of them, mostly just to ensure
    // it returns at least one valid string, and is named correctly
    const char* successName = dbc_errName(ERR_SUCCESS);

    if (
        successName[0] != 'E' ||
        successName[1] != 'R' ||
        successName[2] != 'R' ||
        successName[3] != '_' ||
        successName[4] != 'S' ||
        successName[5] != 'U' ||
        successName[6] != 'C' ||
        successName[7] != 'C' ||
        successName[8] != 'E' ||
        successName[9] != 'S' ||
        successName[10] != 'S'
    ) {
        return 2;
    }

    int minimum = MIN(3, 7);
    if (minimum != 3) { return 3; }

    int maximum = MAX(3, 7);
    if (maximum != 7) { return 4; }
 
    if (paramChecker(NULL)) { return 5; }

    int value = 0;

    defer(value = 1, value = 2) {
        if (value != 1) { return 6; }
    }

    if (value != 2) { return 7; }

    return 0;
}
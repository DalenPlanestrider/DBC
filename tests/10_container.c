#include "dbc/container.h"

typedef struct LargerType {
    int aNum;
    float aDec;
    void* aPtr;
} LargerType;

#define larger(val) (LargerType){ .aNum = val * 3, .aDec = (val * 3) + 1, .aPtr = (void*)((val * 3) + 2) };
#define largerEqual(v1p, v2p) ((v1p)->aNum == (v2p)->aNum && (v1p)->aDec == (v2p)->aDec && (v1p)->aPtr == (v2p)->aPtr)

int stableSparseArrayTest() {
    DBCStableSparseArray ssa = dbc_stableSparseArrayInit(LargerType, NULL);

    LargerType val1 = larger(1);
    LargerType val2 = larger(2);

    ssize_t i1 = dbc_stableSparseArrayInsert(&ssa, &val1);
    ssize_t i2 = dbc_stableSparseArrayInsert(&ssa, &val2);

    if (i1 == -1) { return 1; }
    if (i2 == -1) { return 2; }

    LargerType* r1 = dbc_stableSparseArrayAt(&ssa, i1);
    LargerType* r2 = dbc_stableSparseArrayAt(&ssa, i2);

    if (!r1) { return 3; }
    if (!r2) { return 4; }
    if (!largerEqual(&val1, r1)) { return 5; }
    if (!largerEqual(&val2, r2)) { return 6; }

    dbc_stableSparseArrayRemove(&ssa, i1);

    if (ssa.objCount != 1) { return 7; }

    LargerType* r3 = dbc_stableSparseArrayAt(&ssa, i1);
    LargerType* r4 = dbc_stableSparseArrayAt(&ssa, i2);

    if (r3) { return 8; }
    if (!r4) { return 9; }
    if (!largerEqual(&val2, r4)) { return 10; }

    dbc_stableSparseArrayDeinit(&ssa);
    
    return 0;
}


int main() {
    int code = 0;

    if ((code = stableSparseArrayTest())) { return code; }

    return 0;
}
#include "dbc/container/stablearray.h"
#include "dbc/core/log.h"

static bool __dbc_saIterEquals(DBCIter* self, DBCIter* other) {
    return self->container == other->container && self->defaultData.index.value == other->defaultData.index.value;
}

static void* __dbc_saIterDeref(DBCIter* self) {
    DBCStableArray* arr = self->container;

    if (self->defaultData.index.value == SIZE_MAX) {
        return NULL;
    }

    return ((uint8_t*)arr->objects) + (self->defaultData.index.value * arr->typeSize);
}

static ErrorCode __dbc_saIterNext(DBCIter* self) {
    DBCStableArray* arr = self->container;

    if (self->defaultData.index.value == SIZE_MAX) {
        return ERR_INVALID_STATE;
    }

    if (++self->defaultData.index.value >= arr->objCount) {
        self->defaultData.index.value = SIZE_MAX;
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_saIterPrev(DBCIter* self) {
    DBCStableArray* arr = self->container;

    if (self->defaultData.index.value == SIZE_MAX) { return ERR_INVALID_STATE; }

    if (self->defaultData.index.value == 0) { self->defaultData.index.value = SIZE_MAX; }
    else { self->defaultData.index.value--; }

    return ERR_SUCCESS;
}

DBCIter __dbc_stableArrayBegin(void* array) {
    return (DBCIter){
        .container = array,
        .defaultData.index.value = ((DBCStableArray*)array)->objCount == 0 ? SIZE_MAX : 0,
        .deref = __dbc_saIterDeref,
        .equals = __dbc_saIterEquals,
        .next = __dbc_saIterNext,
        .prev = __dbc_saIterPrev
    };
}

DBCIter __dbc_stableArrayEnd(void* array) {
    return (DBCIter){
        .container = array,
        .defaultData.index.value = SIZE_MAX,
        .deref = __dbc_saIterDeref,
        .equals = __dbc_saIterEquals,
        .next = __dbc_saIterNext,
        .prev = __dbc_saIterPrev
    };
}

void dbc_stableArrayDeinit(DBCStableArray* array) {
    if (!array || !array->allocator) { return; }

    dbc_free(array->allocator, array->objects);
    dbc_free(array->allocator, array->indices);
    dbc_free(array->allocator, array->reverseIndices);
}

ErrorCode dbc_stableArrayInsert(DBCStableArray* array, ssize_t index, void* object) {
    if (!array || !array->allocator || index < 0) { return ERR_ILLEGAL_PARAMS; }
    DBC_ASSERT(array->typeSize > 0, "BSA in invalid state for insertion, type size = 0 is bad");

    if (index >= array->indexCap) {
        ssize_t targetSize = array->indexCap == 0 ? 10 : array->indexCap * 2;
        while(targetSize <= index) { targetSize *= 2; }

        ssize_t* newIndices = dbc_allocOrResize(
            array->allocator,
            array->indices,
            array->indexCap * sizeof(ssize_t),
            targetSize * sizeof(ssize_t)
        );

        if (!newIndices) { return ERR_ALLOC_FAIL; }

        for(ssize_t i = array->indexCap; i < targetSize; i++) {
            newIndices[i] = -1;
        }

        array->indexCap = targetSize;
        array->indices = newIndices;
    }

    if (array->objCount >= array->objCap) {
        ssize_t targetSize = array->objCap == 0 ? 10 : array->objCap * 2;

        void* newArr = dbc_allocOrResize(
            array->allocator,
            array->objects,
            array->objCount * array->typeSize,
            targetSize * array->typeSize
        );

        if (!newArr) { return ERR_ALLOC_FAIL; }

        array->objCap = targetSize;
        array->objects = newArr;
    }

    ssize_t existingIndex = array->indices[index];
    ssize_t toPlaceAt = -1;

    if (existingIndex == -1) {
        toPlaceAt = array->objCount;
        array->indices[index] = toPlaceAt;
    }
    else {
        toPlaceAt = existingIndex;
    }

    if (toPlaceAt >= array->reverseCap) {
        ssize_t targetSize = array->reverseCap == 0 ? 10 : array->reverseCap * 2;

        ssize_t* newReverse = dbc_allocOrResize(
            array->allocator,
            array->reverseIndices,
            array->reverseCap * sizeof(ssize_t),
            targetSize * sizeof(ssize_t)
        );

        if (!newReverse) { return ERR_ALLOC_FAIL; }

        for(ssize_t i = array->reverseCap; i < targetSize; i++) {
            newReverse[i] = -1;
        }

        array->reverseIndices = newReverse;
        array->reverseCap = targetSize;
    }

    if (existingIndex == -1) {
        array->indexCount++;
        array->objCount++;
        array->reverseCount++;
    }

    array->reverseIndices[toPlaceAt] = index;
    uint8_t* mem = array->objects;
    memcpy(mem + (toPlaceAt * array->typeSize), object, array->typeSize);

    return ERR_SUCCESS;
}

void* dbc_stableArrayAt(DBCStableArray* array, ssize_t index) {
    if (!array || array->objCount == 0 || index < 0 || index >= array->indexCap) { return NULL; }

    ssize_t idx = array->indices[index];
    if (idx == -1) { return NULL; }

    uint8_t* mem = array->objects;
    return mem + (idx * array->typeSize);
}

void dbc_stableArrayClear(DBCStableArray* array) {
    if (!array || array->objCount == 0) { return; }

    array->objCount = 0;
    array->reverseCount = 0;
    array->indexCount = 0;

    if (array->indices) {
        for(size_t i = 0; i < array->indexCap; i++) { array->indices[i] = -1; }
    }

    if (array->reverseIndices) {
        for(size_t i = 0; i < array->reverseCap; i++) { array->reverseIndices[i] = -1; }
    }
}

void dbc_stableArrayRemove(DBCStableArray* array, ssize_t index) {
    if (!array || array->objCount == 0 || index < 0 || index >= array->indexCap) { return; }

    ssize_t idx = array->indices[index];
    if (idx == -1) { return; }

    if (array->objCount == 1) {
        array->objCount--;
        array->indexCount--;
        array->reverseCount--;

        array->indices[index] = -1;
        array->reverseIndices[idx] = -1;
        return;
    }

    // Remove the item by swapping it with the final

    // Get the object array index of the final object
    ssize_t final = array->objCount - 1;

    // Get the bound index of that object
    ssize_t finalIndex = array->reverseIndices[final];

    // Move the bindings, so that the final's bound index points to the removed item's object array index
    array->indices[index] = -1;
    array->indices[finalIndex] = idx;

    // Update the reverse indices to reflect that move
    array->reverseIndices[final] = -1;
    array->reverseIndices[idx] = finalIndex;

    // Then move the object
    uint8_t* mem = array->objects;
    memcpy(mem + (idx * array->typeSize), mem + (final * array->typeSize), array->typeSize);

    array->objCount--;
    array->indexCount--;
    array->reverseCount--;
}

ssize_t dbc_stableArrayIndex(DBCStableArray* array, const void* object) {
    if (!array || array->objCount == 0) { return -1; }

    for(ssize_t i = 0; i < array->objCount; i++) {
        const uint8_t* obj = ((uint8_t*)array->objects) + (i * array->typeSize);
        if (memcmp(obj, object, array->typeSize) == 0) {
            return i;
        }
    }

    return -1;
}

bool dbc_stableArrayContains(DBCStableArray* array, ssize_t index) {
    if (!array || array->objCount == 0 || index < 0 || index >= array->indexCap) { return false; }
    return array->indices[index] != -1;
}

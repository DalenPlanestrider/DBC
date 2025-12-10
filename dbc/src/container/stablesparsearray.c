#include "dbc/container/stablesparsearray.h"

static ErrorCode __dbc_stableSparseArrayIterNext(DBCIter* self) {
    if (self->defaultData.index.value == SIZE_MAX) { return ERR_INVALID_STATE; }

    DBCStableSparseArray* array = self->container;

    if (++self->defaultData.index.value == (size_t)array->objCount) {
        self->defaultData.index.value = SIZE_MAX;
    }

    return ERR_SUCCESS;
}

static bool __dbc_stableSparseArrayIterEquals(DBCIter* self, DBCIter* other) {
    if (self && other) {
        return self->container == other->container && self->defaultData.index.value == other->defaultData.index.value;
    }
    else {
        return self == other;
    }
}

static void* __dbc_stableSparseArrayIterDeref(DBCIter* self) {
    if (self->defaultData.index.value == SIZE_MAX) {
        return NULL;
    }

    DBCStableSparseArray* array = self->container;
    char* arrayMem = array->objects;
    arrayMem += (self->defaultData.index.value * array->typeSize);

    return arrayMem;
}

DBCIter __dbc_stableSparseArrayBegin(void* array) {
    return (DBCIter) {
        .container = array,
        .defaultData.index.value = ((DBCStableSparseArray*)array)->objCount == 0 ? SIZE_MAX : 0,
        .next = __dbc_stableSparseArrayIterNext,
        .equals = __dbc_stableSparseArrayIterEquals,
        .deref = __dbc_stableSparseArrayIterDeref
    };
}

DBCIter __dbc_stableSparseArrayEnd(void* array) {
    return (DBCIter){
        .container = array,
        .defaultData.index.value = SIZE_MAX,
        .next = __dbc_stableSparseArrayIterNext,
        .equals = __dbc_stableSparseArrayIterEquals,
        .deref = __dbc_stableSparseArrayIterDeref
    };
}

void dbc_stableSparseArrayDeinit(DBCStableSparseArray* array) {
    if (!array->allocator) { return; }

    dbc_free(array->allocator, array->objects);
    dbc_free(array->allocator, array->indices);
    dbc_free(array->allocator, array->reverseIndices);

    memset(array, 0, sizeof(*array));
}

ssize_t dbc_stableSparseArrayInsert(DBCStableSparseArray* array, void* object) {
    if (array->objCount >= array->objCap) {
        ssize_t targetSize = array->objCap == 0 ? 10 : array->objCap * 2;

        void* newObjects = dbc_allocOrResize(
            array->allocator,
            array->objects,
            array->objCap * array->typeSize,
            targetSize * array->typeSize
        );

        if (!newObjects) { return -1; }
        array->objects = newObjects;
        array->objCap = targetSize;
    }

    if (array->indexCount >= array->indexCap) {
        ssize_t targetSize = array->indexCap == 0 ? 10 : array->indexCap * 2;

        void* newIndices = dbc_allocOrResize(
            array->allocator,
            array->indices,
            array->indexCap * sizeof(ssize_t),
            targetSize * sizeof(ssize_t)
        );

        if (!newIndices) { return -1; }
        array->indices = newIndices;
        array->indexCap = targetSize;
    }

    if (array->reverseCount >= array->reverseCap) {
        ssize_t targetSize = array->reverseCap == 0 ? 10 : array->reverseCap * 2;

        void* newReverse = dbc_allocOrResize(
            array->allocator,
            array->reverseIndices,
            array->reverseCap * sizeof(ssize_t),
            targetSize * sizeof(ssize_t)
        );

        if (!newReverse) { return -1; }
        array->reverseIndices = newReverse;
        array->reverseCap = targetSize;
    }

    char* target = array->objects;
    target += (array->typeSize * array->objCount);

    memcpy(target, object, array->typeSize);

    array->indices[array->indexCount] = array->objCount;
    array->reverseIndices[array->objCount] = array->indexCount;

    ssize_t retIndex = array->indexCount + array->bias;

    array->objCount++;
    array->indexCount++;
    array->reverseCount++;

    return retIndex;
}

void* dbc_stableSparseArrayAt(DBCStableSparseArray* array, ssize_t index) {
    ssize_t interalIndex = index - array->bias;
    if (interalIndex < 0 || interalIndex >= array->indexCount) { return NULL; }

    ssize_t objIndex = array->indices[interalIndex];

    if (objIndex == -1)  { return NULL; }

    char* target = array->objects;
    target += (objIndex * array->typeSize);

    return target;
}

void dbc_stableSparseArrayRemove(DBCStableSparseArray* array, ssize_t index) {
    ssize_t interalIndex = index - array->bias;
    if (interalIndex < 0 || interalIndex >= array->indexCount) { return; }

    ssize_t objIndex = array->indices[interalIndex];

    if (objIndex < 0)  { return; }

    // 1. shift all objects down 1
    // 2. subtract one from each index
    // 3. shift all reverse indices down 1
    for(ssize_t i = objIndex; i < array->objCount - 1; i++) {
        char* target = array->objects;
        target += (i * array->typeSize);

        memcpy(target, target + array->typeSize, array->typeSize);

        array->indices[array->reverseIndices[i + 1]]--;
        array->reverseIndices[i] = array->reverseIndices[i + 1];
    }

    // Remove the trailing reverse index
    array->reverseIndices[array->reverseCount - 1] = -1;

    // Remove the index for the removed object
    array->indices[objIndex] = -1;

    array->objCount--;
    array->reverseCount--;
}

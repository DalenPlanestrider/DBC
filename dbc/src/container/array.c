#include "dbc/container/array.h"
#include "dbc/core/log.h"

void dbc_arrayDeinit(DBCArray* array) {
    if (array->allocator) {
        dbc_free(array->allocator, array->array);
        memset(array, 0, sizeof(DBCArray));
    }
}

ErrorCode dbc_arrayPush(DBCArray* array, void* object) {
    PARAM_CHECK(array && object,  return ERR_ILLEGAL_PARAMS; );

    if (array->size >= array->cap) {
        size_t target = array->cap == 0 ? 10 : array->cap * 2;

        void* newMem = dbc_allocOrResize(
            array->allocator,
            array->array,
            array->cap * array->typeSize,
            target * array->typeSize
        );

        if (!newMem) { return ERR_ALLOC_FAIL; }

        array->array = newMem;
        array->cap = target;
    }

    char* arrmem = array->array;
    memcpy(arrmem + (array->size * array->typeSize), object, array->typeSize);
    array->size++;
    return ERR_SUCCESS;
}

ErrorCode dbc_arrayPop(DBCArray* array) {
    if (!array) { return ERR_ILLEGAL_PARAMS; }
    if (!array->allocator || array->size == 0) { return ERR_INVALID_STATE; }

    array->size--;
    return ERR_SUCCESS;
}

ErrorCode dbc_arrayInsert(DBCArray* array, size_t index, void* object) {
    if (index > array->size) { return ERR_OUT_OF_BOUNDS; }

    if (array->size >= array->cap) {
        size_t target = array->cap == 0 ? 10 : array->cap * 2;
        void* newMem = dbc_allocOrResize(
            array->allocator,
            array->array,
            array->cap * array->typeSize,
            target * array->typeSize
        );

        if (!newMem) { return ERR_ALLOC_FAIL; }
        array->array = newMem;
        array->cap = target;
    }

    char* arrmem = array->array;
    size_t offset = index * array->typeSize;

    memmove(arrmem + (offset + array->typeSize), arrmem + offset, (array->size - index) * array->typeSize);
    memcpy(arrmem + offset, object, array->typeSize);
    array->size++;
    return ERR_SUCCESS;
}

ErrorCode dbc_arrayErase(DBCArray* array, size_t index) {
    if (index >= array->size) { return ERR_OUT_OF_BOUNDS; }

    if (array->size == 1) {
        array->size--;
        return ERR_SUCCESS;
    }

    char* arrmem = array->array;
    size_t offset = index * array->typeSize;

    memmove(arrmem + offset, arrmem + (offset + array->typeSize), (array->size - index - 1) * array->typeSize);
    array->size--;
    return ERR_SUCCESS;
}

void dbc_arrayClear(DBCArray* array) {
    array->size = 0;
}

void* dbc_arrayAt(DBCArray* array, size_t index) {
    if (!array || index >= array->size) { return NULL; }

    uint8_t* arrmem = array->array;
    return arrmem + (index * array->typeSize);
}

ErrorCode dbc_arrayReserve(DBCArray* array, size_t count) {
    if (count <= array->cap) { return ERR_SUCCESS; }

    void* newm = dbc_allocOrResize(
        array->allocator,
        array->array,
        array->cap * array->typeSize,
        count * array->typeSize
    );

    if (!newm) { return ERR_ALLOC_FAIL; }

    array->array = newm;
    array->cap = count;

    return ERR_SUCCESS;
}


static ErrorCode __dbc_arrayIterNext(DBCIter* iter) {
    DBCArray* array = iter->container;

    if (iter->defaultData.index.value == array->size) {
        return ERR_INVALID_STATE;
    }

    iter->defaultData.index.value++;
    return ERR_SUCCESS;
}

static ErrorCode __dbc_arrayIterPrev(DBCIter* iter) {
    if (iter->defaultData.index.value == 0) {
        return ERR_INVALID_STATE;
    }

    iter->defaultData.index.value--;
    return ERR_SUCCESS;
}

static bool __dbc_arrayIterEquals(DBCIter* a, DBCIter* b) {
    return a->container == b->container && a->defaultData.index.value == b->defaultData.index.value;
}

static void* __dbc_arrayIterDeref(DBCIter* iter) {
    if (iter->defaultData.index.value == ((DBCArray*)iter->container)->size) {
        return NULL;
    }

    DBCArray* array = iter->container;
    char* arrmem = array->array;

    return arrmem + (iter->defaultData.index.value * array->typeSize);
}

DBCIter __dbc_arrayBegin(void* a) {
    DBCArray* array = a;

    if (!array) { return (DBCIter){ .container = NULL }; }

    return (DBCIter){
        .container = array,
        .defaultData = {
            .index = { .value = 0}
        },
        .next = __dbc_arrayIterNext,
        .prev = __dbc_arrayIterPrev,
        .equals = __dbc_arrayIterEquals,
        .deref = __dbc_arrayIterDeref
    };
}

DBCIter __dbc_arrayEnd(void* a) {
    DBCArray* array = a;

    if (!array) { return (DBCIter){ .container = NULL }; }

    return (DBCIter){
        .container = array,
        .defaultData = {
            .index = { .value = array->size }
        },
        .next = __dbc_arrayIterNext,
        .prev = __dbc_arrayIterPrev,
        .equals = __dbc_arrayIterEquals,
        .deref = __dbc_arrayIterDeref
    };
}

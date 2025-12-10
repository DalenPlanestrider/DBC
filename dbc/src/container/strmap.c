#include "dbc/container/strmap.h"
#include "dbc/math/hash.h"

size_t __dbc_strmapDefaultHash(const char* key) {
    return fnv64Str(key);
}

void dbc_strmapDeinit(DBCStrMap* map) {
    if (!map->generalAlloc) { return; }

    DBCAllocator* nalloc = map->nodeAlloc ? map->nodeAlloc : map->generalAlloc;

    for(size_t i = 0; i < map->cap; i++) {
        if (map->keys[i]) {
            dbc_free(nalloc, map->values[i]);
            dbc_free(map->generalAlloc, map->keys[i]);
        }
    }

    dbc_free(map->generalAlloc, map->keys);
    dbc_free(map->generalAlloc, map->values);

    memset(map, 0, sizeof(DBCStrMap));
}

void* dbc_strmapAt(DBCStrMap* map, const char* key) {
    size_t index = map->hash(key) % map->cap;

    while(map->keys[index]) {
        if (map->keys[index]->data[0] == key[0]) {
            if (dbc_strequalStrToC(map->keys[index], key)) {
                return map->values[index];
            }
        }

        index = (index + 1) % map->cap;
    }

    return NULL;
}

ErrorCode dbc_strmapInsert(DBCStrMap* map, const char* key, const void* object) {
    if (map->cap == 0) {
        if (map->generalAlloc == NULL) {
            map->generalAlloc = dbc_globalAllocator();
            if (!map->generalAlloc) { return ERR_NO_ALLOCATOR; }
        }

        DBCAllocator* nalloc = map->nodeAlloc ? map->nodeAlloc : map->generalAlloc;

        str** strs = dbc_alloc(map->generalAlloc, 17 * sizeof(str*));
        if (!strs) { return ERR_ALLOC_FAIL; }

        void** objs = dbc_alloc(nalloc, 17 * sizeof(void*));
        if (!objs) {
            dbc_free(map->generalAlloc, strs);
            return ERR_ALLOC_FAIL;
        }

        memset(strs, 0, 17 * sizeof(str*));

        map->keys = strs;
        map->values = objs;
        map->cap = 17;
    }

    size_t index = map->hash(key) % map->cap;

    while(map->keys[index]) {
        if (map->keys[index]->data[0] == key[0]) {
            if (dbc_strequalStrToC(map->keys[index], key)) {
                memcpy(map->values[index], object, map->typeSize);
                return ERR_SUCCESS;
            }
        }

        index = (index + 1) % map->cap;
    }

    DBCAllocator* nalloc = map->nodeAlloc ? map->nodeAlloc : map->generalAlloc;

    map->keys[index] = dbc_strdupC(map->generalAlloc, key);
    if (!map->keys[index]) { return ERR_ALLOC_FAIL; }

    map->values[index] = dbc_alloc(nalloc, map->typeSize);
    if (!map->values[index]) {
        dbc_free(map->generalAlloc, map->keys[index]);
        map->keys[index] = NULL;
        return ERR_ALLOC_FAIL;
    }

    memcpy(map->values[index], object, map->typeSize);

    map->size++;
    return ERR_SUCCESS;
}

ErrorCode dbc_strmapErase(DBCStrMap* map, const char* key) {
    if (map->cap == 0) { return ERR_INVALID_STATE; }

    size_t index = map->hash(key) % map->cap;

    while(map->keys[index]) {
        if (map->keys[index]->data[0] == key[0]) {
            if (dbc_strequalStrToC(map->keys[index], key)) {
                return ERR_SUCCESS;
            }
        }
    }

    return ERR_NO_MATCH;
}

bool dbc_strmapContains(DBCStrMap* map, const char* key) {
    if (map->cap == 0) { return false; }

    size_t index = map->hash(key) % map->cap;

    while(map->keys[index]) {
        if (map->keys[index]->data[0] == key[0]) {
            if (dbc_strequalStrToC(map->keys[index], key)) {
                return true;
            }
        }
    }

    return false;
}

static ErrorCode __dbc_strmapKeyIterNext(DBCIter* iter) {
    if (iter->defaultData.index.value == SIZE_MAX) { return ERR_INVALID_STATE; }

    DBCStrMap* map = iter->container;

    iter->defaultData.index.value++;

    while(!map->keys[iter->defaultData.index.value] && iter->defaultData.index.value < map->cap) {
        iter->defaultData.index.value++;
    }

    if (iter->defaultData.index.value == map->cap) {
        iter->defaultData.index.value = SIZE_MAX;
    }

    return ERR_SUCCESS;
}

static bool __dbc_strmapKeyIterEquals(DBCIter* a, DBCIter* b) {
    return a->container == b->container && a->defaultData.index.value == b->defaultData.index.value;
}

static void* __dbc_strmapKeyIterDeref(DBCIter* a) {
    if (a->defaultData.index.value == SIZE_MAX) {
        return NULL;
    }

    DBCStrMap* map = a->container;
    return map->keys[a->defaultData.index.value];
}

static ErrorCode __dbc_strmapValueIterNext(DBCIter* iter) {
    if (iter->defaultData.index.value == SIZE_MAX) { return ERR_INVALID_STATE; }

    DBCStrMap* map = iter->container;

    iter->defaultData.index.value++;

    while(!map->keys[iter->defaultData.index.value] && iter->defaultData.index.value < map->cap) {
        iter->defaultData.index.value++;
    }

    if (iter->defaultData.index.value == map->cap) {
        iter->defaultData.index.value = SIZE_MAX;
    }

    return ERR_SUCCESS;
}

static bool __dbc_strmapValueIterEquals(DBCIter* a, DBCIter* b) {
    return a->container == b->container && a->defaultData.index.value == b->defaultData.index.value;
}

static void* __dbc_strmapValueIterDeref(DBCIter* a) {
    if (a->defaultData.index.value == SIZE_MAX) {
        return NULL;
    }

    DBCStrMap* map = a->container;
    return map->values[a->defaultData.index.value];
}


DBCIter dbc_strmapBeginKeys(DBCStrMap* map) {
    size_t index = 0;

    while(!map->keys[index] && index < map->cap) {
        index++;
    }

    if (index == map->cap) {
        return (DBCIter){
            .container = map,
            .defaultData.index.value = SIZE_MAX,
            .next = __dbc_strmapKeyIterNext,
            .equals = __dbc_strmapKeyIterEquals,
            .deref = __dbc_strmapKeyIterDeref
        };
    }
    else {
        return (DBCIter){
            .container = map,
            .defaultData.index.value = index,
            .next = __dbc_strmapKeyIterNext,
            .equals = __dbc_strmapKeyIterEquals,
            .deref = __dbc_strmapKeyIterDeref
        };
    }
}

DBCIter dbc_strmapBeginValues(DBCStrMap* map) {
    size_t index = 0;

    while(!map->keys[index] && index < map->cap) {
        index++;
    }

    if (index == map->cap) {
        return (DBCIter){
            .container = map,
            .defaultData.index.value = SIZE_MAX,
            .next = __dbc_strmapValueIterNext,
            .equals = __dbc_strmapValueIterEquals,
            .deref = __dbc_strmapValueIterDeref
        };
    }
    else {
        return (DBCIter){
            .container = map,
            .defaultData.index.value = index,
            .next = __dbc_strmapValueIterNext,
            .equals = __dbc_strmapValueIterEquals,
            .deref = __dbc_strmapValueIterDeref
        };
    }
}

DBCIter dbc_strmapEndKeys(DBCStrMap* map) {
    return (DBCIter){
        .container = map,
        .defaultData.index.value = SIZE_MAX,
        .next = __dbc_strmapKeyIterNext,
        .equals = __dbc_strmapKeyIterEquals,
        .deref = __dbc_strmapKeyIterDeref
    };
}

DBCIter dbc_strmapEndValues(DBCStrMap* map) {
     return (DBCIter){
        .container = map,
        .defaultData.index.value = SIZE_MAX,
        .next = __dbc_strmapValueIterNext,
        .equals = __dbc_strmapValueIterEquals,
        .deref = __dbc_strmapValueIterDeref
    };
}

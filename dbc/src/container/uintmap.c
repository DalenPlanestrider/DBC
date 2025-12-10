#include "dbc/container/uintmap.h"
#include "dbc/math/hash.h"

#define nodeSize(typeSize) (sizeof(DBCUintMapNode) + typeSize)


// Some debugging tools
#if 0

#include "dbc/core/log.h"

static void dumpArray(void* array, size_t nodeSize, size_t cap) {
    uint8_t* a = array;

    for(size_t i = 0; i < cap; i++) {
        DBCUintMapNode* node = (DBCUintMapNode*)(a + (nodeSize * i));
        const char* string = NULL;

        switch(node->status) {
            case DBC_UINTMAP_UNUSED: string = "DBC_UINTMAP_UNUSED"; break;
            case DBC_UINTMAP_DELETED: string = "DBC_UINTMAP_DELETED"; break;
            case DBC_UINTMAP_OCCUPIED: string = "DBC_UINTMAP_OCCUPIED"; break;
            default:
                string = "Broken composite key";
                break;
        }

        DBC_INFO("Node {size_t} \\{ state: {char*}, key: {uint64_t} }}", i, string, node->key);
    }
}
#endif

DBCUintMapNode* dbc_uintMapProbeUnused(void* array, size_t typeSize, uint64_t key, size_t capacity) {
    if (capacity == 0) { return NULL; }

    uint64_t hash = splitMix64u(key);
    uint64_t i = hash % capacity;


    uint8_t* arr = array;
    DBCUintMapNode* node = ((DBCUintMapNode*)(arr + (i * nodeSize(typeSize))));

    while(node->status != DBC_UINTMAP_UNUSED) {
        if (node->status == DBC_UINTMAP_OCCUPIED && node->key == key) {
            return node;
        }

        i = (i + 1) % capacity;
        node = ((DBCUintMapNode*)(arr + (i * nodeSize(typeSize))));
    }

    return NULL;
}

DBCUintMapNode* dbc_uintMapProbeAvailable(void* array, size_t typeSize, uint64_t key, size_t capacity) {
    uint64_t hash = splitMix64u(key);
    uint64_t i = hash % capacity;

    uint8_t* arr = array;
    DBCUintMapNode* node = ((DBCUintMapNode*)(arr + (i * nodeSize(typeSize))));

    while(node->status == DBC_UINTMAP_OCCUPIED) {
        i = (i + 1) % capacity;
        node = ((DBCUintMapNode*)(arr + (i * nodeSize(typeSize))));
    }

    return node;
}

void dbc_uintMapDeinit(DBCUintMap* map) {
    if (!map) { return; }

    dbc_uintMapClear(map);

    if (map->allocator) {
        dbc_free(map->allocator, map->array);
    }

    memset(map, 0, sizeof(*map));
}

void* dbc_uintMapAt(DBCUintMap* map, uint64_t key) {
    DBCUintMapNode* node = dbc_uintMapProbeUnused(map->array, map->typeSize, key, map->cap);
    return node && node->status == DBC_UINTMAP_OCCUPIED ? node->data : NULL;
}

void dbc_uintMapErase(DBCUintMap* map, uint64_t key) {
    DBCUintMapNode* node = dbc_uintMapProbeUnused(map->array, map->typeSize, key, map->cap);
    if (node && node->status == DBC_UINTMAP_OCCUPIED) {
        node->status = DBC_UINTMAP_DELETED;
    }
}

static ErrorCode rehash(DBCUintMap* map) {
    size_t newCap = map->cap == 0 ? 10 : map->cap * 2;

    uint8_t* newArray = dbc_alloc(map->allocator, nodeSize(map->typeSize) * newCap);
    if (!newArray) { return ERR_ALLOC_FAIL; }

    memset(newArray, 0, nodeSize(map->typeSize) * newCap);

    if (map->size == 0) {
        goto end;
    }

    uint8_t* array = map->array;

    for(size_t i = 0; i < map->cap; i++) {
        DBCUintMapNode* node = ((DBCUintMapNode*)(array + (i * nodeSize(map->typeSize))));

        if (node->status != DBC_UINTMAP_OCCUPIED) {
            continue;
        }

        DBCUintMapNode* newNode = dbc_uintMapProbeAvailable(newArray, map->typeSize, node->key, newCap);

        memcpy(newNode, node, nodeSize(map->typeSize));
    }

end:
    dbc_free(map->allocator, map->array);
    map->array = newArray;
    map->cap = newCap;
    return ERR_SUCCESS;
}

ErrorCode dbc_uintMapInsert(DBCUintMap* map, uint64_t key, void* object) {
    ErrorCode code;

    if (map->cap > 0) {
        double load = (double)map->size / (double)map->cap;
        if (load > map->maxLoad) {
            if ((code = rehash(map))) { return code; }
        }
    }
    else {
        if ((code = rehash(map))) { return code; }
    }

    DBCUintMapNode* node = dbc_uintMapProbeAvailable(map->array, map->typeSize, key, map->cap);
    if (!node) { return ERR_INSUFFICIENT_SPACE; }

    node->status = DBC_UINTMAP_OCCUPIED;
    node->key = key;
    memcpy(node->data, object, map->typeSize);

    map->size++;

    return ERR_SUCCESS;
}

void dbc_uintMapClear(DBCUintMap* map) {
    if (map) {
        if (map->array) {
            memset(map->array, 0, nodeSize(map->typeSize) * map->cap);
        }

        map->size = 0;
    }
}

static bool __dbc_uintMapIterEqual(DBCIter* a, DBCIter* b) {
    return a->container == b->container && a->defaultData.index.value == b->defaultData.index.value;
}

static ErrorCode __dbc_uintMapIterNext(DBCIter* self) {
    DBCUintMap* m = self->container;
    uint8_t* array = m->array;

    self->defaultData.index.value++;

    for(; self->defaultData.index.value < m->cap; self->defaultData.index.value++) {
        DBCUintMapNode* node = (DBCUintMapNode*)(array + (nodeSize(m->typeSize) * self->defaultData.index.value));
        if (node->status == DBC_UINTMAP_OCCUPIED) { break; }
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_uintMapIterPrev(DBCIter* self) {
    DBCUintMap* m = self->container;
    uint8_t* array = m->array;

    for(; self->defaultData.index.value > 0; self->defaultData.index.value--) {
        DBCUintMapNode* node = (DBCUintMapNode*)(array + (nodeSize(m->typeSize) * self->defaultData.index.value));
        if (node->status == DBC_UINTMAP_OCCUPIED) { break; }
    }

    DBCUintMapNode* node = (DBCUintMapNode*)(array + (nodeSize(m->typeSize) * self->defaultData.index.value));

    return ERR_SUCCESS;
}

static void* __dbc_uintMapIterDeref(DBCIter* self) {
    DBCUintMap* m = self->container;
    uint8_t* array = m->array;

    if (self->defaultData.index.value == m->cap) {
        return NULL;
    }

    DBCUintMapNode* node = (DBCUintMapNode*)(array + (nodeSize(m->typeSize) * self->defaultData.index.value));

    if (node->status != DBC_UINTMAP_OCCUPIED) {
        return NULL;
    }

    return node->data;
}


DBCIter __dbc_uintMapBegin(void* map) {
    DBCUintMap* m = map;
    uint8_t* array = m->array;

    size_t firstValidIndex = 0;
    for(; firstValidIndex < m->cap; firstValidIndex++) {
        DBCUintMapNode* node = (DBCUintMapNode*)(array + (nodeSize(m->typeSize) * firstValidIndex));
        if (node->status == DBC_UINTMAP_OCCUPIED) { break; }
    }

    return (DBCIter){
        .container = map,
        .defaultData.index.value = firstValidIndex,
        .equals = __dbc_uintMapIterEqual,
        .next = __dbc_uintMapIterNext,
        .prev = __dbc_uintMapIterPrev,
        .deref = __dbc_uintMapIterDeref,
    };
}

DBCIter __dbc_uintMapEnd(void* map) {
    DBCUintMap* m = map;

    return (DBCIter){
        .container = map,
        .defaultData.index.value = m->cap,
        .equals = __dbc_uintMapIterEqual,
        .next = __dbc_uintMapIterNext,
        .prev = __dbc_uintMapIterPrev,
        .deref = __dbc_uintMapIterDeref,
    };
}

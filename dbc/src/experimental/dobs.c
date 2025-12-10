#include "dbc/experimental/dobs.h"
#include "dbc/math/hash.h"
#include "dbc/core/log.h"

#define INITIAL_KEYS 50
#define INITIAL_NODES 5
#define RESIZE_FACTOR 2
#define LOAD_FACTOR(cap) ((cap / 4) * 3)

ErrorCode dbc_dobsInit(DBCDOBS* dobs, DBCAllocator* nullable allocator) {
    memset(dobs, 0, sizeof(*dobs));
    dobs->allocator = allocator ? allocator : dbc_globalAllocator();
    return ERR_SUCCESS;
}

void dbc_dobsDeinit(DBCDOBS* dobs) {
    if (!dobs || !dobs->allocator) { return; }

    for(size_t i = 0; i < dobs->stringCount; i++) {
        dbc_free(dobs->stringTable[i]->allocator, dobs->stringTable[i]);
    }

    dbc_free(dobs->allocator, dobs->stringTable);

    dbc_dobsClearNodes(dobs);
    dbc_free(dobs->allocator, dobs->nodes);
    memset(dobs, 0, sizeof(*dobs));
}

DBCDOBSKey dbc_dobsKeyCreate(DBCDOBS* dobs, strview key) {
    DBCDOBSKey existingKey = dbc_dobsKeyGet(dobs, key);
    if (existingKey.data) { return existingKey; }

    if (dobs->stringCount >= LOAD_FACTOR(dobs->stringCap)) {
        size_t tgt = dobs->stringCap == 0 ? INITIAL_KEYS : dobs->stringCap * RESIZE_FACTOR;
        str** newm = dbc_alloc(dobs->allocator, tgt * sizeof(*dobs->stringTable));
        if (!newm) { return (DBCDOBSKey){0}; }
        memset(newm, 0, tgt * sizeof(*newm));

        for(size_t i = 0; i < dobs->cap; i++) {
            if (dobs->stringTable[i]) {
                uint64_t hash = fnv64(dobs->stringTable[i]->data, dobs->stringTable[i]->len) % tgt;

                while(newm[hash]) {
                    hash = (hash + 1) % dobs->stringCap;
                }

                newm[hash] = dobs->stringTable[i];
            }
        }

        dbc_free(dobs->allocator, dobs->stringTable);
        dobs->stringTable = newm;
        dobs->stringCap = tgt;
    }

    str* cpy = dbc_strdup(dobs->allocator, key);
    if (!cpy) { return (DBCDOBSKey){0}; }

    uint64_t hash = fnv64(key.data, key.len) % dobs->stringCap;
    while(dobs->stringTable[hash]) {
        hash = (hash + 1) % dobs->stringCap;
    }

    dobs->stringTable[hash] = cpy;
    dobs->stringCount++;

    return dbc_strviewFrom(dobs->stringTable[hash]);
}

DBCDOBSKey dbc_dobsKeyGet(DBCDOBS* dobs, strview key) {
    if (dobs->stringCount == 0) { return DBC_DOBS_NULLKEY; }

    uint64_t hash = fnv64(key.data, key.len) % dobs->stringCap;
    while(dobs->stringTable[hash]) {
        if (dbc_strequal(key, dobs->stringTable[hash])) {
            return dbc_strviewFrom(dobs->stringTable[hash]);
        }
        hash = (hash + 1) % dobs->stringCap;
    }

    return DBC_DOBS_NULLKEY;
}

bool dbc_dobsKeyExists(DBCDOBS* dobs, strview key) {
    if (!key.data || dobs->stringCap == 0) { return false; }

    uint64_t hash = fnv64(key.data, key.len) % dobs->stringCap;
    while(dobs->stringTable[hash]) {
        if (dbc_strequal(key, dobs->stringTable[hash])) { return true; }
        hash = (hash + 1) % dobs->stringCap;
    }

    return false;
}

DBCDOBSNode* dbc_dobsNodeGet(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent) {
    if (!key.data) { return NULL; }

    size_t rangeStart = parent ? parent->childrenStart : 0;
    size_t rangeEnd = parent ? parent->childrenEnd : dobs->rootCount;

    for(size_t i = rangeStart; i < rangeEnd; i++) {
        if (dobs->nodes[i].key == key.data) {
            return &dobs->nodes[i];
        }
    }

    return NULL;
}

DBCDOBSNode* dbc_dobsNodeCreate(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent) {
    size_t placement = dobs->rootCount;
    if (parent) {
        if (parent->childrenEnd != 0) {
            placement = ++parent->childrenEnd;
        }
        else {
            placement = dobs->count;
            parent->childrenStart = placement;
            parent->childrenEnd = placement + 1;
        }
    }

    while (placement >= dobs->cap) {
        size_t tgt = dobs->cap == 0 ? INITIAL_NODES : dobs->cap * RESIZE_FACTOR;
        void* newm = dbc_allocOrResize(
            dobs->allocator,
            dobs->nodes,
            dobs->cap * sizeof(*dobs->nodes),
            tgt * sizeof(*dobs->nodes)
        );

        if (!newm) { return NULL; }
        dbc_zeroNewMemory(newm, dobs->cap * sizeof(*dobs->nodes), tgt * sizeof(*dobs->nodes));
        dobs->nodes = newm;
        dobs->cap = tgt;
    }

    size_t follows = placement < dobs->count ? dobs->count - placement : 0;

    memmove(&dobs->nodes[placement + 1], &dobs->nodes[placement], follows * sizeof(*dobs->nodes));
    DBCDOBSNode* node = &dobs->nodes[placement];

    dobs->count++;
    if (!parent) { dobs->rootCount++; }

    memset(node, 0, sizeof(*node));

    // Bit of a naughty const dodge
    const char** indirect = (const char**)&node->key;
    *indirect = key.data;


    // Every node that had children after the placement needs their indices shifted
    for(size_t i = 0; i < placement; i++) {
        if (&dobs->nodes[i] != parent) {
            if (dobs->nodes[i].childrenStart >= placement) { dobs->nodes[i].childrenStart++; }
            if (dobs->nodes[i].childrenEnd >= placement) { dobs->nodes[i].childrenEnd++; }
        }
    }

    for(size_t i = placement + 1; i < dobs->count; i++) {
        if (dobs->nodes[i].childrenStart >= placement) { dobs->nodes[i].childrenStart++; }
        if (dobs->nodes[i].childrenEnd >= placement) { dobs->nodes[i].childrenEnd++; }
    }

    return node;
}

bool dbc_dobsNodeHasChild(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent) {
    if (!key.data) { return false; }

    size_t rangeStart = parent ? parent->childrenStart : 0;
    size_t rangeEnd = parent ? parent->childrenEnd : dobs->rootCount;

    for(size_t i = rangeStart; i < rangeEnd; i++) {
        if (dobs->nodes[i].key == key.data) {
            return true;
        }
    }

    return false;
}

void dbc_dobsNodeDestroy(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent) {
    size_t placement = SIZE_MAX;

    size_t start = parent ? parent->childrenStart : 0;
    size_t end = parent ? parent->childrenEnd : dobs->rootCount;

    for(size_t i = start; i < end; i++) {
        if (dobs->nodes[i].key == key.data) {
            placement = i;
            break;
        }
    }

    if (placement == SIZE_MAX) { return; }

    if (dobs->nodes[placement].type == DBC_DOBS_NODE_TEXT) {
        dbc_free(dobs->nodes[placement].text->allocator, dobs->nodes[placement].text);
    }

    size_t follows = placement < dobs->count ? dobs->count - placement : 0;
    memmove(&dobs->nodes[placement], &dobs->nodes[placement + 1], follows * sizeof(*dobs->nodes));

    dobs->count--;

    for(size_t i = 0; i < dobs->count; i++) {
        if (dobs->nodes[i].childrenStart >= placement) { dobs->nodes[i].childrenStart--; }
        if (dobs->nodes[i].childrenEnd >= placement) { dobs->nodes[i].childrenEnd--; }
    }
}

void dbc_dobsClearNodes(DBCDOBS* dobs) {
    for(size_t i = 0; i < dobs->count; i++) {
        if (dobs->nodes[i].type == DBC_DOBS_NODE_TEXT) {
            dbc_free(dobs->nodes[i].text->allocator, dobs->nodes[i].text);
        }
    }

    dobs->count = 0;
    dobs->rootCount = 0;
}

DBCDOBSNode* dbc_dobsNodePath(DBCDOBS* dobs, DBCDOBSKey* path) {
    DBCDOBSNode* node = NULL;
    size_t rangeStart = 0;
    size_t rangeEnd = dobs->rootCount;

    for(size_t pathid = 0; path[pathid].data; pathid++) {
        for(size_t i = rangeStart; i <= rangeEnd; i++) {
            if (dobs->nodes[i].key == path[pathid].data) {
                node = &dobs->nodes[i];
                rangeStart = node->childrenStart;
                rangeEnd = node->childrenEnd;
                goto found;
            }
        }

        return NULL;

        found: ;
    }

    return node;
}


DBCDOBSNode* dbc_dobsNodePathSlow(DBCDOBS* dobs, const char* path) {
    if (dbc_strprefix(path, "/")) { path++; }
    strtoken tok = dbc_strtok(path, "/");

    DBCDOBSNode* node = NULL;
    DBCDOBSKey key = DBC_DOBS_NULLKEY;

    do {
        key = dbc_dobsKeyGet(dobs, dbc_strtokToView(tok));
        if (!key.data) { return NULL; }
        node = dbc_dobsNodeGet(dobs, key, node);
        if (!node) { return NULL; }

        tok = dbc_strtokNext("/", &tok);
    } while(tok.data);

    return node;
}

ErrorCode dbc_dobsSerialize(DBCDOBS* dobs, DBCOptStream* stream) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();
    str** stringTable = dbc_alloc(dbc_scratchAllocator(), dobs->stringCount * sizeof(str*));
    if (!stringTable) { code = ERR_ALLOC_FAIL; goto fail; }

    size_t windex = 0;
    for(size_t i = 0; i < dobs->stringCap; i++) {
        if (dobs->stringTable[i]) {
            stringTable[windex++] = dobs->stringTable[i];
        }
    }

    uint64_t dobsVersion = 1;
    uint64_t stringCount = dobs->stringCount;
    uint64_t nodeCount = dobs->count;
    uint64_t rootcount = dobs->rootCount;
    dbc_streamWrite(stream, &dobsVersion, sizeof(dobsVersion));
    dbc_streamWrite(stream, &stringCount, sizeof(stringCount));
    dbc_streamWrite(stream, &nodeCount, sizeof(nodeCount));
    dbc_streamWrite(stream, &rootcount, sizeof(rootcount));

    for(size_t i = 0; i < stringCount; i++) {
        uint64_t stringlen = stringTable[i]->len;
        dbc_streamWrite(stream, &stringlen, sizeof(stringlen));
        dbc_streamWrite(stream, stringTable[i]->data, stringlen);
    }

    for(size_t i = 0; i < dobs->count; i++) {
        DBCDOBSNode* node = &dobs->nodes[i];
        uint64_t keyID;

        for(size_t j = 0; j < stringCount; j++) {
            if (stringTable[j]->data == node->key) {
                keyID = j;
                break;
            }
        }

        dbc_streamWrite(stream, &keyID, sizeof(keyID));

        uint8_t* mem = (uint8_t*)node;
        dbc_streamWrite(stream, mem + sizeof(char*), sizeof(*node) - sizeof(char*));
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_dobsDeserialize(DBCDOBS* dobs, DBCOptStream* stream) {
    ErrorCode code = ERR_SUCCESS;
    uint64_t version;
    uint64_t stringCount;
    uint64_t nodeCount;
    uint64_t rootCount;

    dbc_dobsClearNodes(dobs);

    DBC_SCRATCH_PUSH();
    dbc_streamRead(stream, &version, sizeof(version));
    if (version != 1) { code = ERR_PARSE_FAIL; goto fail; }

    dbc_streamRead(stream, &stringCount, sizeof(stringCount));
    dbc_streamRead(stream, &nodeCount, sizeof(nodeCount));
    dbc_streamRead(stream, &rootCount, sizeof(rootCount));

    dobs->rootCount = rootCount;

    DBCDOBSKey* keys = dbc_alloc(dbc_scratchAllocator(), stringCount);

    strbuf stringBuf = dbc_strbufInit(dbc_scratchAllocator());

    size_t windex = 0;
    for(size_t i = 0; i < stringCount; i++) {
        dbc_strbufClear(&stringBuf);
        uint64_t stringlen;
        dbc_streamRead(stream, &stringlen, sizeof(stringlen));
        dbc_strbufReadFromStream(&stringBuf, stream, stringlen);

        keys[windex++] = dbc_dobsKeyCreate(dobs, dbc_strviewFrom(&stringBuf));
    }

    for(size_t i = 0; i < nodeCount; i++) {
        uint64_t keyID;
        dbc_streamRead(stream, &keyID, sizeof(keyID));
        DBCDOBSNode loaded;
        uint8_t* mem = (uint8_t*)&loaded;

        dbc_streamRead(stream, mem + sizeof(char*), sizeof(loaded) - sizeof(char*));

        const char** indirect = (const char**)&loaded.key;
        *indirect = keys[i].data;

        if (dobs->count >= dobs->cap) {
            size_t tgt = dobs->cap == 0 ? INITIAL_NODES : dobs->cap * RESIZE_FACTOR;
            void* newm = dbc_allocOrResize(
                dobs->allocator,
                dobs->nodes,
                dobs->cap * sizeof(*dobs->nodes),
                tgt * sizeof(*dobs->nodes)
            );

            if (!newm) { code = ERR_ALLOC_FAIL; goto fail; }
            dbc_zeroNewMemory(newm, dobs->cap * sizeof(*dobs->nodes), tgt * sizeof(*dobs->nodes));

            dobs->nodes = newm;
            dobs->cap = tgt;
        }

        memcpy(&dobs->nodes[dobs->count++], &loaded, sizeof(loaded));
    }

fail:
    DBC_SCRATCH_POP();
    return code;
}

/*
void dbc_dobsRlock(DBCDOBS* dobs) {
    uint32_t writers;

    do {
        writers = atomic_load_explicit(&dobs->writers, memory_order_acquire);
    } while(writers);

    uint32_t readers = atomic_load_explicit(&dobs->readers, memory_order_acquire);
    while (!atomic_compare_exchange_weak_explicit(
        &dobs->readers,
        &readers,
        readers + 1,
        memory_order_acquire,
        memory_order_relaxed)) {
    }
}

void dbc_dobsRunlock(DBCDOBS* dobs) {
    uint32_t readers;
    do {
        readers = atomic_load_explicit(&dobs->readers, memory_order_acquire);
    } while (!atomic_compare_exchange_weak_explicit(
        &dobs->readers,
        &readers,
        readers - 1,
        memory_order_release,
        memory_order_relaxed));
}

void dbc_dobsWlock(DBCDOBS* dobs) {
    uint32_t writers = atomic_load_explicit(&dobs->writers, memory_order_acquire);
    while (!atomic_compare_exchange_weak_explicit(
        &dobs->writers,
        &writers,
        writers + 1,
        memory_order_acquire,
        memory_order_relaxed)) {
    }

    // Then wait for all readers to finish
    uint32_t readers;
    do {
        readers = atomic_load_explicit(&dobs->readers, memory_order_acquire);
    } while(readers);
}

void dbc_dobsWunlock(DBCDOBS* dobs) {
    uint32_t writers;
    do {
        writers = atomic_load_explicit(&dobs->writers, memory_order_acquire);
    } while (!atomic_compare_exchange_weak_explicit(
        &dobs->writers,
        &writers,
        writers - 1,
        memory_order_release,
        memory_order_relaxed));
}
*/
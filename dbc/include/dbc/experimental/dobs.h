#ifndef DBC_DOBS_H
#define DBC_DOBS_H

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/math/linalg.h"

// Dense Object Blob Storage

#define DBC_DOBS_NULLKEY (DBCDOBSKey){0}

typedef enum {
    DBC_DOBS_NODE_NONE = 0,
    DBC_DOBS_NODE_U64,
    DBC_DOBS_NODE_I64,
    DBC_DOBS_NODE_F32,
    DBC_DOBS_NODE_F64,
    DBC_DOBS_NODE_PTR,
    DBC_DOBS_NODE_TEXT,
    DBC_DOBS_NODE_BOOL,
    DBC_DOBS_NODE_CONTAINER,
    DBC_DOBS_NODE_VEC2,
    DBC_DOBS_NODE_VEC3,
    DBC_DOBS_NODE_VEC4,
} DBCDOBSNodeType;

typedef struct {
    const char* const key;
    DBCDOBSNodeType type;
    size_t childrenStart;
    size_t childrenEnd;
    union {
        bool boolean;
        uint64_t u64;
        int64_t i64;
        float f32;
        double f64;
        void* ptr;
        str* text;
        vec2 v2;
        vec3 v3;
        vec4 v4;
    };
} DBCDOBSNode;

typedef struct {
    DBCAllocator* allocator;

    str** stringTable;
    size_t stringCount;
    size_t stringCap;

    size_t count;
    size_t cap;
    size_t rootCount;
    DBCDOBSNode* nodes;

} DBCDOBS;

typedef strview DBCDOBSKey;

ErrorCode dbc_dobsInit(DBCDOBS* dobs, DBCAllocator* nullable allocator);
void dbc_dobsDeinit(DBCDOBS* dobs);

/** Create a key, used to access the objects in the DOBS
* @returns The key if successful, or DBC_DOBS_NULLKEY if not
*/
DBCDOBSKey dbc_dobsKeyCreate(DBCDOBS* dobs, strview key);

/** Retrieve an existing key
* @returns The key if found, or DBC_DOBS_NULLKEY if not
*/
DBCDOBSKey dbc_dobsKeyGet(DBCDOBS* dobs, strview key);

/** Check if a particular key exists
* @returns True if the key exists, false otherwise
*/
bool dbc_dobsKeyExists(DBCDOBS* dobs, strview key);

/** Retrieve a node based on its key
* @param dobs The DOBS
* @param key The key
* @param parent The parent to find the child in, or NULL for a root object
* @returns The node, or NULL if not found
*/
DBCDOBSNode* dbc_dobsNodeGet(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent);

/** Retrieve a node based on its key in text. Much slower than using a key object.
* @param dobs The DOBS
* @param key The key
* @param parent The parent to find the child in, or NULL for a root object
* @returns The node, or NULL if not found
*/
DBCDOBSNode* dbc_dobsNodeGetSlow(DBCDOBS* dobs, strview key, DBCDOBSNode* nullable parent);

/** Create a new node.
* @param dobs The DOBS
* @param key The key to create it under, or DBC_DOBS_NULLKEY if an array item
* @param parent The parent to create it under, or NULL for a root object
* @returns The created node, or NULL on failure
*/
DBCDOBSNode* dbc_dobsNodeCreate(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent);

bool dbc_dobsNodeHasChild(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent);
void dbc_dobsNodeDestroy(DBCDOBS* dobs, DBCDOBSKey key, DBCDOBSNode* nullable parent);
DBCDOBSNode* dbc_dobsNodeAt(DBCDOBSNode* dobs, uint32_t index, DBCDOBSNode* nullable parent);
ErrorCode dbc_dobsUpdateFromJSON(DBCDOBS* dobs, const char* json);
ErrorCode dbc_dobsSetFromJSON(DBCDOBS* dobs);
void dbc_dobsClearNodes(DBCDOBS*);

/** Retrieve a node from its absolute path.
* @param dobs The DOBS
* @param path An array of DOBS keys terminated with a null key
* @return The node, or NULL if not present
*/
DBCDOBSNode* dbc_dobsNodePath(DBCDOBS* dobs, DBCDOBSKey* path);

/** Retrieve a node from its absolute path. Comparatively, an
* extremely slow operation, but simple.
*
* @param dobs The DOBS
* @param path A '/' delimited path
* @return The node, or NULL if not present
*/
DBCDOBSNode* dbc_dobsNodePathSlow(DBCDOBS* dobs, const char* path);

ErrorCode dbc_dobsSerialize(DBCDOBS* dobs, DBCOptStream* stream);
ErrorCode dbc_dobsDeserialize(DBCDOBS* dobs, DBCOptStream* stream);

#endif //DBC_DOBS_H

#if 0
#ifndef DBC_RENDER_CACHE_H
#define DBC_RENDER_CACHE_H

#include "dbc/render/render.h"
#include "dbc/system/audio.h"
#include "dbc/format/json.h"

#include "dbc/container/uintmap.h"
#include "dbc/container/strmap.h"
#include "dbc/container/stablesparsearray.h"

/** The runtime data for a resource */
struct DBCResourceInfo;
typedef struct DBCResourceInfo DBCResourceInfo;

/** The raw data of the resource, for upload */
struct DBCResourceContainer;
typedef struct DBCResourceContainer DBCResourceContainer;

/** A pool that can contain resources, which can be destroyed to free all at once */
struct DBCResourcePool;
typedef struct DBCResourcePool DBCResourcePool;

/** The cache that manages resource lifetimes */
struct DBCResourceCache;
typedef struct DBCResourceCache DBCResourceCache;

typedef struct DBCTextData { str* text; } DBCTextData;
typedef struct DBCJsonData { DBCJsonValue* root; } DBCJsonData;
typedef struct DBCBinaryData { void* data; size_t len; } DBCBinaryData;
typedef struct DBCAudioData {
    float* data;
    size_t frameCount, frameSize;
    DBCAudioLayout layout;
} DBCAudioData;

typedef union DBCResourceData {
    DBCTextData text;
    DBCJsonData json;
    DBCBinaryData binary;
    DBCAudioData audio;
    DBCImageData image;
    DBCMeshData mesh;
    DBCShaderData shader;
} DBCResourceData;

typedef struct DBCResourcePath {
    str* identifier;
    str* mapped;
} DBCResourcePath;

struct DBCResourceInfo {
    DBCResourcePath path;

    DBCResourceHandle resourceHandle; // Also acts as the discriminator of the resource type
    DBCResourceData data;

    uint32_t flags;
    DBCResourceHandle poolid;
    size_t refct;

    mat4 parentTransform;
    DBCResourceHandle parent;
    DBCResourceHandle* dependents;
    size_t dependentCount, dependentCap;
};

typedef struct DBCResourcePool {
    uint64_t* handleList;
    size_t handleCount;
} DBCResourcePool;

typedef struct DBCResourceContainer {
    DBCOptStream stream;
    char format[32];
    DBCResourceType type;
    DBCResourceData data;
} DBCResourceContainer;

typedef struct DBCLocationRequest {
    strview requested;
    strview relativeTo;
} DBCLocationRequest;

typedef struct DBCResourceLocator {
    ErrorCode (*locate)(void* self, DBCResourceCache* cache, const DBCLocationRequest*, DBCResourceContainer* containerOut);
    void (*opt_deinit)(void* self);
} DBCResourceLocator;

typedef struct DBCResourceLoader {
    char format[32];
    ErrorCode (*parse)(void* self, DBCResourceCache* cache, DBCResourceContainer* containerInOut);
    void (*opt_deinit)(void* self);
} DBCResourceLoader;

struct DBCResourceCache {
    DBCRenderSystem* system;
    DBCAllocator* allocator;

    DBCResourcePath* paths;
    size_t pathCount, pathCap;

    ErrorCode code;
    DBCResourceHandle nextHandle;

    DBCStableSparseArray pools;
    DBCUintMap resources;

    DBCResourceLocator* locator;
    DBCStrMap loaders;
};

typedef struct DBCResourceContext {
    DBCAllocator* allocator;
} DBCResourceContext;

typedef struct DBCResourceCreateContext {
    DBCRenderCommand* command;
    DBCResourceHandle pool;
} DBCResourceCreateContext;

ErrorCode dbc_resourceCacheInit(DBCRenderSystem* system, DBCResourceCache* cache, DBCResourceContext* nullable context);
void dbc_resourceCacheDeinit(DBCResourceCache* cache);

DBCResourceHandle dbc_resourceCachePoolCreate(DBCResourceCache* cache);
void dbc_resourceCachePoolDestroy(DBCResourceCache* cache, DBCResourceHandle pool);

DBCResourceHandle dbc_resourceCacheCreate(DBCResourceCache* cache, strview path, const DBCResourceCreateContext* nullable context);

const DBCResourceInfo* dbc_resourceCacheFetchByHandle(DBCResourceCache* cache, DBCResourceHandle handle);
const DBCResourceInfo* dbc_resourceCacheFetchByID(DBCResourceCache* cache, strview id);
const DBCResourceInfo* dbc_resourceCacheFetchByNativeID(DBCResourceCache* cache, strview id);

#endif //DBC_RENDER_CACHE_H
#endif
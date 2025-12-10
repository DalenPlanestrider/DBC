#ifndef DBC_VKRESOURCEMAN_H
#define DBC_VKRESOURCEMAN_H

#include "dbc/container/uintmap.h"
#include "dbc/render/vulkan/vkresource.h"

struct DBCVkQueuedDeletion {
    DBCResource handle;
    uint64_t targetFrame;
};

#define DBCVK_RESOURCE_TYPE_COUNT 3

struct DBCVkDependency;
typedef struct DBCVkDependency DBCVkDependency;

struct DBCVkDependency {
    DBCResource child;
    DBCVkDependency* next;
};

typedef struct DBCVkDependencyNode {
    DBCResource parent;
    uint32_t state;
    DBCVkDependency* dependencies;
} DBCVkDependencyNode;

typedef struct DBCVkDependencyTable {
    DBCAllocator* allocator;
    DBCPoolAllocator depAllocator;
    DBCVkDependencyNode* nodes;
    size_t nodeCount;
    size_t nodeCapacity;
} DBCVkDependencyTable;

struct DBCVkResourceManager {
    DBCVkSystem* system;

    DBCUintMap maps[DBCVK_RESOURCE_TYPE_COUNT];
    DBCPoolAllocator pools[DBCVK_RESOURCE_TYPE_COUNT];

    uint32_t nextID;
    DBCResource* handleStack;
    size_t handleStackSize;

    DBCVkDependencyTable depTable;
};

ErrorCode dbc_vkResourceManagerCreate(DBCVkSystem* system, DBCVkResourceManager** managerOut);
void dbc_vkResourceManagerDestroy(DBCVkResourceManager* manager);
ErrorCode dbc_vkResourceLoadDefaults(DBCVkResourceManager* manager);

DBCVkResource* dbc_vkResourceCreate(DBCVkResourceManager* manager, const DBCVkResourceCreateInfo* info);
DBCVkResource* dbc_vkResourceGet(DBCVkResourceManager* manager, DBCResource handle);
ErrorCode dbc_vkResourceMarkDependent(DBCVkResourceManager* manager, DBCResource parent, DBCResource child);
void dbc_vkResourceDestroy(DBCVkResourceManager* manager, DBCVkResource* resource);
void dbc_vkResourceQueueDeletion(DBCVkResourceManager* manager, DBCVkResource* resource, uint64_t targetFrame);

#endif //DBC_VKRESOURCEMAN_H

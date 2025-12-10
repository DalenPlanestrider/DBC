#include "dbc/render/vulkan/vkresourceman.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkshader.h"
#include "dbc/math/hash.h"

#define NODE_STATE_FREE 0
#define NODE_STATE_USED 1
#define NODE_STATE_DELETED 2


static DBCVkDependencyNode* dbc_vkDepQueryFree(DBCVkDependencyTable* table, DBCResource handle) {
    uint64_t hash = xx64(&handle, sizeof(handle));
    uint64_t slot = hash % table->nodeCapacity;

    uint64_t terminus = slot;

    do {
        DBCVkDependencyNode* node = &table->nodes[slot];

        if (node->parent.id == handle.id) {
            if (node->parent.type == handle.type) {
                if (node->parent.generation == handle.generation) {
                    node->state = NODE_STATE_USED;
                    return node;
                }
                else {
                    return NULL;
                }
            }
        }

        if (node->state != NODE_STATE_USED) {
            node->state = NODE_STATE_USED;
            return node;
        }

        slot = (slot + 1) % table->nodeCapacity;
    } while (slot != terminus);

    return NULL;
}

static DBCVkDependencyNode* dbc_vkDepQueryFor(DBCVkDependencyTable* table, DBCResource handle) {
    uint64_t hash = xx64(&handle, sizeof(handle));
    uint64_t slot = hash % table->nodeCapacity;

    uint64_t terminus = slot;

    do {
        DBCVkDependencyNode* node = &table->nodes[slot];

        if (node->state == NODE_STATE_USED) {
            if (node->parent.id == handle.id) {
                if (node->parent.type == handle.type) {
                    if (node->parent.generation == handle.generation) {
                        return node;
                    }
                    else {
                        return NULL;
                    }
                }
            }
        }
        else if (node->state == NODE_STATE_FREE) {
            return NULL;
        }

        slot = (slot + 1) % table->nodeCapacity;
    } while (slot != terminus);

    return NULL;
}

static void dbc_vkDepErase(DBCVkDependencyTable* table, DBCResource handle) {
    uint64_t hash = xx64(&handle, sizeof(handle));
    uint64_t slot = hash % table->nodeCapacity;

    uint64_t terminus = slot;

    do {
        DBCVkDependencyNode* node = &table->nodes[slot];

        if (node->state == NODE_STATE_USED) {
            if (node->parent.id == handle.id) {
                if (node->parent.type == handle.type) {
                    if (node->parent.generation == handle.generation) {
                        node->state = NODE_STATE_DELETED;
                        return;
                    }
                    else {
                        return;
                    }
                }
            }
        }
        else if (node->state == NODE_STATE_FREE) {
            return;
        }

        slot = (slot + 1) % table->nodeCapacity;
    } while (slot != terminus);
}



static size_t typeSizes[DBCVK_RESOURCE_TYPE_COUNT] = {
    sizeof(DBCVkBuffer),
    sizeof(DBCVkImage),
    sizeof(DBCVkShader),
};

static ssize_t mapInternalType(uint8_t type) {
    switch (type) {
        case DBC_RESOURCE_TYPE_GPU_BUFFER: return 0;
        case DBC_RESOURCE_TYPE_GPU_IMAGE: return 1;
        case DBC_RESOURCE_TYPE_SHADER: return 2;
        default: return -1;
    }
}

static DBCResource dbc_vkResourceGetHandle(DBCVkResourceManager* man, uint8_t type) {
    if (man->handleStackSize) {
        DBCResource handle = man->handleStack[man->handleStackSize - 1];
        man->handleStackSize--;

        handle.generation++;
        handle.type = type;

        return handle;
    }
    else {
        return (DBCResource){
            .generation = 0,
            .id = man->nextID++,
            .type = type
        };
    }
}


ErrorCode dbc_vkResourceManagerCreate(DBCVkSystem* system, DBCVkResourceManager** managerOut) {
    ErrorCode code = ERR_SUCCESS;

    DBCVkResourceManager* man = dbc_alloc(system->base.allocator, sizeof(DBCVkResourceManager));
    if (!man) {
        return ERR_ALLOC_FAIL;
    }

    memset(man, 0, sizeof(*man));

    man->system = system;

    size_t i = 0;
    for (; i < DBCVK_RESOURCE_TYPE_COUNT; i++) {
        man->maps[i] = dbc_uintMapInit(system->base.allocator, void*);

        try(dbc_poolAllocator(&man->pools[i], typeSizes[i])) {
            goto end;
        }
    }

    *managerOut = man;
end:
    if (code) {
       for (size_t j = 0; j < i; j++) {
           dbc_allocatorDeinit(&man->pools[j]);
       }

        dbc_free(system->base.allocator, man);
    }

    return code;
}

void dbc_vkResourceManagerDestroy(DBCVkResourceManager* manager) {
    if (!manager) { return; }

    dbc_free(manager->system->base.allocator, manager);
}

ErrorCode dbc_vkResourceLoadDefaults(DBCVkResourceManager* manager) {
    return ERR_SUCCESS;
}

DBCVkResource* dbc_vkResourceCreate(DBCVkResourceManager* manager, const DBCVkResourceCreateInfo* info) {
    DBCVkSystem* system = manager->system;
    DBCVkAllocator* gpualloc = system->gpuAllocator;

    ErrorCode code = ERR_SUCCESS;
    DBCResource handle = DBC_INVALID_RESOURCE;

    ssize_t internalType = mapInternalType(info->type);

    #if DBC_DEBUG
    DBC_ASSERT(INRANGE(internalType, 0, arraylen(manager->pools)), "Invalid resource type");
    #endif


    DBCUintMap* map = &manager->maps[internalType];
    DBCPoolAllocator* pool = &manager->pools[internalType];

    DBCVkResource* rsrc = dbc_alloc(pool, typeSizes[info->type]);
    if (!rsrc) {
        VK_ERROR(system, "Failed to allocate resource from pool {uint8_t}", info->type);
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    handle = dbc_vkResourceGetHandle(manager, info->type);

    try(dbc_uintMapInsert(map, handle.id, &rsrc)) {
        goto end;
    }

    switch (info->type) {
        case DBC_RESOURCE_TYPE_GPU_BUFFER: {
            DBCVkBuffer* buffer = (DBCVkBuffer*)rsrc;
            buffer->handle = handle;

            try(dbc_uintMapInsert(map, handle.id, &buffer)) {
                goto end;
            }

            try(gpualloc->vtable.allocateBuffer(gpualloc, &info->data.buffer, buffer)) {
                goto end;
            }
        } break;
        case DBC_RESOURCE_TYPE_GPU_IMAGE: {
            DBCVkImage* image = (DBCVkImage*)rsrc;
            image->handle = handle;

            try(dbc_uintMapInsert(map, handle.id, &image)) {
                goto end;
            }

            try(gpualloc->vtable.allocateImage(gpualloc, &info->data.image, image)) {
                goto end;
            }
        } break;
        case DBC_RESOURCE_TYPE_SHADER: {
            DBCVkShader* shader = (DBCVkShader*)rsrc;

            try(dbc_vkShaderInit(manager->system, info->data.shader, shader)) {
                goto end;
            }

            shader->handle = handle;
        } break;
        default:
            VK_ERROR(system, "Unhandled resource type: {uint8_t}", info->type);
            code = ERR_UNHANDLED_CASE;
            goto end;
    }

end:
    if (code) {
        if (dbc_resourceIsValid(handle)) {
            dbc_uintMapErase(map, handle.id);
        }

        dbc_free(pool, rsrc);
    }

    return rsrc;
}

DBCVkResource* dbc_vkResourceGet(DBCVkResourceManager* manager, DBCResource handle) {
    DBCUintMap* map = &manager->maps[handle.type];

    DBCVkResource* rsrc = dbc_uintMapAt(map, handle.id);
    if (!rsrc) {
        return NULL;
    }

    if (rsrc->handle.generation != handle.generation) {
        return NULL;
    }

    return rsrc;
}

ErrorCode dbc_vkResourceMarkDependent(DBCVkResourceManager* manager, DBCResource parent, DBCResource child) {
    return ERR_NOT_IMPLEMENTED;
}

void dbc_vkResourceDestroy(DBCVkResourceManager* manager, DBCVkResource* resource) {
    if (!dbc_resourceIsValid(resource->handle)) {
        return;
    }

    ssize_t internalType = mapInternalType(resource->handle.type);

    #if DBC_DEBUG
    DBC_ASSERT(INRANGE(internalType, 0, arraylen(manager->pools)), "Invalid resource type");
    #endif

    DBCUintMap* map = &manager->maps[internalType];
    DBCPoolAllocator* pool = &manager->pools[internalType];

    dbc_uintMapErase(map, resource->handle.id);

    switch (resource->handle.type) {
        // TODO: cleanup resources
        default: break;
    }

    dbc_free(pool, resource);
}

void dbc_vkResourceQueueDeletion(DBCVkResourceManager* manager, DBCVkResource* resource, uint64_t targetFrame) {

}

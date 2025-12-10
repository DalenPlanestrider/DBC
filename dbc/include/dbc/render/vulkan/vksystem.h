#ifndef DBC_VKSYSTEM_H
#define DBC_VKSYSTEM_H

#include "dbc/core/log.h"
#include "dbc/render/render.h"
#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/vulkan/vkphysdevinfo.h"

typedef enum DBCVkSystemInitState {
    DBCVK_INIT_UNINIT,
    DBCVK_INIT_EXTENSIONS,
    DBCVK_INIT_INSTANCE,
    DBCVK_INIT_SURFACES,
    DBCVK_INIT_PHYSDEV,
    DBCVK_INIT_DEVICE,
    DBCVK_INIT_ALLOCATOR,
    DBCVK_INIT_RENDERSOURCES,
    DBCVK_INIT_RENDERTARGETS,
    DBCVK_INIT_FINALIZE,
    DBCVK_INIT_DONE
} DBCVkSystemInitState;

#define VK_VERBOSE(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__ )
#define VK_TRACE(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__ )
#define VK_INFO(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__ )
#define VK_WARN(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__ )
#define VK_ERROR(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__ )
#define VK_FATAL(sys, ...) dbc_logWrite((sys)->vklog, DBC_LOGLEVEL_FATAL, __VA_ARGS__ )

struct DBCVkSystem {
    DBCRenderSystem base;
    DBCLog vklog;
    DBCVkSystemInitState initState;


    VkInstance instance;
    DBCVkExtensionManager* extensions;
    VkDebugUtilsMessengerEXT debugMessenger;
    DBCVkAllocator* gpuAllocator;
    VkAllocationCallbacks* cpuAllocator;
    DBCVkResourceManager* resources;
    DBCVkPhysicalDeviceInfo physicalDeviceInfo;
    VkDevice device;
    VkQueue graphicsQueue;
    VkQueue presentQueue;
    DBCVkState* state;

    DBCVkRenderTarget* renderTargets;
    size_t renderTargetCount;

    DBCVkRenderSource* renderSources;
    size_t renderSourceCount;
};

ErrorCode dbc_vkSystemSupported();
DBCOptPointer dbc_vkSystemAllocate(DBCAllocator* alloc);

#endif //DBC_VKSYSTEM_H

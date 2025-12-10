#ifndef DBC_VKSYSTEM_H
#define DBC_VKSYSTEM_H

#include "dbc/core/log.h"
#include "dbc/render/vulkan/vkallocator.h"
#include "dbc/container/stablearray.h"
#include "dbc/container/array.h"
#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/vulkan/vkstate.h"

ErrorCode dbc_vkSystemSupported();
DBCOptPointer dbc_vkSystemAllocate(DBCAllocator* alloc);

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

struct DBCVkRenderTarget {
    uint32_t sourceID, frame, generation;
    uint32_t type;

    union {
        DBCWindow* window;
        DBCMemFramebuffer membuf;
    } as;
};

typedef struct {
    uint32_t targetID;
    DBCWindow* window;
    VkSurfaceKHR surface;

    VkSurfaceFormatKHR surfaceFormat;
    VkPresentModeKHR presentMode;
    VkExtent2D swapExtent;

    float clearColor[4];
} DBCVkWindowState;

struct DBCVkPhysicalDeviceInfo {
    DBCAllocator* allocator;
    void (*deinit)(DBCVkPhysicalDeviceInfo* self);

    VkPhysicalDevice device;
    uint32_t graphicsFamily, presentFamily;

    VkPhysicalDeviceProperties properties;
    VkPhysicalDeviceMemoryProperties memoryProperties;
    uint32_t localHeapIndex;

    VkPhysicalDeviceFeatures features;
    VkSurfaceCapabilitiesKHR surfaceCapabilities;

    VkSurfaceFormatKHR* surfaceFormats;
    VkPresentModeKHR* presentModes;
    uint32_t surfaceFormatCount, presentModeCount;

    int32_t score;
    size_t deviceID;
};

struct DBCVkDescriptorPool{
    VkDescriptorPool pool;
    uint32_t used, available, totalAvailable;
};

#define DBC_VK_OPTEXT_DYNAMIC_RENDERING(system) ((system)->extensions.optionalDeviceFlags[0])

struct DBCVkSystem {
    DBCRenderSystem base;
    DBCLog vklog;
    DBCVkSystemInitState initState;

    struct {
         strview* layers;
         size_t layerCount;

         strview* requiredInstance;
         size_t requiredInstanceCount;

         strview* optionalInstance;
         size_t optionalInstanceCount;

         strview* requiredDevice;
         size_t requiredDeviceCount;

         strview* optionalDevice;
         size_t optionalDeviceCount;
         bool* optionalDeviceFlags;
    } extensions;

    VkInstance instance;
    VkAllocationCallbacks* cpuAllocator;
    VkDebugUtilsMessengerEXT debugMessenger;
    DBCVkAllocator* gpuAllocator;

    DBCVkPhysicalDeviceInfo physicalDeviceInfo;

    VkDevice device;
    VkQueue graphicsQueue, presentQueue;

    DBCVkWindowState* windowStates;
    size_t windowStateCount;

    DBCVkRenderSource* renderSources;
    size_t renderSourceCount;

    DBCVkRenderTarget* renderTargets;
    size_t renderTargetCount;

    VkCommandPool commandPool;
    VkCommandBuffer transferCommandBuffer;
    DBCVkBuffer transferBuffer;

    DBCArray descriptorPools;

    VkDescriptorSetLayout fontTextureDescriptorLayout;

    DBCResourceHandle nextHandle;
    struct {
        DBCStableArray shaders;
        DBCStableArray textures;
        DBCStableArray meshes;
        DBCStableArray materials;
        DBCStableArray fonts;
        DBCStableArray textBuffers;

        DBCResourceHandle internalMaterials[5];
    } assets;

    DBCVkState state;
};

#define DBCVK_INTERNALMAT_SQUARE 0
#define DBCVK_INTERNALMAT_CUBE 1
#define DBCVK_INTERNALMAT_TEXT_PUSH 2
#define DBCVK_INTERNALMAT_TEXT_MESH 3
#define DBCVK_INTERNALMAT_NINESLICE 4


void* dbc_vkResourceGet(DBCVkSystem* system, DBCResourceHandle compositeHandle);
ErrorCode dbc_vkResourceCreate(DBCVkSystem* system, DBCResourceHandle compositeHandle, void* object);
ErrorCode dbc_vkResourceDestroy(DBCVkSystem* system, DBCResourceHandle compositeHandle);

DBCVkDescriptorSetArray* dbc_vkAllocateDescriptors(DBCVkSystem* system, const VkDescriptorSetAllocateInfo* info);
void dbc_vkFreeDescriptors(DBCVkSystem* system, DBCVkDescriptorSetArray* descriptor);

//ErrorCode dbc_vkQueueDeletion(DBCVkSystem* system, DBCResourceHandle handle, uint64_t frame);
//ErrorCode dbc_vkQueueProcess(DBCVkSystem* system);



#endif //DBC_VKSYSTEM_H
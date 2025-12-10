#include "dbc/core/core.h"

#if DBC_LIBRARY_VULKAN_PRESENT

#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#include <vk_mem_alloc.h>

#endif
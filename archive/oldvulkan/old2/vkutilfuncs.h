#ifndef DBC_VKUTILFUNCS_H
#define DBC_VKUTILFUNCS_H

#include "dbc/render/vulkan/volk.h"
#include "dbc/render/vulkan/spirv_reflect.h"

struct DBCOptWindow;
typedef struct DBCOptWindow DBCOptWindow;

struct VkRenderer;
typedef struct VkRenderer VkRenderer;

typedef struct {
    VkBuffer src;
    VkBuffer dest;
    size_t size;
    size_t srcOffset;
    size_t destOffset;
} VkBufferTransfer;

ErrorCode dbc_vkBufferTransfer(VkRenderer* renderer, DBCOptWindow* window, const VkBufferTransfer* transfer);

inline static ErrorCode dbc_vkErrToDBCErr(VkResult result) {
    switch(result) {
        case VK_EVENT_SET:
        case VK_EVENT_RESET:
        case VK_THREAD_IDLE_KHR:
        case VK_THREAD_DONE_KHR:
        case VK_OPERATION_DEFERRED_KHR:
        case VK_OPERATION_NOT_DEFERRED_KHR:
        case VK_SUCCESS:
            return ERR_SUCCESS;

        case VK_INCOMPLETE: return ERR_INSUFFICIENT_SPACE;
        case VK_ERROR_INITIALIZATION_FAILED: return ERR_NOT_INITIALIZED;
        case VK_ERROR_INVALID_EXTERNAL_HANDLE: return ERR_ILLEGAL_PARAMS;
        case VK_ERROR_FORMAT_NOT_SUPPORTED: return ERR_ILLEGAL_PARAMS;
        case VK_PIPELINE_COMPILE_REQUIRED: return ERR_LOGIC_TRAP; // Only happens if the app requests no compilation
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return ERR_ALREADY_INIT;
        case VK_SUBOPTIMAL_KHR: return ERR_SOFT_FAIL;
        case VK_ERROR_INCOMPATIBLE_DISPLAY_KHR: return ERR_BAD_ENVIRON;
        case VK_ERROR_INCOMPATIBLE_DRIVER: return ERR_BAD_ENVIRON;
        case VK_ERROR_VALIDATION_FAILED_EXT: return ERR_LOGIC_TRAP;

        case VK_INCOMPATIBLE_SHADER_BINARY_EXT:
        case VK_ERROR_INVALID_SHADER_NV:
            return ERR_NO_SHADER;

        case VK_TIMEOUT:
            return ERR_TIMEOUT;

        case VK_ERROR_DEVICE_LOST:
        case VK_ERROR_SURFACE_LOST_KHR:
        case VK_ERROR_OUT_OF_DATE_KHR:
        case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT:
        case VK_NOT_READY:
        case VK_ERROR_COMPRESSION_EXHAUSTED_EXT:
            return ERR_INVALID_STATE;
        case VK_ERROR_LAYER_NOT_PRESENT:
        case VK_ERROR_EXTENSION_NOT_PRESENT:
        case VK_ERROR_FEATURE_NOT_PRESENT:
            return ERR_NO_MATCH;
        case VK_ERROR_TOO_MANY_OBJECTS:
        case VK_ERROR_FRAGMENTED_POOL:
        case VK_ERROR_OUT_OF_POOL_MEMORY:
        case VK_ERROR_MEMORY_MAP_FAILED:
        case VK_ERROR_OUT_OF_HOST_MEMORY:
        case VK_ERROR_OUT_OF_DEVICE_MEMORY:
        case VK_ERROR_FRAGMENTATION:
        case VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS:
            return ERR_ALLOC_FAIL;
        case VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR:
        case VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR:
        case VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR:
        case VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR:
        case VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR:
        case VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR:
        case VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR:
            return ERR_ILLEGAL_PARAMS;

        case VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT:
        case VK_ERROR_NOT_PERMITTED_KHR:
            return ERR_NOT_ALLOWED;


        case VK_ERROR_UNKNOWN:
        default:
            return ERR_CASCADING;
    }

    return ERR_UNREACHABLE;
}

inline static ErrorCode dbc_spvErrToDBCErr(SpvReflectResult result) {
    switch(result) {
        case SPV_REFLECT_RESULT_SUCCESS:
            return ERR_SUCCESS;

        case SPV_REFLECT_RESULT_NOT_READY:
        case SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED:
        case SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE:
            return ERR_INVALID_STATE;

        case SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED:
            return ERR_ALLOC_FAIL;

        case SPV_REFLECT_RESULT_ERROR_NULL_POINTER:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE:
            return ERR_ILLEGAL_PARAMS;

        case SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH:

        case SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND:
            return ERR_NO_MATCH;

        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION:
        case SPV_REFLECT_RESULT_ERROR_PARSE_FAILED:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA:
            return ERR_PARSE_FAIL;

        case SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW:
            return ERR_NUMERIC_OVERFLOW;

        case SPV_REFLECT_RESULT_ERROR_SPIRV_MAX_RECURSIVE_EXCEEDED:
        case SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION:
            return ERR_STACK_OVERFLOW;
        default:
            return ERR_CASCADING;
    }

    return ERR_SUCCESS;
}

        #endif //DBC_VKUTILFUNCS_H

#include "dbc/render/vulkan/vklog.h"

ErrorCode dbc_vkErrToDBCErr(VkResult result) {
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


void dbc_vkErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod) {

    VkResult result = va_arg(*args, VkResult);

    switch(result) {
        case VK_EVENT_SET: buffer->pushCstr(buffer, "VK_EVENT_SET", 12); break;
        case VK_EVENT_RESET: buffer->pushCstr(buffer, "VK_EVENT_RESET", 14); break;
        case VK_THREAD_IDLE_KHR: buffer->pushCstr(buffer, "VK_THREAD_IDLE_KHR", 18); break;
        case VK_THREAD_DONE_KHR: buffer->pushCstr(buffer, "VK_THREAD_DONE_KHR", 18); break;
        case VK_OPERATION_DEFERRED_KHR: buffer->pushCstr(buffer, "VK_OPERATION_DEFERRED_KHR", 25); break;
        case VK_OPERATION_NOT_DEFERRED_KHR: buffer->pushCstr(buffer, "VK_OPERATION_NOT_DEFERRED_KHR", 29); break;
        case VK_SUCCESS: buffer->pushCstr(buffer, "VK_SUCCESS", 10); break;
        case VK_INCOMPLETE: buffer->pushCstr(buffer, "VK_INCOMPLETE", 13); break;
        case VK_ERROR_INITIALIZATION_FAILED: buffer->pushCstr(buffer, "VK_ERROR_INITIALIZATION_FAILED", 30); break;
        case VK_ERROR_INVALID_EXTERNAL_HANDLE: buffer->pushCstr(buffer, "VK_ERROR_INVALID_EXTERNAL_HANDLE", 32); break;
        case VK_ERROR_FORMAT_NOT_SUPPORTED: buffer->pushCstr(buffer, "VK_ERROR_FORMAT_NOT_SUPPORTED", 29); break;
        case VK_PIPELINE_COMPILE_REQUIRED: buffer->pushCstr(buffer, "VK_PIPELINE_COMPILE_REQUIRED", 28); break;
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: buffer->pushCstr(buffer, "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR", 33); break;
        case VK_SUBOPTIMAL_KHR: buffer->pushCstr(buffer, "VK_SUBOPTIMAL_KHR", 17); break;
        case VK_ERROR_INCOMPATIBLE_DISPLAY_KHR: buffer->pushCstr(buffer, "VK_ERROR_INCOMPATIBLE_DISPLAY_KHR", 33); break;
        case VK_ERROR_INCOMPATIBLE_DRIVER: buffer->pushCstr(buffer, "VK_ERROR_INCOMPATIBLE_DRIVER", 28); break;
        case VK_ERROR_VALIDATION_FAILED_EXT: buffer->pushCstr(buffer, "VK_ERROR_VALIDATION_FAILED_EXT", 30); break;
        case VK_INCOMPATIBLE_SHADER_BINARY_EXT: buffer->pushCstr(buffer, "VK_INCOMPATIBLE_SHADER_BINARY_EXT", 33); break;
        case VK_ERROR_INVALID_SHADER_NV: buffer->pushCstr(buffer, "VK_ERROR_INVALID_SHADER_NV", 26); break;
        case VK_TIMEOUT: buffer->pushCstr(buffer, "VK_TIMEOUT", 10); break;
        case VK_ERROR_DEVICE_LOST: buffer->pushCstr(buffer, "VK_ERROR_DEVICE_LOST", 20); break;
        case VK_ERROR_SURFACE_LOST_KHR: buffer->pushCstr(buffer, "VK_ERROR_SURFACE_LOST_KHR", 25); break;
        case VK_ERROR_OUT_OF_DATE_KHR: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_DATE_KHR", 24); break;
        case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT: buffer->pushCstr(buffer, "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT", 44); break;
        case VK_NOT_READY: buffer->pushCstr(buffer, "VK_NOT_READY", 12); break;
        case VK_ERROR_COMPRESSION_EXHAUSTED_EXT: buffer->pushCstr(buffer, "VK_ERROR_COMPRESSION_EXHAUSTED_EXT", 34); break;
        case VK_ERROR_LAYER_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_LAYER_NOT_PRESENT", 26); break;
        case VK_ERROR_EXTENSION_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_EXTENSION_NOT_PRESENT", 30); break;
        case VK_ERROR_FEATURE_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_FEATURE_NOT_PRESENT", 28); break;
        case VK_ERROR_TOO_MANY_OBJECTS: buffer->pushCstr(buffer, "VK_ERROR_TOO_MANY_OBJECTS", 25); break;
        case VK_ERROR_FRAGMENTED_POOL: buffer->pushCstr(buffer, "VK_ERROR_FRAGMENTED_POOL", 24); break;
        case VK_ERROR_OUT_OF_POOL_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_POOL_MEMORY", 27); break;
        case VK_ERROR_MEMORY_MAP_FAILED: buffer->pushCstr(buffer, "VK_ERROR_MEMORY_MAP_FAILED", 26); break;
        case VK_ERROR_OUT_OF_HOST_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_HOST_MEMORY", 27); break;
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_DEVICE_MEMORY", 29); break;
        case VK_ERROR_FRAGMENTATION: buffer->pushCstr(buffer, "VK_ERROR_FRAGMENTATION", 22); break;
        case VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS: buffer->pushCstr(buffer, "VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS", 39); break;
        case VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR", 38); break;
        case VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR", 47); break;
        case VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR", 50); break;
        case VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR", 47); break;
        case VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR", 46); break;
        case VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR", 44); break;
        case VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR: buffer->pushCstr(buffer, "VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR", 41); break;
        case VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT: buffer->pushCstr(buffer, "VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT", 53); break;
        case VK_ERROR_NOT_PERMITTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_NOT_PERMITTED_KHR", 26); break;
        case VK_ERROR_UNKNOWN: buffer->pushCstr(buffer, "VK_ERROR_UNKNOWN", 16); break;
        default: buffer->pushCstr(buffer, "Unknown vulkan error", 20);
    }
}


#ifdef DBC_LIBRARY_SPIRV_REFLECT_PRESENT
ErrorCode dbc_spvErrToDBCErr(SpvReflectResult result) {
    switch(result) {
        case SPV_REFLECT_RESULT_SUCCESS: return ERR_SUCCESS;
        case SPV_REFLECT_RESULT_NOT_READY: return ERR_IN_USE;
        case SPV_REFLECT_RESULT_ERROR_PARSE_FAILED: return ERR_PARSE_FAIL;
        case SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED: return ERR_ALLOC_FAIL;
        case SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED: return ERR_INSUFFICIENT_SPACE;
        case SPV_REFLECT_RESULT_ERROR_NULL_POINTER: return ERR_ILLEGAL_PARAMS;
        case SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR: return ERR_LOGIC_TRAP;
        case SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND: return ERR_NO_MATCH;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE: return ERR_ILLEGAL_PARAMS;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER: return ERR_WRONG_TYPE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF: return ERR_UNEXPECTED_DATA_END;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW: return ERR_NUMERIC_OVERFLOW;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION: return ERR_STACK_OVERFLOW;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION: return ERR_COMMAND_UNKNOWN;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA: return ERR_WRONG_TYPE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE: return ERR_INVALID_STATE;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_MAX_RECURSIVE_EXCEEDED: return ERR_STACK_OVERFLOW;
        default: return ERR_UNHANDLED_CASE;
    }

    return ERR_UNREACHABLE;
}

void dbc_spvErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod) {
    SpvReflectResult result = va_arg(*args, SpvReflectResult);

    switch(result) {
        case SPV_REFLECT_RESULT_SUCCESS: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_SUCCESS", 26); break;
        case SPV_REFLECT_RESULT_NOT_READY: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_NOT_READY", 28); break;
        case SPV_REFLECT_RESULT_ERROR_PARSE_FAILED: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_PARSE_FAILED", 37); break;
        case SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED", 37); break;
        case SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED", 39); break;
        case SPV_REFLECT_RESULT_ERROR_NULL_POINTER: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_NULL_POINTER", 37); break;
        case SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR", 39); break;
        case SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH", 39); break;
        case SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND", 42); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE", 48); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER", 51); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF", 45); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE", 51); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW", 50); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS", 52); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION", 40); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION", 50); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA", 52); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE", 61); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT", 50); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE", 53); break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_MAX_RECURSIVE_EXCEEDED: buffer->pushCstr(buffer, "SPV_REFLECT_RESULT_ERROR_SPIRV_MAX_RECURSIVE_EXCEEDED", 53); break;
        default: buffer->pushCstr(buffer, "Unknown spv error", 17);
    }
}
#endif
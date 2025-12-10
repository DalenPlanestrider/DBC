#include "dbc/render/vulkan/l0_util.h"
#include "dbc/render/vulkan/l4_asset.h"

const char* dbc_vkUtilStageNameString(VkShaderStageFlagBits flags) {
    switch(flags) {
        case VK_SHADER_STAGE_VERTEX_BIT: return "VK_SHADER_STAGE_VERTEX_BIT";
        case VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT: return "VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT";
        case VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT: return "VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT";
        case VK_SHADER_STAGE_GEOMETRY_BIT: return "VK_SHADER_STAGE_GEOMETRY_BIT";
        case VK_SHADER_STAGE_FRAGMENT_BIT: return "VK_SHADER_STAGE_FRAGMENT_BIT";
        case VK_SHADER_STAGE_COMPUTE_BIT: return "VK_SHADER_STAGE_COMPUTE_BIT";
        case VK_SHADER_STAGE_ALL_GRAPHICS: return "VK_SHADER_STAGE_ALL_GRAPHICS";
        case VK_SHADER_STAGE_ALL: return "VK_SHADER_STAGE_ALL";
        case VK_SHADER_STAGE_RAYGEN_BIT_KHR: return "VK_SHADER_STAGE_RAYGEN_BIT_KHR";
        case VK_SHADER_STAGE_ANY_HIT_BIT_KHR: return "VK_SHADER_STAGE_ANY_HIT_BIT_KHR";
        case VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR: return "VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR";
        case VK_SHADER_STAGE_MISS_BIT_KHR: return "VK_SHADER_STAGE_MISS_BIT_KHR";
        case VK_SHADER_STAGE_INTERSECTION_BIT_KHR: return "VK_SHADER_STAGE_INTERSECTION_BIT_KHR";
        case VK_SHADER_STAGE_CALLABLE_BIT_KHR: return "VK_SHADER_STAGE_CALLABLE_BIT_KHR";
        case VK_SHADER_STAGE_TASK_BIT_EXT: return "VK_SHADER_STAGE_TASK_BIT_EXT";
        case VK_SHADER_STAGE_MESH_BIT_EXT: return "VK_SHADER_STAGE_MESH_BIT_EXT";
        case VK_SHADER_STAGE_SUBPASS_SHADING_BIT_HUAWEI: return "VK_SHADER_STAGE_SUBPASS_SHADING_BIT_HUAWEI";
        case VK_SHADER_STAGE_CLUSTER_CULLING_BIT_HUAWEI: return "VK_SHADER_STAGE_CLUSTER_CULLING_BIT_HUAWEI";
        default: return "VK_SHADER_STAGE_UNKNOWN_OR_COMPOSITE";
    }
}

VkShaderStageFlagBits dbc_vkUtilDBCStageToVkStage(DBCShaderStageType type) {
     switch(type) {
        case DBC_SHADER_STAGE_VERTEX: return VK_SHADER_STAGE_VERTEX_BIT;
        case DBC_SHADER_STAGE_FRAGMENT: return VK_SHADER_STAGE_FRAGMENT_BIT;
        case DBC_SHADER_STAGE_GEOMETRY: return VK_SHADER_STAGE_GEOMETRY_BIT;
        case DBC_SHADER_STAGE_TESSELLATION_CONTROL: return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
        case DBC_SHADER_STAGE_TESSELLATION_EVAL: return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
        case DBC_SHADER_STAGE_COMPUTE: return VK_SHADER_STAGE_COMPUTE_BIT;
        default:
            return 0;
    }
}

void dbc_vkUtilResultPrinter(DBCPrintBuffer* buffer, va_list arg, const char* modifier) {
    VkResult result = va_arg(arg, VkResult);

    switch(result) {
        case VK_SUCCESS: buffer->pushCstr(buffer, "VK_SUCCESS", 10); break;
        case VK_NOT_READY: buffer->pushCstr(buffer, "VK_NOT_READY", 12); break;
        case VK_TIMEOUT: buffer->pushCstr(buffer, "VK_TIMEOUT", 10); break;
        case VK_EVENT_SET: buffer->pushCstr(buffer, "VK_EVENT_SET", 12); break;
        case VK_EVENT_RESET: buffer->pushCstr(buffer, "VK_EVENT_RESET", 14); break;
        case VK_INCOMPLETE: buffer->pushCstr(buffer, "VK_INCOMPLETE", 13); break;
        case VK_ERROR_OUT_OF_HOST_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_HOST_MEMORY", 27); break;
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_DEVICE_MEMORY", 29); break;
        case VK_ERROR_INITIALIZATION_FAILED: buffer->pushCstr(buffer, "VK_ERROR_INITIALIZATION_FAILED", 30); break;
        case VK_ERROR_DEVICE_LOST: buffer->pushCstr(buffer, "VK_ERROR_DEVICE_LOST", 20); break;
        case VK_ERROR_MEMORY_MAP_FAILED: buffer->pushCstr(buffer, "VK_ERROR_MEMORY_MAP_FAILED", 26); break;
        case VK_ERROR_LAYER_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_LAYER_NOT_PRESENT", 26); break;
        case VK_ERROR_EXTENSION_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_EXTENSION_NOT_PRESENT", 30); break;
        case VK_ERROR_FEATURE_NOT_PRESENT: buffer->pushCstr(buffer, "VK_ERROR_FEATURE_NOT_PRESENT", 28); break;
        case VK_ERROR_INCOMPATIBLE_DRIVER: buffer->pushCstr(buffer, "VK_ERROR_INCOMPATIBLE_DRIVER", 28); break;
        case VK_ERROR_TOO_MANY_OBJECTS: buffer->pushCstr(buffer, "VK_ERROR_TOO_MANY_OBJECTS", 25); break;
        case VK_ERROR_FORMAT_NOT_SUPPORTED: buffer->pushCstr(buffer, "VK_ERROR_FORMAT_NOT_SUPPORTED", 29); break;
        case VK_ERROR_FRAGMENTED_POOL: buffer->pushCstr(buffer, "VK_ERROR_FRAGMENTED_POOL", 24); break;
        case VK_ERROR_UNKNOWN: buffer->pushCstr(buffer, "VK_ERROR_UNKNOWN", 16); break;
        case VK_ERROR_OUT_OF_POOL_MEMORY: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_POOL_MEMORY", 27); break;
        case VK_ERROR_INVALID_EXTERNAL_HANDLE: buffer->pushCstr(buffer, "VK_ERROR_INVALID_EXTERNAL_HANDLE", 32); break;
        case VK_ERROR_FRAGMENTATION: buffer->pushCstr(buffer, "VK_ERROR_FRAGMENTATION", 22); break;
        case VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS: buffer->pushCstr(buffer, "VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS", 39); break;
        case VK_PIPELINE_COMPILE_REQUIRED: buffer->pushCstr(buffer, "VK_PIPELINE_COMPILE_REQUIRED", 28); break;
        case VK_ERROR_SURFACE_LOST_KHR: buffer->pushCstr(buffer, "VK_ERROR_SURFACE_LOST_KHR", 25); break;
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: buffer->pushCstr(buffer, "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR", 33); break;
        case VK_SUBOPTIMAL_KHR: buffer->pushCstr(buffer, "VK_SUBOPTIMAL_KHR", 17); break;
        case VK_ERROR_OUT_OF_DATE_KHR: buffer->pushCstr(buffer, "VK_ERROR_OUT_OF_DATE_KHR", 24); break;
        case VK_ERROR_INCOMPATIBLE_DISPLAY_KHR: buffer->pushCstr(buffer, "VK_ERROR_INCOMPATIBLE_DISPLAY_KHR", 33); break;
        case VK_ERROR_VALIDATION_FAILED_EXT: buffer->pushCstr(buffer, "VK_ERROR_VALIDATION_FAILED_EXT", 30); break;
        case VK_ERROR_INVALID_SHADER_NV: buffer->pushCstr(buffer, "VK_ERROR_INVALID_SHADER_NV", 26); break;
        case VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR", 38); break;
        case VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR", 47); break;
        case VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR", 50); break;
        case VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR", 47); break;
        case VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR", 46); break;
        case VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR", 44); break;
        case VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT: buffer->pushCstr(buffer, "VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT", 53); break;
        case VK_ERROR_NOT_PERMITTED_KHR: buffer->pushCstr(buffer, "VK_ERROR_NOT_PERMITTED_KHR", 26); break;
        case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT: buffer->pushCstr(buffer, "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT", 44); break;
        case VK_THREAD_IDLE_KHR: buffer->pushCstr(buffer, "VK_THREAD_IDLE_KHR", 18); break;
        case VK_THREAD_DONE_KHR: buffer->pushCstr(buffer, "VK_THREAD_DONE_KHR", 18); break;
        case VK_OPERATION_DEFERRED_KHR: buffer->pushCstr(buffer, "VK_OPERATION_DEFERRED_KHR", 25); break;
        case VK_OPERATION_NOT_DEFERRED_KHR: buffer->pushCstr(buffer, "VK_OPERATION_NOT_DEFERRED_KHR", 29); break;
        case VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR: buffer->pushCstr(buffer, "VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR", 41); break;
        case VK_ERROR_COMPRESSION_EXHAUSTED_EXT: buffer->pushCstr(buffer, "VK_ERROR_COMPRESSION_EXHAUSTED_EXT", 34); break;
        case VK_INCOMPATIBLE_SHADER_BINARY_EXT: buffer->pushCstr(buffer, "VK_INCOMPATIBLE_SHADER_BINARY_EXT", 33); break;
        default: buffer->pushCstr(buffer, "Unknown VK result", 17); break;
    }
}

void dbc_vkUtilPrintShader(DBCPrintBuffer* buffer, va_list arg, const char* modifier) {
    VkShader* shader = va_arg(arg, VkShader*);

    buffer->pushChar(buffer, '\n');

    buffer->pushCstr(buffer, "Introspected shader details:\n\n", 30);

    if (shader->inputCount == 0) {
        buffer->pushCstr(buffer, "Shader Inputs: NONE", 19);
    }
    else {
        buffer->pushCstr(buffer, "Shader Inputs:\n", 15);

        for(size_t i = 0; i < shader->inputCount; i++) {
            VkShaderInput* input = &shader->inputs[i];

            buffer->pushCstr(buffer, "    Name: ", 10);
            buffer->pushCstr(buffer, input->name->data, input->name->len);
            buffer->pushChar(buffer, '\n');

            buffer->pushCstr(buffer, "        Location: ", 18);
            dbc_printCompose(buffer, "uint32_t", input->location);
            buffer->pushChar(buffer, '\n');

            buffer->pushCstr(buffer, "        Offset: ", 16);
            dbc_printCompose(buffer, "uint32_t", input->offset);
            buffer->pushChar(buffer, '\n');
        }
    }

    if (shader->totalBindingCount == 0) {
        buffer->pushCstr(buffer, "Shader Uniforms: NONE", 21);
    }
    else {
        buffer->pushCstr(buffer, "Shader Uniforms:\n", 17);

        for(size_t i = 0; i < shader->stageCount; i++) {
            if (shader->stages[i].bindingCount == 0) {
                continue;
            }

            buffer->pushCstr(buffer, "     ", 4);

            const char* stageName = dbc_shaderStageTypeName(shader->stages[i].stageType);

            buffer->pushCstr(buffer, stageName, dbc_strlenCstr(stageName));
            buffer->pushChar(buffer, '\n');

            for(size_t j = 0; j < shader->stages[i].bindingCount; j++) {
                VkShaderBinding* binding = &shader->stages[i].bindings[j];

                buffer->pushCstr(buffer, "        Binding Name: ", 22);
                buffer->pushCstr(buffer, binding->name->data, binding->name->len);
                buffer->pushChar(buffer, '\n');

                buffer->pushCstr(buffer, "            Binding: ", 21);
                dbc_printCompose(buffer, "uint32_t", binding->binding);
                buffer->pushChar(buffer, '\n');

                DBC_ASSERT(sizeof(uint64_t) == sizeof(VkDeviceSize), "Not a matching size");

                buffer->pushCstr(buffer,    "            Offset: ", 20);
                dbc_printCompose(buffer, "uint64_t", binding->offset);
                buffer->pushChar(buffer, '\n');
                
                buffer->pushCstr(buffer,    "            Size: ", 18);
                dbc_printCompose(buffer, "uint64_t", binding->size);
                buffer->pushChar(buffer, '\n');

                buffer->pushCstr(buffer,    "            Variables:\n", 23);

                for(size_t k = 0; k < binding->uniformCount; k++) {
                    VkShaderUniform* uniform = &binding->uniforms[k];

                    buffer->pushCstr(buffer, "                ", 16);
                    buffer->pushCstr(buffer, "Name: ", 6);
                    buffer->pushCstr(buffer, uniform->name->data, uniform->name->len);
                    buffer->pushChar(buffer, '\n');

                    buffer->pushCstr(buffer, "                    ", 20);
                    buffer->pushCstr(buffer, "Offset: ", 8);
                    dbc_printCompose(buffer, "uint64_t", uniform->offset);
                    buffer->pushChar(buffer, '\n');

                    buffer->pushCstr(buffer, "                    ", 20);
                    buffer->pushCstr(buffer, "Size: ", 6);
                    dbc_printCompose(buffer, "uint64_t", uniform->size);
                    buffer->pushChar(buffer, '\n');
                }
            }
        }
    }
}


size_t dbc_vkUtilInputVarTypeSize(SpvReflectFormat format) {
    switch(format) {
        case SPV_REFLECT_FORMAT_R16_UINT: return 2;
        case SPV_REFLECT_FORMAT_R16_SINT: return 2;
        case SPV_REFLECT_FORMAT_R16_SFLOAT: return 2;
        case SPV_REFLECT_FORMAT_R16G16_UINT: return 4;
        case SPV_REFLECT_FORMAT_R16G16_SINT: return 4;
        case SPV_REFLECT_FORMAT_R16G16_SFLOAT: return 4;
        case SPV_REFLECT_FORMAT_R16G16B16_UINT: return 6;
        case SPV_REFLECT_FORMAT_R16G16B16_SINT: return 6;
        case SPV_REFLECT_FORMAT_R16G16B16_SFLOAT: return 6;
        case SPV_REFLECT_FORMAT_R16G16B16A16_UINT: return 8;
        case SPV_REFLECT_FORMAT_R16G16B16A16_SINT: return 8;
        case SPV_REFLECT_FORMAT_R16G16B16A16_SFLOAT: return 8;
        case SPV_REFLECT_FORMAT_R32_UINT: return 4;
        case SPV_REFLECT_FORMAT_R32_SINT: return 4;
        case SPV_REFLECT_FORMAT_R32_SFLOAT: return 4;
        case SPV_REFLECT_FORMAT_R32G32_UINT: return 8;
        case SPV_REFLECT_FORMAT_R32G32_SINT: return 8;
        case SPV_REFLECT_FORMAT_R32G32_SFLOAT: return 8;
        case SPV_REFLECT_FORMAT_R32G32B32_UINT: return 12;
        case SPV_REFLECT_FORMAT_R32G32B32_SINT: return 12;
        case SPV_REFLECT_FORMAT_R32G32B32_SFLOAT: return 12;
        case SPV_REFLECT_FORMAT_R32G32B32A32_UINT: return 16;
        case SPV_REFLECT_FORMAT_R32G32B32A32_SINT: return 16;
        case SPV_REFLECT_FORMAT_R32G32B32A32_SFLOAT: return 16;
        case SPV_REFLECT_FORMAT_R64_UINT: return 8;
        case SPV_REFLECT_FORMAT_R64_SINT: return 8;
        case SPV_REFLECT_FORMAT_R64_SFLOAT: return 8;
        case SPV_REFLECT_FORMAT_R64G64_UINT: return 16;
        case SPV_REFLECT_FORMAT_R64G64_SINT: return 16;
        case SPV_REFLECT_FORMAT_R64G64_SFLOAT: return 16;
        case SPV_REFLECT_FORMAT_R64G64B64_UINT: return 24;
        case SPV_REFLECT_FORMAT_R64G64B64_SINT: return 24;
        case SPV_REFLECT_FORMAT_R64G64B64_SFLOAT: return 24;
        case SPV_REFLECT_FORMAT_R64G64B64A64_UINT: return 32;
        case SPV_REFLECT_FORMAT_R64G64B64A64_SINT: return 32;
        case SPV_REFLECT_FORMAT_R64G64B64A64_SFLOAT: return 32;

        case SPV_REFLECT_FORMAT_UNDEFINED:
        default: return 0;
    }
}

ErrorCode dbc_vkUtilCopyBuffer(DBCVulkanRenderer* vk, VkWindowScope* vkwin, VkBuffer src, VkBuffer dest, VkDeviceSize size) {
    VkCommandBufferAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandPool = vkwin->cmdPool,
        .commandBufferCount = 1
    };

    VkCommandBuffer copyBuffer;
    vkAllocateCommandBuffers(vk->device, &allocInfo, &copyBuffer);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };

    vkBeginCommandBuffer(copyBuffer, &beginInfo);

    VkBufferCopy copyRegion = {
        .size = size,
    };

    vkCmdCopyBuffer(copyBuffer, src, dest, 1, &copyRegion);

    vkEndCommandBuffer(copyBuffer);

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &copyBuffer
    };

    // TODO: Terrible sync approach, at some point, should switch to using a fence/memory buffer
    // to test during drawing, so as to not draw unsubmitted geometry
    vkQueueSubmit(vk->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk->graphicsQueue);

    vkFreeCommandBuffers(vk->device, vkwin->cmdPool, 1, &copyBuffer);

    return ERR_SUCCESS;
}

ErrorCode dbc_vkUtilBindMaterial(DBCVulkanRenderer* vk, DBCOptWindow* window, ResourceHandle material) {
    VkWindowScope* scope = window->scope;
    uint32_t frameIndex = scope->curFrame;
    VkFrameState* curState = &scope->framestates[frameIndex];

    VkResult result;

    VkMaterial* mat = dbc_vkGetMaterial(vk->assets, material);
    if (!mat) { return ERR_NO_MATERIAL; }

    VkShader* shader = dbc_vkGetShader(vk->assets, mat->shader);

    if (curState->boundMaterial != material) {

        if (curState->boundPipeline != mat->shader) {
            vkCmdBindPipeline(scope->cmdBuffers[frameIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, shader->pipeline);

            curState->boundPipeline = mat->shader;

            /* @note: by specifying a negative viewport height, the Y axis of the viewport is flipped,
             * so that it is aligned with the OpenGL convention of +Y being up. This also requires
             * changing the height, so that the viewport is not off the window.
             *
             * This will also reverse the winding order and normals/tangents/bitangents
             *
             * This technically requires the extenison VK_KHR_Maintenance1, but post Vulkan 1.1, this
             * extension became a core part of the standard.
            */

            float swapWidth = (float)scope->swapExtent.width;
            float swapHeight = (float)scope->swapExtent.height;

            #if VK_FLIP_VIEWPORT
            VkViewport viewport = {
                .x = 0,
                .y = swapHeight,
                .width = swapWidth,
                .height = -swapHeight,
                .minDepth = 0.0f,
                .maxDepth = 1.0f
            };
            #else
            VkViewport viewport = {
                .width = swapWidth,
                .height = swapHeight,
                .minDepth = 0.0f,
                .maxDepth = 1.0f
            };
            #endif

            vkCmdSetViewport(scope->cmdBuffers[frameIndex], 0, 1, &viewport);

            VkRect2D scissor = {
                .extent = scope->swapExtent
            };

            vkCmdSetScissor(scope->cmdBuffers[frameIndex], 0, 1, &scissor);
        }



        VkTexture* textures[DBC_MAX_MATERIAL_TEXTURES] = {0};
        size_t texCount = 0;

        for(; texCount < DBC_MAX_MATERIAL_TEXTURES; texCount++) {
            if (mat->textures[texCount] == 0) { break; }

            textures[texCount] = dbc_vkGetTexture(vk->assets, mat->textures[texCount]);

            if (!textures[texCount]) {
                return ERR_NO_TEXTURE;
            }

            /*      TODO: when textures are implemented
            if (textures[texCount] != curState->boundTextures[texCount]) {

            }
            */
        }

        curState->boundMaterial = material;
    }


    if (mat->descriptorPool != VK_NULL_HANDLE) {
        VkUniformBuffer* ubo = &mat->frameUBOs[frameIndex];

        if (ubo->generation != mat->primaryGeneration) {
            void* uboMemory = NULL;

            if ((result = vkMapMemory(vk->device, ubo->allocatedBuf.allocation.devmem, ubo->allocatedBuf.allocation.offset, ubo->allocatedBuf.allocation.size, 0, &uboMemory)) != VK_SUCCESS) {
                VK_ERROR("Failed to map UBO {uint32_t}", frameIndex);
                return ERR_SYSCALL_FAIL;
            }

            memcpy(uboMemory, mat->primaryUBOData, mat->primarySize);
            vkUnmapMemory(vk->device, ubo->allocatedBuf.allocation.devmem);

            ubo->generation = mat->primaryGeneration;
        }

        vkCmdBindDescriptorSets(
            scope->cmdBuffers[frameIndex],
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            shader->layout,
            0,
            1,
            &mat->descriptorSets[frameIndex],
            0,
            NULL
        );



    }

    return ERR_SUCCESS;
}

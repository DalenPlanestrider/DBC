#ifndef DBC_VULKAN_UTIL_H
#define DBC_VULKAN_UTIL_H

#include "dbc/render/vulkan/volk.h"
#include "dbc/render/vulkan/spirv_reflect.h"
#include "dbc/render/render.h"
#include "dbc/log.h"


struct DBCVulkanRenderer;
typedef struct DBCVulkanRenderer DBCVulkanRenderer;

struct VkWindowScope;
typedef struct VkWindowScope VkWindowScope;

/** Convert a DBC shader stage to a vulkan shader stage flag bits
 * @param type The DBC shader stage
 * @return The vulkan shader stage
 */
VkShaderStageFlagBits dbc_vkUtilDBCStageToVkStage(DBCShaderStageType type);

/** Get the name of a vulkan shader stage
 * @param flags The vulkan shader stage
 * @return The name of the stage, or "VK_SHADER_STAGE_UNKNOWN_OR_COMPOSITE"
 */
const char* dbc_vkUtilStageNameString(VkShaderStageFlagBits flags);

/** Get the size in bytes of a shader's input type
 * @param format The type of the input
 * @return The size in bytes, or 0 if unknown
 */
size_t dbc_vkUtilInputVarTypeSize(SpvReflectFormat format);

/** Copy the contents of a buffer into another buffer
 * @param vk The renderer
 * @param vkwin The window
 * @param src The source buffer
 * @param dest The destination buffer
 * @param size The total number of bytes to copy
 * @return
 */
ErrorCode dbc_vkUtilCopyBuffer(DBCVulkanRenderer* vk, VkWindowScope* vkwin, VkBuffer src, VkBuffer dest, VkDeviceSize size);


/** Record all required commands into the current frame's command buffer in order to bind a material
 * @param vk The renderer
 * @param window The window
 * @param material The material to bind
 * @return ERR_NO_MATERIAL - if the material is invalid
 * @return ERR_NO_TEXTURE - if a texture of the material is invalid
 * @return ERR_SYSCALL_FAIL - if a UBO fails to map
 * @return ERR_SUCCESS
 */
ErrorCode dbc_vkUtilBindMaterial(DBCVulkanRenderer* vk, DBCOptWindow* window, ResourceHandle material);







/** The printer function used for vk results. Generally shouldn't be called directly
 * @param buffer The buffer to print to
 * @param arg The argument
 * @param modifier The modifier string
 */
void dbc_vkUtilResultPrinter(DBCPrintBuffer* buffer, va_list arg, const char* modifier);

/** The printer function used for introspected shaders. Generally shouldn't be called directly
 * @param buffer The buffer to print to
 * @param arg The argument
 * @param modifier The modifier string
 */
void dbc_vkUtilPrintShader(DBCPrintBuffer* buffer, va_list arg, const char* modifier);


#endif //DBC_VULKAN_UTIL_H
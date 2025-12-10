#ifndef DBC_VKTEXTURE_H
#define DBC_VKTEXTURE_H

#include "dbc/render/vulkan/vkcore.h"

typedef struct DBCVkTexture {
    DBCResourceHandle handle;

    DBCVkImage image;
    VkImageView view;
    size_t width, height, depth, channels;
    VkImageLayout layout;
    VkSampler sampler;
} DBCVkTexture;

typedef struct DBCVkTextureCreateInfo {
    DBCImageData imageData;
} DBCVkTextureCreateInfo;

/** Create a texture
 *
 * @param system The rendering system
 * @param data The data to use to create the texture
 * @param texOut The produced texture
 * @return
 */
ErrorCode dbc_vkTextureCreate(DBCVkSystem* system, const DBCVkTextureCreateInfo* data, DBCVkTexture* texOut);

/** Destroy a texture
 *
 * @param system The rendering system
 * @param texture The texture to destroy
 */
void dbc_vkTextureDestroy(DBCVkSystem* system, DBCVkTexture* texture);


#endif //DBC_VKTEXTURE_H

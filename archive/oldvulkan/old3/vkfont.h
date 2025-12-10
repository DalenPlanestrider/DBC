#ifndef DBC_VKFONT_H
#define DBC_VKFONT_H

#include "dbc/render/vulkan/vkcore.h"
#include "dbc/system/font.h"
#include "dbc/render/vulkan/vktexture.h"

typedef struct DBCVkFont {
    DBCResourceHandle handle;

    DBCFont* font;
    DBCVkTexture texture;
    VkImageView view;
    DBCVkDescriptorSetArray* descriptorSet;
    uint32_t poolid;
} DBCVkFont;

ErrorCode dbc_vkFontCreate(DBCVkSystem* system, DBCVkFont* font, const DBCVkTextureCreateInfo* data);
void dbc_vkFontDestroy(DBCVkSystem* system, DBCVkFont* font);

#endif //DBC_VKFONT_H

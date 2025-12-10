#ifndef DBC_VKTEXT_H
#define DBC_VKTEXT_H

#include "dbc/render/vulkan/vkcore.h"
#include "dbc/render/vulkan/vkmesh.h"
#include "dbc/system/font.h"

#define DBCVK_TEXT_BATCHING_THRESHOLD 1000

typedef struct DBCVkText {
    DBCResourceHandle handle;

    str* text;
    strview view;
    bool dirty;
    bool dynamicHint;

    DBCVkMesh mesh;
    DBCResourceHandle lastFont;

    DBCShapedText* shapedText;
    DBCLayoutText* layoutText;
} DBCVkText;

ErrorCode dbc_vkTextCreate(DBCVkSystem* system, DBCVkText* textOut);
ErrorCode dbc_vkTextUpdate(DBCVkSystem* system, DBCVkText* text, DBCVkFont* font);
void dbc_vkTextDestroy(DBCVkSystem* system, DBCVkText* text);

#endif //DBC_VKTEXT_H

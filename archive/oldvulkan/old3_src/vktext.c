#include "dbc/render/vulkan/vktext.h"
#include "dbc/render/vulkan/vksystem.h"
#include "dbc/render/vulkan/vkfont.h"



ErrorCode dbc_vkTextCreate(DBCVkSystem* system, DBCVkText* textOut) {
    *textOut = (DBCVkText){
        .lastFont = DBC_INVALID_RESOURCE,
        .dirty = true,
    };

    return ERR_SUCCESS;
}

ErrorCode dbc_vkTextUpdate(DBCVkSystem* system, DBCVkText* text, DBCVkFont* font) {
    DBC_SCRATCH_PUSH();
    ErrorCode code = ERR_SUCCESS;

    dbc_fontDestroyShapedText(text->shapedText);
    dbc_vkMeshDestroy(system, &text->mesh);

    DBCOptShapedText otext = dbc_fontShapeText(font->font, text->view, NULL);
    if (!otext.valid) { return otext.code; }

    text->shapedText = otext.text;


    DBCTextLayoutContext tlctx = {
        .linebreakMode = DBC_LINEBREAK_WORD_BOUNDARY,
    };

    tlctx.baseColor[0] = 1.0f;
    tlctx.baseColor[1] = 1.0f;
    tlctx.baseColor[2] = 1.0f;
    tlctx.baseColor[3] = 1.0f;

    DBCOptLayoutText optLayoutText = dbc_textLayout(text->shapedText, font->font, &tlctx);

    if (!optLayoutText.valid) { return optLayoutText.code; }

    text->layoutText = optLayoutText.value;

    if (text->view.len == 0 || (text->dynamicHint && text->view.len < DBCVK_TEXT_BATCHING_THRESHOLD)) {
        goto end;
    }

    size_t vertexCount = text->layoutText->quadCount * 4;
    size_t floatCount = vertexCount * 8;
    size_t floatBytes = floatCount * sizeof(float);

    size_t tris = text->layoutText->quadCount * 2;
    size_t indexCount = tris * 3;
    size_t indexBytes = indexCount * sizeof(uint32_t);

    float* verts = dbc_alloc(dbc_scratchAllocator(), floatBytes);
    if (!verts) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    uint32_t* indices = dbc_alloc(dbc_scratchAllocator(), indexBytes);
    if (!indices) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }


    for (size_t i = 0; i < text->layoutText->quadCount ; i++) {
        const DBCTextQuad* quad = &text->layoutText->quads[i];

        size_t vpos = i * (4 * 8); // 4 verts * 8 floats per vert

        const float x = quad->pos[0], y = quad->pos[1], w = quad->pos[2], h = quad->pos[3];
        const float tx = quad->tex[0], ty = quad->tex[1], tw = quad->tex[2], th = quad->tex[3];
        const float r = quad->color[0], g = quad->color[1], b = quad->color[2], a = quad->color[3];

        // Top left
        verts[vpos + 0] = x;
        verts[vpos + 1] = y;
        verts[vpos + 2] = tx;
        verts[vpos + 3] = ty;
        verts[vpos + 4] = r;
        verts[vpos + 5] = g;
        verts[vpos + 6] = b;
        verts[vpos + 7] = a;

        // Top Right
        verts[vpos + 8] = x + w;
        verts[vpos + 9] = y;
        verts[vpos + 10] = tx + tw;
        verts[vpos + 11] = ty;
        verts[vpos + 12] = r;
        verts[vpos + 13] = g;
        verts[vpos + 14] = b;
        verts[vpos + 15] = a;

        // Bottom Right
        verts[vpos + 16] = x + w;
        verts[vpos + 17] = y + h;
        verts[vpos + 18] = tx + tw;
        verts[vpos + 19] = ty + th;
        verts[vpos + 20] = r;
        verts[vpos + 21] = g;
        verts[vpos + 22] = b;
        verts[vpos + 23] = a;

        // Bottom Left
        verts[vpos + 24] = x;
        verts[vpos + 25] = y + h;
        verts[vpos + 26] = tx;
        verts[vpos + 27] = ty + th;
        verts[vpos + 28] = r;
        verts[vpos + 29] = g;
        verts[vpos + 30] = b;
        verts[vpos + 31] = a;

        size_t ipos = i * 6; // 2 tris per quad * 3 indices per tri
        uint32_t baseVert = i * 4;


        indices[ipos + 0] = baseVert + 0;
        indices[ipos + 1] = baseVert + 1;
        indices[ipos + 2] = baseVert + 2;

        indices[ipos + 3] = baseVert + 0;
        indices[ipos + 4] = baseVert + 2;
        indices[ipos + 5] = baseVert + 3;
    }

    DBCMeshData meshData = {
        .vertexCount = vertexCount,
        .indexCount = indexCount,
        .vertexData = verts,
        .indexData = indices,
        .layout = {
            .fields = { DBC_VERTEX_POS_VEC2, DBC_VERTEX_UV_VEC2, DBC_VERTEX_COLOR_VEC4 },
        }
    };

    try(dbc_vkMeshCreate(system, &meshData, &text->mesh)) {
        goto end;
    }

end:
    DBC_SCRATCH_POP();

    if (code == ERR_SUCCESS) {
        text->lastFont = font->handle;
        text->dirty = false;
    }

    return code;
}

void dbc_vkTextDestroy(DBCVkSystem* system, DBCVkText* text) {
    dbc_free(system->base.allocator, text->text);
    dbc_vkMeshDestroy(system, &text->mesh);
    dbc_fontDestroyShapedText(text->shapedText);
    dbc_textLayoutDestroy(text->layoutText);
}

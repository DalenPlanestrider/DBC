#include "dbc/system/font.h"
#include "dbc/math/math.h"
#include "dbc/lib/freetype.h"
#include "dbc/lib/harfbuzz.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"
#include "dbc/math/float.h"


/** Calculate a glyph's ascent. Mostly so I don't have to keep remembering the formula.
 * @param glyph The glyph
 * @return The glyph's ascent in pixels
 */
float ascent(const DBCGlyphBounds* glyph) {
    return glyph->horBearingY;
}

/** Calculate a glyph's descent. Mostly so I don't have to keep remembering the formula.
 * @param glyph The glyph
 * @return The glyph's ascent in pixels
 */
float descent(const DBCGlyphBounds* glyph) {
    return glyph->glyphHeight - glyph->horBearingY;
}

/** Calculate the total vertical extent a glyph can take up.
 * @param glyph The glyph
 * @return The glyph's total vertical space in pixels
 */
float verticalExtent(const DBCGlyphBounds* glyph) {
    return glyph->glyphHeight + ascent(glyph) + descent(glyph);
}




typedef struct {
    DBCFont base;

#if DBC_LIBRARY_FREETYPE_PRESENT
    FT_Face ftface;
    DBCGlyph* shapingInfo;
#endif

#if DBC_LIBRARY_HARFBUZZ_PRESENT
    hb_blob_t* hbblob;
    hb_face_t* hbface;
    hb_font_t* hbfont;
#endif
} DBCLinuxFont;

#if DBC_LIBRARY_FREETYPE_PRESENT
static FT_Library ftlib = NULL;

static ErrorCode loadFT() {
    if (ftlib) { return ERR_SUCCESS; }

    ErrorCode code;
    if ((code = dbc_libLoadFreeType())) { return code; }

    FT_Error err = FT_Init_FreeType(&ftlib);
    if (err) { return ERR_LIBRARY_CALL_FAIL; }

    return ERR_SUCCESS;
}

static ErrorCode initFreetypeInfoFromFile(DBCLinuxFont* linuxFont, strview path) {
    FT_Error fterr;
    fterr = FT_New_Face(ftlib, path.data, 0, &linuxFont->ftface);
    if (fterr) { return ERR_LIBRARY_CALL_FAIL; }

    return ERR_SUCCESS;
}


static ErrorCode initFreetypeInfoFromMemory(DBCLinuxFont* linuxFont, const void* data, long len) {
    FT_Error fterr;
    fterr = FT_New_Memory_Face(ftlib, data, len, 0, &linuxFont->ftface);
    if (fterr) { return ERR_LIBRARY_CALL_FAIL; }

    return ERR_SUCCESS;
}

static void deinitFreetypeInfo(DBCLinuxFont* linuxFont) {
    if (linuxFont->ftface) {
        FT_Done_Face(linuxFont->ftface);
        linuxFont->ftface = NULL;
    }
}

static ErrorCode rasterize(DBCLinuxFont* linuxFont, DBCFontContext* nullable ctx) {
    ErrorCode code;
    FT_Error err = 0;

    if (linuxFont->base.rasterData) {
        return ERR_SUCCESS;
    }

    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : linuxFont->base.allocator;

    DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into this function")
    DBC_SCRATCH_PUSH();

    DBCFontSizeStrategy strat = ctx ? ctx->sizeStrategy : DBC_FONT_SIZE_DEFAULT;
    int32_t ppi = ctx && ctx->ppi != 0 ? ctx->ppi : 300;
    int32_t pixSize = ctx && ctx->fontPixelSize != 0 ? ctx->fontPixelSize : 16;
    int32_t pointSize = ctx && ctx->fontPointSize != 0 ? ctx->fontPointSize : 16 * 64;
    uint32_t maxAtlasWidth = ctx ? ctx->maxAtlasWidth : 0;
    uint32_t maxAtlasHeight = ctx ? ctx->maxAtlasHeight : 0;

    DBCFontRasterData* raster = NULL;
    DBCGlyphBounds* bounds = NULL;
    uint8_t* atlasMemory = NULL;

    if (!((raster = dbc_alloc(a, sizeof(*raster))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(raster, 0, sizeof(*raster));
    raster->alloc = a;

    size_t numGlyphs = linuxFont->ftface->num_glyphs;

    if (!((bounds = dbc_alloc(a, numGlyphs * sizeof(*bounds))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(bounds, 0, numGlyphs * sizeof(*bounds));
    raster->bounds = bounds;
    raster->charCount = numGlyphs;

    if (strat == DBC_FONT_SIZE_DEFAULT) {
        err = FT_Set_Char_Size(linuxFont->ftface, 0, 16 * 64, 0, ppi);
    }
    else if (strat == DBC_FONT_SIZE_PIXELS) {
        err = FT_Set_Pixel_Sizes(linuxFont->ftface, 0, pixSize);
    }
    else if (strat == DBC_FONT_SIZE_POINTS) {
        err = FT_Set_Char_Size(linuxFont->ftface, 0, pointSize, 0, ppi);
    }
    else {
        DBC_ERROR("Invalid font atlas sizing strategy");
        code = ERR_INVALID_STATE;
        goto end;
    }

    if (err) {
        static_assert(sizeof(err) == sizeof(int), "Wrong size err");
        DBC_ERROR("FT Error: {int}", err);
        code = ERR_LIBRARY_CALL_FAIL;
        goto end;
    }

    size_t atlasCharDim = (size_t)dbc_ceild(dbc_sqrtd(numGlyphs));

    size_t* rowHeights;
    if (!((rowHeights = dbc_alloc(dbc_scratchAllocator(), atlasCharDim * sizeof(size_t))))) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    size_t x = 0, y = 0;
    FT_ULong charcode;
    FT_UInt gindex;
    FT_GlyphSlot slot = linuxFont->ftface->glyph;
    size_t maxHeight = 0, maxWidth = 0;

    charcode = FT_Get_First_Char(linuxFont->ftface, &gindex);
    while(gindex != 0) {
        err = FT_Load_Glyph(linuxFont->ftface, gindex, FT_LOAD_DEFAULT);

        if (err) {
            DBC_WARN("Failed to load glyph {uint64_t} from font", (uint64_t)charcode);
            continue;
        }

        maxHeight = MAX(maxHeight, (size_t)slot->metrics.height >> 6);
        maxWidth = MAX(maxWidth, (size_t)slot->metrics.width >> 6);

        x++;
        if (x % atlasCharDim == 0) {
            rowHeights[y] = maxHeight;
            maxHeight = 0;
            x = 0;
            y++;
        }

        charcode = FT_Get_Next_Char(linuxFont->ftface, charcode, &gindex);
    }

    if (x > 0) {
        rowHeights[y] = maxHeight;
    }

    size_t atlasWidth = maxWidth * atlasCharDim;
    size_t atlasHeight = 0;
    for(size_t i = 0; i <= y; i++) { atlasHeight += rowHeights[i]; }

    if (maxAtlasWidth > 0 && atlasWidth > maxAtlasWidth) {
        code = ERR_INSUFFICIENT_SPACE;
        goto end;
    }

    if (maxAtlasHeight > 0 && atlasHeight > maxAtlasHeight) {
        code = ERR_INSUFFICIENT_SPACE;
        goto end;
    }


    size_t atlasBytes;

    if ((code = dbc_safeMulus(&atlasBytes, atlasWidth, atlasHeight))) { goto end; }

    if (!((atlasMemory = dbc_alloc(a, atlasBytes)))) {
        DBC_ERROR("Atlas requires {size_t} bytes ({bytes}), failed to allocate", atlasBytes, (uint64_t)atlasBytes);
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    DBC_VERBOSE("Font atlas info\n\tDim: {size_t} x {size_t}\n\tBytes: {bytes}\n\tGlyphs: {size_t}", atlasWidth, atlasHeight, (uint64_t)atlasBytes, numGlyphs);

    memset(atlasMemory, 0, atlasBytes);
    raster->width = atlasWidth;
    raster->height = atlasHeight;
    raster->data = atlasMemory;
    raster->channels = 1;

    x = 0, y = 0;
    size_t glyphIndex = 0;
    size_t xOff = 0, yOff = 0;

    charcode = FT_Get_First_Char(linuxFont->ftface, &gindex);
    while(gindex != 0) {
        err = FT_Load_Glyph(linuxFont->ftface, gindex, FT_LOAD_RENDER);
        if (err) { continue; }

        size_t thisGlyphWidth = slot->bitmap.width;
        size_t thisGlyphHeight = slot->bitmap.rows;

        for(size_t line = 0; line < thisGlyphHeight; line++) {
            size_t memOffset = xOff + ((yOff + line) * atlasWidth);

            uint8_t* writePoint = atlasMemory + memOffset;
            uint8_t* readPoint = slot->bitmap.buffer + (line * thisGlyphWidth);

            memcpy(writePoint, readPoint, thisGlyphWidth);
        }

        bounds[glyphIndex] = (DBCGlyphBounds){
            .fontID = gindex,
            .codepoint = charcode,
            .textureX = (float)xOff / (float)atlasWidth,
            .textureY = (float)yOff / (float)atlasHeight,
            .textureWidth = (float)thisGlyphWidth / (float)atlasWidth,
            .textureHeight = (float)thisGlyphHeight / (float)atlasHeight,
            .glyphWidth = (float)(slot->metrics.width >> 6),
            .glyphHeight = (float)(slot->metrics.height >> 6),
            .horBearingX = (float)(slot->metrics.horiBearingX >> 6),
            .horBearingY = (float)(slot->metrics.horiBearingY >> 6),
            .verBearingX = (float)(slot->metrics.vertBearingX >> 6),
            .verBearingY = (float)(slot->metrics.vertBearingY >> 6),
        };

        x++;
        xOff += maxWidth;
        glyphIndex++;
        if (x % atlasCharDim == 0) {
            yOff += rowHeights[y];
            xOff = 0;
            x = 0;
            y++;
        }

        charcode = FT_Get_Next_Char(linuxFont->ftface, charcode, &gindex);
    }

    raster->metrics.maxAscent = linuxFont->ftface->size->metrics.ascender >> 6;
    raster->metrics.maxDescent = linuxFont->ftface->size->metrics.descender >> 6;

    raster->metrics.linegap = (linuxFont->ftface->size->metrics.height >> 6);
        //((linuxFont->ftface->size->metrics.ascender >> 6) - (linuxFont->ftface->size->metrics.descender >> 6));

    FT_ULong defidx =  FT_Get_Char_Index(linuxFont->ftface, 0);
    if (defidx == 0) {
        raster->defaultChar = -1;
    }
    else {
        raster->defaultChar = defidx;
    }

end:
    DBC_SCRATCH_POP();
    if (code) {
        if (raster) { dbc_free(a, raster); }
        if (bounds) { dbc_free(a, bounds); }
        if (atlasMemory) { dbc_free(a, atlasMemory); }

        linuxFont->base.rasterData = NULL;
    }
    else {
        linuxFont->base.rasterData = raster;
    }

    return code;
}

#else
static ErrorCode loadFT() { return ERR_COMPILED_WITHOUT_SUPPORT; }
static ErrorCode initFreetypeInfoFromFile(DBCLinuxFont* linuxFont, strview realPath) { return ERR_COMPILED_WITHOUT_SUPPORT; }
static ErrorCode initFreetypeInfoFromMemory(DBCLinuxFont* linuxFont, const void* data, long len) { return ERR_COMPILED_WITHOUT_SUPPORT; }
static void deinitFreetypeInfo(DBCLinuxFont* linuxFont) { }
static ErrorCode rasterize(DBCLinuxFont* linuxFont, DBCFontContext* nullable ctx) {
    return ERR_COMPILED_WITHOUT_SUPPORT;
}
#endif

#if DBC_LIBRARY_HARFBUZZ_PRESENT

#if DBC_LIBRARY_FREETYPE_PRESENT
static ErrorCode initHarfbuzzInfoFromFreetype(DBCLinuxFont* linuxFont) {
    linuxFont->hbface = hb_ft_face_create(linuxFont->ftface, NULL);
    if (!linuxFont->hbface) { return ERR_LIBRARY_CALL_FAIL; }

    linuxFont->hbfont = hb_ft_font_create(linuxFont->ftface, NULL);
    if (!linuxFont->hbfont) {
        hb_face_destroy(linuxFont->hbface);
        return ERR_LIBRARY_CALL_FAIL;
    }

    return ERR_SUCCESS;
}
#endif

static ErrorCode initHarfbuzzInfoFromFile(DBCLinuxFont* linuxFont, const strbuf* realPath) {

    linuxFont->hbblob = hb_blob_create_from_file(realPath->data);
    if (linuxFont->hbblob == hb_blob_get_empty()) {
        linuxFont->hbblob = NULL;
        return ERR_LIBRARY_CALL_FAIL;
    }

    linuxFont->hbface = hb_face_create(linuxFont->hbblob, 0);
    linuxFont->hbfont = hb_font_create(linuxFont->hbface);

    return ERR_SUCCESS;
}

static ErrorCode initHarfbuzzInfoFromMemory(DBCLinuxFont* linuxFont, const void* data, size_t len) {
    if (!((linuxFont->hbblob = hb_blob_create(data, len, HB_MEMORY_MODE_DUPLICATE, NULL, NULL)))) {
        return ERR_LIBRARY_CALL_FAIL;
    }

    linuxFont->hbface = hb_face_create(linuxFont->hbblob, 0);
    linuxFont->hbfont = hb_font_create(linuxFont->hbface);

    return ERR_SUCCESS;
}

static void deinitHarfbuzzInfo(DBCLinuxFont* linuxFont) {
    if (linuxFont->hbfont) { hb_font_destroy(linuxFont->hbfont); linuxFont->hbfont = NULL; }
    if (linuxFont->hbface) { hb_face_destroy(linuxFont->hbface); linuxFont->hbface = NULL; }
    if (linuxFont->hbblob) { hb_blob_destroy(linuxFont->hbblob); linuxFont->hbblob = NULL; }
}


#else
static ErrorCode initHarfbuzzInfoFromFile(DBCLinuxFont* linuxFont, strview path) { return ERR_SOFT_FAIL; }
static ErrorCode initHarfbuzzInfoFromMemory(DBCLinuxFont* linuxFont, const void* data, size_t len) { return ERR_SOFT_FAIL; }

static void deinitHarfbuzzInfo(DBCLinuxFont* linuxFont) { }

#endif

#if DBC_LIBRARY_HARFBUZZ_PRESENT
static DBCOptShapedText shapeTextImpl(DBCLinuxFont* linuxFont, strview text, DBCFontContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;
    DBCGlyph* glyphs = NULL;
    uint32_t glyphCount = 0;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : linuxFont->base.allocator;

    DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into this function")

    DBCShapedText* shapedText = dbc_alloc(a, sizeof(DBCShapedText));
    if (!shapedText) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(shapedText, 0, sizeof(*shapedText));
    shapedText->alloc = a;

    hb_buffer_t* buffer = hb_buffer_create();
    hb_buffer_add_utf8(buffer, text.data, text.len, 0, text.len);

    hb_buffer_guess_segment_properties(buffer);

    hb_shape(linuxFont->hbfont, buffer, NULL, 0);

    hb_glyph_info_t* glyph_info = hb_buffer_get_glyph_infos(buffer, &glyphCount);
    hb_glyph_position_t* glyph_pos = hb_buffer_get_glyph_positions(buffer, &glyphCount);

    glyphs = dbc_alloc(a, glyphCount * sizeof(DBCGlyph));
    if (!glyphs) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    for(size_t i = 0; i < glyphCount; i++) {
        const hb_glyph_info_t* info = &glyph_info[i];
        const hb_glyph_position_t* pos = &glyph_pos[i];

        glyphs[i] = (DBCGlyph){
            .fontID = info->codepoint,
            .offsetX = pos->x_offset >> 6,
            .offsetY = pos->y_offset >> 6,
            .advanceX = pos->x_advance >> 6,
            .advanceY = pos->y_advance >> 6,
            .postShapingCodepoint = info->codepoint,
            .preShapingCodepoint = text.data[info->cluster],
            .cluster = info->cluster
        };
    }

end:
    hb_buffer_destroy(buffer);

    if (code == ERR_SUCCESS) {
        shapedText->count = glyphCount;
        shapedText->glyphs = glyphs;
    }
    else {
        if (glyphs) { dbc_free(a, glyphs); }
        if (shapedText) { dbc_free(a, shapedText); }
    }

    return (DBCOptShapedText){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .text = shapedText
    };
}
#elif DBC_LIBRARY_FREETYPE_PRESENT
static DBCOptShapedText shapeTextImpl(DBCLinuxFont* linuxFont, strview text, DBCFontContext* nullable ctx) {
    return (DBCOptShapedText){ .code = ERR_NOT_IMPLEMENTED }; // TODO: write a dirt simple freetype shaper
}
#else
static DBCOptShapedText shapeTextImpl(DBCLinuxFont* linuxFont, strview text, DBCFontContext* nullable ctx) {
    return (DBCOptShapedText){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
}
#endif



#if DBC_LIBRARY_FONTCONFIG_PRESENT

#else
ErrorCode __dbc_fontLocate(strbuf* pathOut, strview name, DBCFontStyleFlags style) {
    return ERR_NOT_IMPLEMENTED;
}
#endif


DBCOptTypeface dbc_typefaceLoad(DBCTypefaceInfo* infos, size_t infoCount, DBCFontContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    ErrorCode code = ERR_SUCCESS;

    DBCTypeface* typeface = dbc_alloc(a, sizeof(DBCTypeface));
    if (!typeface) { return (DBCOptTypeface){ .code = ERR_ALLOC_FAIL }; }

    memset(typeface, 0, sizeof(*typeface));

    typeface->fontCount = infoCount;

    typeface->fonts = dbc_alloc(a, infoCount * sizeof(*typeface->fonts));
    if (!typeface->fonts) { code = ERR_ALLOC_FAIL; goto end; }

    DBCFontContext fctx = {0};
    if (ctx) { fctx = *ctx; }

    for(size_t i = 0; i < infoCount; i++) {
        fctx.style = infos[i].style;

        DBCOptFont ofont;
        if (!((ofont = dbc_fontLoad(infos[i].path, &fctx))).valid) {
            goto end;
        }

        typeface->fonts[i] = ofont.font;
    }

end:
    if (code) {
        dbc_typefaceDestroy(typeface);
        typeface = NULL;
    }

    return (DBCOptTypeface){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .typeface = typeface
    };
}

void dbc_typefaceDestroy(DBCTypeface* typeface) {
    if (!typeface) { return; }

    for(size_t i = 0; i < typeface->fontCount; i++) {
        dbc_fontDestroy(typeface->fonts[i]);
    }

    dbc_free(typeface->allocator, typeface);
}

DBCOptFont dbc_fontLoad(strview path, DBCFontContext* nullable ctx) {
    ErrorCode code;

    bool requireHighQualityShaping = ctx ? ctx->requireHighQualityShaping : false;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into functions")

    if (!dbc_fileExists(path)) { return (DBCOptFont){ .code = ERR_FILE_NOT_FOUND }; }
    if ((code = loadFT())) { return (DBCOptFont){ .code = code }; }
    if ((code = dbc_libLoadHarfbuzz())) {
        if (requireHighQualityShaping) {
            return (DBCOptFont){ .code = code };
        }
    }

    DBCLinuxFont* linuxFont = dbc_alloc(a, sizeof(DBCLinuxFont));
    if (!linuxFont) { code = ERR_ALLOC_FAIL; goto end; }

    memset(linuxFont, 0, sizeof(*linuxFont));

    linuxFont->base.allocator = a;
    if ((code = initFreetypeInfoFromFile(linuxFont, path))) { goto end; }

    #if DBC_LIBRARY_FREETYPE_PRESENT && DBC_LIBRARY_HARFBUZZ_PRESENT
    code = initHarfbuzzInfoFromFreetype(linuxFont);
    #elif DBC_LIBRARY_HARFBUZZ_PRESENT
    code = initHarfbuzzInfoFromFile(linuxFont, path);
    #endif

    if (!dbc_success(code)) { goto end; }
end:
    DBC_SCRATCH_POP();
    if (!dbc_success(code)) {
        dbc_fontDestroy((DBCFont*)linuxFont);
        return (DBCOptFont){ .code = code};
    }

    return (DBCOptFont){
        .valid = dbc_success(code),
        .code = dbc_success(code) ? ERR_SUCCESS : code,
        .font = (DBCFont*)linuxFont
    };
}

DBCOptFont dbc_fontCreate(void* file, size_t dataLen, DBCFontContext* nullable ctx) {
    ErrorCode code;


    bool requireHighQualityShaping = ctx ? ctx->requireHighQualityShaping : false;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    DBC_ASSERT(dbc_notScratch(a), "It is illegal to pass the scratch allocator into functions")

    if (dataLen > LONG_MAX) {
        return (DBCOptFont){ .code = ERR_NUMERIC_OVERFLOW };
    }

    if ((code = loadFT())) { return (DBCOptFont){ .code = code }; }
    if ((code = dbc_libLoadHarfbuzz())) {
        if (requireHighQualityShaping) {
            return (DBCOptFont){ .code = code };
        }
    }

    DBCLinuxFont* linuxFont = dbc_alloc(a, sizeof(DBCLinuxFont));
    if (!linuxFont) { code = ERR_ALLOC_FAIL; goto end; }

    memset(linuxFont, 0, sizeof(*linuxFont));

    linuxFont->base.allocator = a;
    if ((code = initFreetypeInfoFromMemory(linuxFont, file, dataLen))) { goto end; }

    #if DBC_LIBRARY_FREETYPE_PRESENT && DBC_LIBRARY_HARFBUZZ_PRESENT
    code = initHarfbuzzInfoFromFreetype(linuxFont);
    #elif DBC_LIBRARY_HARFBUZZ_PRESENT
    code = initHarfbuzzInfoFromMemory(linuxFont, file, dataLen);
    #endif

    if (!dbc_success(code)) { goto end; }
end:
    if (!dbc_success(code)) {
        dbc_fontDestroy((DBCFont*)linuxFont);
        return (DBCOptFont){ .code = code};
    }

    return (DBCOptFont){
        .valid = dbc_success(code),
        .code = dbc_success(code) ? ERR_SUCCESS : code,
        .font = (DBCFont*)linuxFont
    };
}

void dbc_fontDestroy(DBCFont* font) {
    DBCLinuxFont* f = (DBCLinuxFont*)font;

    if (!f) {
        return;
    }

    dbc_fontDestroyRasterData(font);

    deinitFreetypeInfo(f);
    deinitHarfbuzzInfo(f);

    dbc_free(f->base.allocator, f);
}

ErrorCode dbc_fontRasterize(DBCFont* font, DBCFontContext* nullable ctx) {
    return rasterize((DBCLinuxFont*)font, ctx);
}

void dbc_fontDestroyRasterTexture(DBCFont* font) {
    if (font && font->rasterData) {
        DBCFontRasterData* rasterData = (DBCFontRasterData*)font->rasterData;

        dbc_free(rasterData->alloc, rasterData->data);
        rasterData->data = NULL;
        rasterData->width = 0;
        rasterData->height = 0;
        rasterData->channels = 0;
        rasterData->charSize = 0;
    }
}

void dbc_fontDestroyRasterData(DBCFont* font) {
    if (!font || !font->rasterData) { return; }

    DBCFontRasterData* rasterData = (DBCFontRasterData*)font->rasterData;
    DBCAllocator* a = rasterData->alloc;

    dbc_fontDestroyRasterTexture(font);
    dbc_free(a, font->rasterData->bounds);

    dbc_free(a, font->rasterData);
    font->rasterData = NULL;
}

const DBCGlyphBounds* dbc_fontLookup(const DBCFont* font, const DBCGlyph* glyph) {
    PARAM_CHECK(font && glyph, return NULL; )

    if (!font->rasterData) { return NULL; }
    DBCFontRasterData* rasterData = (DBCFontRasterData*)font->rasterData;

    for(size_t i = 0; i < rasterData->charCount; i++) {
        if (rasterData->bounds[i].fontID == glyph->fontID) {
            return &rasterData->bounds[i];
        }
    }

    return rasterData->defaultChar >= 0 ? &rasterData->bounds[rasterData->defaultChar] : NULL;
}

DBCOptShapedText dbc_fontShapeText(DBCFont* font, strview text, DBCFontContext* nullable ctx) {
    DBCLinuxFont* lfont = (DBCLinuxFont*)font;
    return shapeTextImpl(lfont, text, ctx);
}

void dbc_fontDestroyShapedText(DBCShapedText* shapedText) {
    if (!shapedText || !shapedText->alloc) { return; }
    DBCAllocator* a = shapedText->alloc;

    dbc_free(a, shapedText->glyphs);

    memset(shapedText, 0, sizeof(*shapedText));
    dbc_free(a, shapedText);
}


ErrorCode dbc_fontLocate(strbuf* pathOut, strview name, DBCFontStyleFlags style) {
    return __dbc_fontLocate(pathOut, name, style);
}


ErrorCode __dbc_fontConstruct() {
    // Discard this value, BUT
    // it's not thread safe on the first call,
    // so call it in our setup so that later calls are threadsafe

    #if DBC_LIBRARY_HARFBUZZ_PRESENT
    hb_language_get_default();
    #endif

    return ERR_SUCCESS;
}

ErrorCode __dbc_fontDeconstruct() {
#if DBC_LIBRARY_FREETYPE_PRESENT
    if (ftlib) {
        FT_Done_FreeType(ftlib);
        ftlib = NULL;
    }
#endif

    dbc_libUnloadFreeType();
    dbc_libUnloadHarfbuzz();

    return ERR_SUCCESS;
}





typedef struct DBCLayoutState {
    // Per line metrics
    float cursorX, cursorY;
    float lineHeight;
    float lineWidth;

    float lineMaxAscent;
    float lineMaxDescent;

    // per text metrics
    float maxLineWidth;

    size_t i;
    size_t quadPos;

    DBCFont* font;
    DBCShapedText* shapedText;
    DBCTextLayoutContext* ctx;
} DBCLayoutState;

static bool dbc_textGlyphIsSpace(const DBCGlyph* glyph) {
    return glyph->preShapingCodepoint == ' '; // TODO: include unicode spaces
}

static ErrorCode dbc_textLayoutBreakline(DBCLayoutState* state) {
    state->cursorX = 0.0f;

    DBCFontRasterData* rasterData = state->font->rasterData;
    if (!rasterData) {
        return ERR_INVALID_STATE;
    }

    switch (state->ctx->linespacingMode) {
        case DBC_LINESPACING_UNIFORM:
            state->cursorY += state->ctx->linePadding;
            break;
        case DBC_LINESPACING_ACTUAL_REQUIRED:
            state->cursorY += state->lineHeight + state->ctx->linePadding;
            break;
        case DBC_LINESPACING_LINEGAP:
            state->cursorY += rasterData->metrics.linegap + state->ctx->linePadding;
            break;
        case DBC_LINESPACING_ADJUSTED_LINEGAP:
            state->cursorY +=
                rasterData->metrics.maxAscent +
                rasterData->metrics.maxDescent < 0 ? -rasterData->metrics.maxDescent : rasterData->metrics.maxDescent +
                rasterData->metrics.linegap +
                state->ctx->linePadding;
            break;
        case DBC_LINESPACING_HYPOTHETICAL_MAX:
            state->cursorY +=
                rasterData->metrics.maxAscent +
                rasterData->metrics.maxDescent < 0 ? -rasterData->metrics.maxDescent : rasterData->metrics.maxDescent +
                rasterData->metrics.tallest +
                state->ctx->linePadding;
            break;
        default:
            return ERR_UNHANDLED_CASE;
    }

    state->lineHeight = 0.0f;
    state->lineWidth = 0.0f;
    state->lineMaxAscent = 0.0f;
    state->lineMaxDescent = 0.0f;
    return ERR_SUCCESS;
}

static bool dbc_shouldLineBreak(DBCLayoutState* state) {
    const DBCGlyph* glyph = &state->shapedText->glyphs[state->i];
    const DBCGlyphBounds* bounds = dbc_fontLookup(state->font, glyph);

    bool caresAboutNewlines = state->ctx->linebreakMode != DBC_LINEBREAK_OFF;

    bool flags1[] = {
        state->ctx->maxLineWidth > 0.0f,
        state->ctx->linebreakMode == DBC_LINEBREAK_GLYPH_BOUNDARY,
        state->cursorX + bounds->glyphWidth > state->ctx->maxLineWidth
    };

    if (dbc_allBool(flags1)) {
        return true;
    }

    bool flags2[] = {
        state->ctx->maxLineWidth > 0.0f,
        state->ctx->linebreakMode == DBC_LINEBREAK_WORD_BOUNDARY,
        state->cursorX + bounds->glyphWidth > state->ctx->maxLineWidth,
        dbc_textGlyphIsSpace(glyph)
    };

    if (dbc_allBool(flags2)) {
        return true;
    }

    return caresAboutNewlines && glyph->preShapingCodepoint == '\n';
}

DBCOptLayoutText dbc_textLayout(DBCShapedText* shapedText, DBCFont* font, DBCTextLayoutContext* ctx) {
    PARAM_CHECK(shapedText && font && ctx, return (DBCOptLayoutText){ .code = ERR_ILLEGAL_PARAMS }; )
    ErrorCode code = ERR_SUCCESS;

    DBCAllocator* a = ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    DBCLayoutText* layout = dbc_alloc(a, sizeof(DBCLayoutText));
    if (!layout) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(layout, 0, sizeof(*layout));
    layout->allocator = a;
    layout->font = font;
    layout->shapedText = shapedText;


    layout->quads = dbc_alloc(a, shapedText->count * sizeof(DBCTextQuad));
    if (!layout->quads) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    DBCLayoutState state = {
        .shapedText = shapedText,
        .font = font,
        .ctx = ctx,
    };

    for (; state.i < shapedText->count; state.i++) {
        const DBCGlyph* glyph = &shapedText->glyphs[state.i];
        const DBCGlyphBounds* bounds = dbc_fontLookup(font, glyph);

        if (!bounds) {
            DBC_WARN("Can't layout glyph, not in font: {uin32_t}", glyph->postShapingCodepoint);
            continue;
        }

        if (dbc_shouldLineBreak(&state)) {
            try(dbc_textLayoutBreakline(&state)) {
                goto end;
            }

            continue;
        }

        DBCTextQuad* quad = &layout->quads[state.quadPos++];

        quad->pos[0] = state.cursorX + glyph->offsetX;
        quad->pos[1] = state.cursorY + (font->rasterData->metrics.maxAscent - bounds->horBearingY);
        quad->pos[2] = bounds->glyphWidth;
        quad->pos[3] = bounds->glyphHeight;

        quad->tex[0] = bounds->textureX;
        quad->tex[1] = bounds->textureY;
        quad->tex[2] = bounds->textureWidth;
        quad->tex[3] = bounds->textureHeight;

        quad->color[0] = ctx->baseColor[0];
        quad->color[1] = ctx->baseColor[1];
        quad->color[2] = ctx->baseColor[2];
        quad->color[3] = ctx->baseColor[3];

        switch (ctx->horizontalPackMode) {
            case DBC_HORIZONTAL_PACK_DEFAULT:
                state.cursorX += glyph->advanceX;
                break;
            case DBC_HORIZONTAL_PACK_TIGHTER:
                state.cursorX += bounds->glyphWidth;
                break;
        }

        state.maxLineWidth = MAX(state.maxLineWidth, state.cursorX);
        state.lineHeight = MAX(state.lineHeight,
            (font->rasterData->metrics.maxAscent - bounds->horBearingY) + ascent(bounds) + descent(bounds)
        );
    }


    layout->quadCount = state.quadPos;

    layout->boundingBox[0] = 0.0f;
    layout->boundingBox[1] = 0.0f;
    layout->boundingBox[2] = state.maxLineWidth;
    layout->boundingBox[3] = state.cursorY + state.lineHeight;

    layout->baseline[0] = 0.0f;
    layout->baseline[1] = font->rasterData->metrics.maxAscent;
    layout->baseline[2] = state.maxLineWidth;
    layout->baseline[3] = 5.0f; // Arbitrary number, can be overridden by consumer

end:
    if (code) {
        if (layout) {
            if (layout->quads) {
                dbc_free(a, layout->quads);
            }

            dbc_free(a, layout);
            layout = NULL;
        }

    }

    return (DBCOptLayoutText){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .value = layout
    };
}


void dbc_textLayoutDestroy(DBCLayoutText* layoutText) {
    if (!layoutText || !layoutText->allocator) { return; }

    DBCAllocator* a = layoutText->allocator;
    dbc_free(a, layoutText->quads);
    memset(layoutText, 0, sizeof(*layoutText));

    dbc_free(a, layoutText);
}


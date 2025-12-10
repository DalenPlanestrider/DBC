#ifndef DBC_FONT_H
#define DBC_FONT_H

#include "dbc/core/string.h"
#include "dbc/math/linalg.h"

typedef enum DBCFontStyleFlags {
    DBC_FONTSTYLE_NONE = 0,
    DBC_FONTSTYLE_STANDARD = 0x01,
    DBC_FONTSTYLE_BOLD = 0x02,
    DBC_FONTSTYLE_ITALIC = 0x04,
    DBC_FONTSTYLE_LIGHT = 0x08,
    DBC_FONTSTYLE_EXTRALIGHT = 0x10,
    DBC_FONTSTYLE_EXTRABOLD = 0x20,
    DBC_FONTSTYLE_SEMIBOLD = 0x40,
    DBC_FONTSTYLE_HEAVY = 0x80,
} DBCFontStyleFlags;

struct DBCFont;
typedef struct DBCFont DBCFont;

struct DBCGlyphBounds;
typedef struct DBCGlyphBounds DBCGlyphBounds;

struct DBCGlyph;
typedef struct DBCGlyph DBCGlyph;

struct DBCFontRasterData;
typedef struct DBCFontRasterData DBCFontRasterData;

typedef struct DBCTypeface {
    DBCAllocator* allocator;
    DBCFont** fonts;
    uint32_t fontCount;
} DBCTypeface;

struct DBCFontRasterData {
    DBCAllocator* alloc;
    DBCFont* font;

    void* data;
    size_t width, height;
    uint8_t channels;
    uint32_t charSize;

    DBCGlyphBounds* bounds;
    size_t charCount;
    ssize_t defaultChar;

    struct {
        float linegap;
        float maxAscent;
        float maxDescent;
        float tallest;
    } metrics;
};

struct DBCFont {
    DBCAllocator* allocator;
    DBCFontStyleFlags style;
    DBCFontRasterData* rasterData;
    /* base type, extended by implementation */
};

struct DBCGlyph {
    uint32_t fontID;
    int32_t offsetX, offsetY;
    int32_t advanceX, advanceY;
    uint32_t cluster;
    DBCCodepoint postShapingCodepoint;
    DBCCodepoint preShapingCodepoint;
    ssize_t boundsIndex;
};

struct DBCGlyphBounds {
    uint32_t fontID;
    DBCCodepoint codepoint;
    float textureX, textureY;
    float textureWidth, textureHeight;
    float glyphWidth, glyphHeight;
    float horBearingX, horBearingY;
    float verBearingX, verBearingY;
};


typedef struct DBCShapedText {
    DBCAllocator* alloc;
    DBCGlyph* glyphs;
    size_t count;
} DBCShapedText;


DBC_OPTDECL(Font,
    DBCFont* font;
);

DBC_OPTDECL(ShapedText,
    DBCShapedText* text;
);

DBC_OPTDECL(Typeface,
    DBCTypeface* typeface;
);

typedef struct DBCTypefaceInfo {
    strview path;
    DBCFontStyleFlags style;
} DBCTypefaceInfo;

typedef enum DBCFontSizeStrategy {
    DBC_FONT_SIZE_DEFAULT,
    DBC_FONT_SIZE_POINTS,
    DBC_FONT_SIZE_PIXELS
} DBCFontSizeStrategy;

typedef struct DBCFontContext {
    // ## General Settings ##

    // More complicated than usual! If not provided on fonts/faces, it defaults to dbc_globalAllocator,
    // but if not provided on raster maps or shaped text, it uses the font's allocator!
    DBCAllocator* allocator;
    DBCFontStyleFlags style;
    bool requireHighQualityShaping;     // Default: false

    // ## Rasterization Settings ##

    // Set limits to fail early if the atlas exceeds a certain size. 0 to disable. Default: 0
    uint32_t maxAtlasWidth, maxAtlasHeight;
    DBCFontSizeStrategy sizeStrategy;
    int32_t fontPointSize;          // Default: 16 * 64
    int32_t ppi;                    // Default: 300
    int32_t fontPixelSize;          // Default: 16

    // ## Shaping Settings ##

    // Enable usage of ligatures that aren't required by the language (such as <- to U+2190)
    bool useOptionalLigatures;
} DBCFontContext;


ErrorCode dbc_fontLocate(strbuf* pathOut, strview name, DBCFontStyleFlags style);


/** Load a collection of fonts as a typeface
*
* @param infos An array of font files and associated info on how to tag them
* @param infoCount How many infos are provided
* @param ctx (optional) Configuration on how to load the typeface/files
*/
DBCOptTypeface dbc_typefaceLoad(DBCTypefaceInfo* infos, size_t infoCount, DBCFontContext* nullable ctx);

/** Destroy a typeface */
void dbc_typefaceDestroy(DBCTypeface* typeface);

/** Load a single font face from a file
 * @param path The path to the file to load
 * @param ctx (optional) Configuration on how to load the file
 */
DBCOptFont dbc_fontLoad(strview path, DBCFontContext* nullable ctx);

/** Create a single font face from a file in memory
 * @param file Pointer to the file's data
 * @param dataLen How long the file's data is
 * @param ctx (optional) Configuration on how to interpret the file
 */
DBCOptFont dbc_fontCreate(void* file, size_t dataLen, DBCFontContext* nullable ctx);

/** Destroy a font */
void dbc_fontDestroy(DBCFont* font);

/** Rasterize a font to a bitmap texture, and compute the extents
 * of each glyph in the bitmap
 * @param font The font to rasterize
 * @param ctx (optional) Configuration on how to rasterize the font
*/
ErrorCode dbc_fontRasterize(DBCFont* font, DBCFontContext* nullable ctx);

/** Destroy the raster data's texture, but leave the metrics and glyph bounds intact */
void dbc_fontDestroyRasterTexture(DBCFont* font);

/** Destroy all raster data for a font */
void dbc_fontDestroyRasterData(DBCFont* font);


/** Look up a character in a raster font's bounds list
 * @param font The font to searcdh
 * @param glyph The glyph to find
 * @return The found bound, OR the default char if not found and the font has a default char, OR NULL
*/
const DBCGlyphBounds* dbc_fontLookup(const DBCFont* font, const DBCGlyph* glyph);

/** Shape a piece of text, transforming it into a list of draw commands
 * @param font The font to use for shaping
 * @param text The text to shape
 * @param ctx (optional) Configuration on how to shape the text
 */
DBCOptShapedText dbc_fontShapeText(DBCFont* font, strview text, DBCFontContext* nullable ctx);

/** Destroy some shaped text */
void dbc_fontDestroyShapedText(DBCShapedText* shapedText);









typedef enum DBCLinebreakMode {
    DBC_LINEBREAK_NL_ONLY,          // Only break when seeing \n characters
    DBC_LINEBREAK_OFF,              // Do not line break
    DBC_LINEBREAK_GLYPH_BOUNDARY,   // Break on \n and when a line is too long (ignoring words)
    DBC_LINEBREAK_WORD_BOUNDARY,    // Break on \n and when a line is too long (only on spaces)
} DBCLinebreakMode;

typedef enum DBCLinespacingMode {
    DBC_LINESPACING_ADJUSTED_LINEGAP,   // Use the formula ascent - descent + linegap + padding
    DBC_LINESPACING_UNIFORM,            // Just use the padding value
    DBC_LINESPACING_LINEGAP,            // Use the font's suggested linegap + padding
    DBC_LINESPACING_ACTUAL_REQUIRED,    // Use the space of the preceding line + padding
    DBC_LINESPACING_HYPOTHETICAL_MAX    // Compute the highest possible line with the font + paddin
} DBCLinespacingMode;

typedef enum DBCHorizontalPackMode {
    DBC_HORIZONTAL_PACK_DEFAULT,    // Uses the letter's advance
    DBC_HORIZONTAL_PACK_TIGHTER,    // Uses the actual bounding box
} DBCHorizontalPackMode;

typedef struct DBCTextLayoutContext {
    DBCAllocator* allocator;                    // Default: dbc_globalAllocator
    DBCLinebreakMode linebreakMode;             // Default: NL_ONLY
    DBCLinespacingMode linespacingMode;         // Default: ADJUSTED_LINEGAP
    DBCHorizontalPackMode horizontalPackMode;   // Default: PACK_DEFAULT
    float linePadding;                          // Default: 0 (disabled)
    float maxLineWidth;                         // Default: 0 (disabled)
    vec4 baseColor;                             // Not defaultable! You _must_ set the color
} DBCTextLayoutContext;

typedef struct DBCTextQuad {
    vec4 pos; // x, y, w, h
    vec4 tex; // x, y, w, h
    vec4 color; // r, g, b, a
} DBCTextQuad;

typedef struct DBCLayoutText {
    DBCAllocator* allocator;
    DBCTextQuad* quads;
    size_t quadCount;
    vec4 boundingBox;
    vec4 baseline;

    // Non-owning pointers
    DBCShapedText* shapedText;
    DBCFont* font;
} DBCLayoutText;


DBC_OPTDECL(LayoutText,
    DBCLayoutText* value;
);

DBCOptLayoutText dbc_textLayout(DBCShapedText* shapedText, DBCFont* font, DBCTextLayoutContext* ctx);
void dbc_textLayoutDestroy(DBCLayoutText* layoutText);




#endif //DBC_FONT_H

#ifndef DBC_LIB_HARFBUZZ_H
#define DBC_LIB_HARFBUZZ_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_HARFBUZZ_PRESENT
//block main
#include <harfbuzz/hb.h>

#if !DBC_LIBRARY_HARFBUZZ_STATIC
typedef hb_blob_t* (*PFN_hb_blob_create)(const char* data, unsigned int length, hb_memory_mode_t mode, void* user_data, hb_destroy_func_t destroy);
typedef hb_buffer_t* (*PFN_hb_buffer_create)();
typedef void (*PFN_hb_buffer_destroy)(hb_buffer_t* buffer);
typedef void (*PFN_hb_buffer_add_utf8)(hb_buffer_t* buffer, const char* text, int text_length, unsigned int item_offset, int item_length);
typedef void (*PFN_hb_buffer_set_replacement_codepoint)(hb_buffer_t* buffer, hb_codepoint_t replacement);
typedef void (*PFN_hb_buffer_set_direction)(hb_buffer_t* buffer, hb_direction_t direction);
typedef void (*PFN_hb_buffer_set_script)(hb_buffer_t* buffer, hb_script_t script);
typedef void (*PFN_hb_buffer_set_language)(hb_buffer_t* buffer, hb_language_t language);
typedef void (*PFN_hb_buffer_guess_segment_properties)(hb_buffer_t* buffer);
typedef hb_blob_t* (*PFN_hb_blob_create_from_file)(const char* file_name);
typedef hb_blob_t* (*PFN_hb_blob_get_empty)();
typedef hb_language_t (*PFN_hb_language_get_default)();
typedef hb_face_t* (*PFN_hb_face_create)(hb_blob_t* blob, unsigned int index);
typedef void (*PFN_hb_face_destroy)(hb_face_t* face);
typedef hb_font_t* (*PFN_hb_font_create)(hb_face_t* face);
typedef void (*PFN_hb_font_destroy)(hb_font_t* font);
typedef hb_glyph_info_t* (*PFN_hb_buffer_get_glyph_infos)(hb_buffer_t* buffer, unsigned int* length);
typedef hb_glyph_position_t* (*PFN_hb_buffer_get_glyph_positions)(hb_buffer_t* buffer, unsigned int* length);
typedef void (*PFN_hb_blob_destroy)(hb_blob_t* blob);
typedef void (*PFN_hb_shape)(hb_font_t* font, hb_buffer_t* buffer, const hb_feature_t* features, unsigned int num_features);
typedef void (*PFN_hb_buffer_set_flags)(hb_buffer_t* buffer, hb_buffer_flags_t flags);

extern PFN_hb_blob_create __dbc_hb_blob_create;
extern PFN_hb_buffer_create __dbc_hb_buffer_create;
extern PFN_hb_buffer_destroy __dbc_hb_buffer_destroy;
extern PFN_hb_buffer_add_utf8 __dbc_hb_buffer_add_utf8;
extern PFN_hb_buffer_set_replacement_codepoint __dbc_hb_buffer_set_replacement_codepoint;
extern PFN_hb_buffer_set_direction __dbc_hb_buffer_set_direction;
extern PFN_hb_buffer_set_script __dbc_hb_buffer_set_script;
extern PFN_hb_buffer_set_language __dbc_hb_buffer_set_language;
extern PFN_hb_buffer_guess_segment_properties __dbc_hb_buffer_guess_segment_properties;
extern PFN_hb_blob_create_from_file __dbc_hb_blob_create_from_file;
extern PFN_hb_blob_get_empty __dbc_hb_blob_get_empty;
extern PFN_hb_language_get_default __dbc_hb_language_get_default;
extern PFN_hb_face_create __dbc_hb_face_create;
extern PFN_hb_face_destroy __dbc_hb_face_destroy;
extern PFN_hb_font_create __dbc_hb_font_create;
extern PFN_hb_font_destroy __dbc_hb_font_destroy;
extern PFN_hb_buffer_get_glyph_infos __dbc_hb_buffer_get_glyph_infos;
extern PFN_hb_buffer_get_glyph_positions __dbc_hb_buffer_get_glyph_positions;
extern PFN_hb_blob_destroy __dbc_hb_blob_destroy;
extern PFN_hb_shape __dbc_hb_shape;
extern PFN_hb_buffer_set_flags __dbc_hb_buffer_set_flags;

#define hb_blob_create(data, length, mode, user_data, destroy) __dbc_hb_blob_create(data, length, mode, user_data, destroy)
#define hb_buffer_create() __dbc_hb_buffer_create()
#define hb_buffer_destroy(buffer) __dbc_hb_buffer_destroy(buffer)
#define hb_buffer_add_utf8(buffer, text, text_length, item_offset, item_length) __dbc_hb_buffer_add_utf8(buffer, text, text_length, item_offset, item_length)
#define hb_buffer_set_replacement_codepoint(buffer, replacement) __dbc_hb_buffer_set_replacement_codepoint(buffer, replacement)
#define hb_buffer_set_direction(buffer, direction) __dbc_hb_buffer_set_direction(buffer, direction)
#define hb_buffer_set_script(buffer, script) __dbc_hb_buffer_set_script(buffer, script)
#define hb_buffer_set_language(buffer, language) __dbc_hb_buffer_set_language(buffer, language)
#define hb_buffer_guess_segment_properties(buffer) __dbc_hb_buffer_guess_segment_properties(buffer)
#define hb_blob_create_from_file(file_name) __dbc_hb_blob_create_from_file(file_name)
#define hb_blob_get_empty() __dbc_hb_blob_get_empty()
#define hb_language_get_default() __dbc_hb_language_get_default()
#define hb_face_create(blob, index) __dbc_hb_face_create(blob, index)
#define hb_face_destroy(face) __dbc_hb_face_destroy(face)
#define hb_font_create(face) __dbc_hb_font_create(face)
#define hb_font_destroy(font) __dbc_hb_font_destroy(font)
#define hb_buffer_get_glyph_infos(buffer, length) __dbc_hb_buffer_get_glyph_infos(buffer, length)
#define hb_buffer_get_glyph_positions(buffer, length) __dbc_hb_buffer_get_glyph_positions(buffer, length)
#define hb_blob_destroy(blob) __dbc_hb_blob_destroy(blob)
#define hb_shape(font, buffer, features, num_features) __dbc_hb_shape(font, buffer, features, num_features)
#define hb_buffer_set_flags(buffer, flags) __dbc_hb_buffer_set_flags(buffer, flags)

#endif //DBC_LIBRARY_HARFBUZZ_STATIC
//end block main

//block freetype
#include <harfbuzz/hb-ft.h>

#if !DBC_LIBRARY_HARFBUZZ_STATIC
typedef hb_face_t* (*PFN_hb_ft_face_create)(FT_Face ft_face, hb_destroy_func_t destroy);
typedef hb_font_t* (*PFN_hb_ft_font_create)(FT_Face ft_face, hb_destroy_func_t destroy);

extern PFN_hb_ft_face_create __dbc_hb_ft_face_create;
extern PFN_hb_ft_font_create __dbc_hb_ft_font_create;

#define hb_ft_face_create(ft_face, destroy) __dbc_hb_ft_face_create(ft_face, destroy)
#define hb_ft_font_create(ft_face, destroy) __dbc_hb_ft_font_create(ft_face, destroy)

#endif //DBC_LIBRARY_HARFBUZZ_STATIC
//end block freetype

#endif //DBC_LIBRARY_HARFBUZZ_PRESENT

ErrorCode dbc_libLoadHarfbuzz(void);
void dbc_libUnloadHarfbuzz(void);
bool dbc_libIsLoadedHarfbuzz(void);
bool dbc_libIsAvailableHarfbuzz(void);
DBCLibrary* dbc_libGetRawHarfbuzz(void);

#endif //DBC_LIBRARY_HARFBUZZ_H
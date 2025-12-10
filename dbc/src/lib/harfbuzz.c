#include "dbc/lib/harfbuzz.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_HARFBUZZ_STATIC

ErrorCode dbc_libLoadHarfbuzz(void) { return ERR_SUCCESS; }
void dbc_libUnloadHarfbuzz(void) { /* NO OP */ }
bool dbc_libIsLoadedHarfbuzz(void) { return true; }
bool dbc_libIsAvailableHarfbuzz(void) { return true; }

#elif DBC_LIBRARY_HARFBUZZ_PRESENT

static DBCLibrary libHarfbuzz;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libHarfbuzz, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_hb_blob_create __dbc_hb_blob_create = NULL;
PFN_hb_buffer_create __dbc_hb_buffer_create = NULL;
PFN_hb_buffer_destroy __dbc_hb_buffer_destroy = NULL;
PFN_hb_buffer_add_utf8 __dbc_hb_buffer_add_utf8 = NULL;
PFN_hb_buffer_set_replacement_codepoint __dbc_hb_buffer_set_replacement_codepoint = NULL;
PFN_hb_buffer_set_direction __dbc_hb_buffer_set_direction = NULL;
PFN_hb_buffer_set_script __dbc_hb_buffer_set_script = NULL;
PFN_hb_buffer_set_language __dbc_hb_buffer_set_language = NULL;
PFN_hb_buffer_guess_segment_properties __dbc_hb_buffer_guess_segment_properties = NULL;
PFN_hb_blob_create_from_file __dbc_hb_blob_create_from_file = NULL;
PFN_hb_blob_get_empty __dbc_hb_blob_get_empty = NULL;
PFN_hb_language_get_default __dbc_hb_language_get_default = NULL;
PFN_hb_face_create __dbc_hb_face_create = NULL;
PFN_hb_face_destroy __dbc_hb_face_destroy = NULL;
PFN_hb_font_create __dbc_hb_font_create = NULL;
PFN_hb_font_destroy __dbc_hb_font_destroy = NULL;
PFN_hb_buffer_get_glyph_infos __dbc_hb_buffer_get_glyph_infos = NULL;
PFN_hb_buffer_get_glyph_positions __dbc_hb_buffer_get_glyph_positions = NULL;
PFN_hb_blob_destroy __dbc_hb_blob_destroy = NULL;
PFN_hb_shape __dbc_hb_shape = NULL;
PFN_hb_buffer_set_flags __dbc_hb_buffer_set_flags = NULL;
PFN_hb_ft_face_create __dbc_hb_ft_face_create = NULL;
PFN_hb_ft_font_create __dbc_hb_ft_font_create = NULL;


static ErrorCode loadBlockmain(void) {
    ErrorCode code = ERR_SUCCESS;
    load(hb_blob_create, "hb_blob_create")
    load(hb_buffer_create, "hb_buffer_create")
    load(hb_buffer_destroy, "hb_buffer_destroy")
    load(hb_buffer_add_utf8, "hb_buffer_add_utf8")
    load(hb_buffer_set_replacement_codepoint, "hb_buffer_set_replacement_codepoint")
    load(hb_buffer_set_direction, "hb_buffer_set_direction")
    load(hb_buffer_set_script, "hb_buffer_set_script")
    load(hb_buffer_set_language, "hb_buffer_set_language")
    load(hb_buffer_guess_segment_properties, "hb_buffer_guess_segment_properties")
    load(hb_blob_create_from_file, "hb_blob_create_from_file")
    load(hb_blob_get_empty, "hb_blob_get_empty")
    load(hb_language_get_default, "hb_language_get_default")
    load(hb_face_create, "hb_face_create")
    load(hb_face_destroy, "hb_face_destroy")
    load(hb_font_create, "hb_font_create")
    load(hb_font_destroy, "hb_font_destroy")
    load(hb_buffer_get_glyph_infos, "hb_buffer_get_glyph_infos")
    load(hb_buffer_get_glyph_positions, "hb_buffer_get_glyph_positions")
    load(hb_blob_destroy, "hb_blob_destroy")
    load(hb_shape, "hb_shape")
    load(hb_buffer_set_flags, "hb_buffer_set_flags")

fail:
    return code;
}

static ErrorCode loadBlockfreetype(void) {
    ErrorCode code = ERR_SUCCESS;
    load(hb_ft_face_create, "hb_ft_face_create")
    load(hb_ft_font_create, "hb_ft_font_create")

fail:
    return code;
}

ErrorCode dbc_libLoadHarfbuzz(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libharfbuzz.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libHarfbuzz)) {
        goto end;
    }

    try(loadBlockmain()) { goto end; }
    try(loadBlockfreetype()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Harfbuzz failed to load: {code}", code);
        dbc_libraryClose(libHarfbuzz);
        libHarfbuzz = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadHarfbuzz(void) {
    if (isLoaded) {
        dbc_libraryClose(libHarfbuzz);
        isLoaded = false;
        libHarfbuzz = NULL;
    }
}

bool dbc_libIsLoadedHarfbuzz(void) { return isLoaded; }

bool dbc_libIsAvailableHarfbuzz(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libharfbuzz.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadHarfbuzz(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadHarfbuzz(void) { /* NO OP */ }
bool dbc_libIsLoadedHarfbuzz(void) { return false; }
bool dbc_libIsAvailableHarfbuzz(void) { return false; }

#endif
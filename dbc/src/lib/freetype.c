#include "dbc/lib/freetype.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_FREETYPE_STATIC

ErrorCode dbc_libLoadFreeType(void) { return ERR_SUCCESS; }
void dbc_libUnloadFreeType(void) { /* NO OP */ }
bool dbc_libIsLoadedFreeType(void) { return true; }
bool dbc_libIsAvailableFreeType(void) { return true; }

#elif DBC_LIBRARY_FREETYPE_PRESENT

static DBCLibrary libFreeType;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libFreeType, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_FT_Init_FreeType __dbc_FT_Init_FreeType = NULL;
PFN_FT_Done_FreeType __dbc_FT_Done_FreeType = NULL;
PFN_FT_New_Face __dbc_FT_New_Face = NULL;
PFN_FT_New_Memory_Face __dbc_FT_New_Memory_Face = NULL;
PFN_FT_Done_Face __dbc_FT_Done_Face = NULL;
PFN_FT_Set_Pixel_Sizes __dbc_FT_Set_Pixel_Sizes = NULL;
PFN_FT_Set_Char_Size __dbc_FT_Set_Char_Size = NULL;
PFN_FT_Get_First_Char __dbc_FT_Get_First_Char = NULL;
PFN_FT_Load_Glyph __dbc_FT_Load_Glyph = NULL;
PFN_FT_Get_Next_Char __dbc_FT_Get_Next_Char = NULL;
PFN_FT_Get_Char_Index __dbc_FT_Get_Char_Index = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(FT_Init_FreeType, "FT_Init_FreeType")
    load(FT_Done_FreeType, "FT_Done_FreeType")
    load(FT_New_Face, "FT_New_Face")
    load(FT_New_Memory_Face, "FT_New_Memory_Face")
    load(FT_Done_Face, "FT_Done_Face")
    load(FT_Set_Pixel_Sizes, "FT_Set_Pixel_Sizes")
    load(FT_Set_Char_Size, "FT_Set_Char_Size")
    load(FT_Get_First_Char, "FT_Get_First_Char")
    load(FT_Load_Glyph, "FT_Load_Glyph")
    load(FT_Get_Next_Char, "FT_Get_Next_Char")
    load(FT_Get_Char_Index, "FT_Get_Char_Index")

fail:
    return code;
}

ErrorCode dbc_libLoadFreeType(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libfreetype.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libFreeType)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that FreeType failed to load: {code}", code);
        dbc_libraryClose(libFreeType);
        libFreeType = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadFreeType(void) {
    if (isLoaded) {
        dbc_libraryClose(libFreeType);
        isLoaded = false;
        libFreeType = NULL;
    }
}

bool dbc_libIsLoadedFreeType(void) { return isLoaded; }

bool dbc_libIsAvailableFreeType(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libfreetype.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadFreeType(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadFreeType(void) { /* NO OP */ }
bool dbc_libIsLoadedFreeType(void) { return false; }
bool dbc_libIsAvailableFreeType(void) { return false; }

#endif
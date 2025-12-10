#ifndef DBC_LIB_FREETYPE_H
#define DBC_LIB_FREETYPE_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_FREETYPE_PRESENT
//block 0
#include <freetype2/ft2build.h>

#include FT_FREETYPE_H

#if !DBC_LIBRARY_FREETYPE_STATIC
typedef FT_Error (*PFN_FT_Init_FreeType)(FT_Library* alibrary);
typedef FT_Error (*PFN_FT_Done_FreeType)(FT_Library library);
typedef FT_Error (*PFN_FT_New_Face)(FT_Library library, const char* filepathname, FT_Long face_index, FT_Face* aface);
typedef FT_Error (*PFN_FT_New_Memory_Face)(FT_Library library, const FT_Byte* file_base, FT_Long file_size, FT_Long face_index, FT_Face* aface);
typedef FT_Error (*PFN_FT_Done_Face)(FT_Face face);
typedef FT_Error (*PFN_FT_Set_Pixel_Sizes)(FT_Face face, FT_UInt pixel_width, FT_UInt pixel_height);
typedef FT_Error (*PFN_FT_Set_Char_Size)(FT_Face face, FT_F26Dot6 char_width, FT_F26Dot6 char_height, FT_UInt horz_resolution, FT_UInt vert_resolution);
typedef FT_ULong (*PFN_FT_Get_First_Char)(FT_Face face, FT_UInt* agindex);
typedef FT_Error (*PFN_FT_Load_Glyph)(FT_Face face, FT_UInt glyph_index, FT_Int32 load_flags);
typedef FT_ULong (*PFN_FT_Get_Next_Char)(FT_Face face, FT_ULong char_code, FT_UInt* agindex);
typedef FT_UInt (*PFN_FT_Get_Char_Index)(FT_Face face, FT_ULong charcode);

extern PFN_FT_Init_FreeType __dbc_FT_Init_FreeType;
extern PFN_FT_Done_FreeType __dbc_FT_Done_FreeType;
extern PFN_FT_New_Face __dbc_FT_New_Face;
extern PFN_FT_New_Memory_Face __dbc_FT_New_Memory_Face;
extern PFN_FT_Done_Face __dbc_FT_Done_Face;
extern PFN_FT_Set_Pixel_Sizes __dbc_FT_Set_Pixel_Sizes;
extern PFN_FT_Set_Char_Size __dbc_FT_Set_Char_Size;
extern PFN_FT_Get_First_Char __dbc_FT_Get_First_Char;
extern PFN_FT_Load_Glyph __dbc_FT_Load_Glyph;
extern PFN_FT_Get_Next_Char __dbc_FT_Get_Next_Char;
extern PFN_FT_Get_Char_Index __dbc_FT_Get_Char_Index;

#define FT_Init_FreeType(alibrary) __dbc_FT_Init_FreeType(alibrary)
#define FT_Done_FreeType(library) __dbc_FT_Done_FreeType(library)
#define FT_New_Face(library, filepathname, face_index, aface) __dbc_FT_New_Face(library, filepathname, face_index, aface)
#define FT_New_Memory_Face(library, file_base, file_size, face_index, aface) __dbc_FT_New_Memory_Face(library, file_base, file_size, face_index, aface)
#define FT_Done_Face(face) __dbc_FT_Done_Face(face)
#define FT_Set_Pixel_Sizes(face, pixel_width, pixel_height) __dbc_FT_Set_Pixel_Sizes(face, pixel_width, pixel_height)
#define FT_Set_Char_Size(face, char_width, char_height, horz_resolution, vert_resolution) __dbc_FT_Set_Char_Size(face, char_width, char_height, horz_resolution, vert_resolution)
#define FT_Get_First_Char(face, agindex) __dbc_FT_Get_First_Char(face, agindex)
#define FT_Load_Glyph(face, glyph_index, load_flags) __dbc_FT_Load_Glyph(face, glyph_index, load_flags)
#define FT_Get_Next_Char(face, char_code, agindex) __dbc_FT_Get_Next_Char(face, char_code, agindex)
#define FT_Get_Char_Index(face, charcode) __dbc_FT_Get_Char_Index(face, charcode)

#endif //DBC_LIBRARY_FREETYPE_STATIC
//end block 0

#endif //DBC_LIBRARY_FREETYPE_PRESENT

ErrorCode dbc_libLoadFreeType(void);
void dbc_libUnloadFreeType(void);
bool dbc_libIsLoadedFreeType(void);
bool dbc_libIsAvailableFreeType(void);
DBCLibrary* dbc_libGetRawFreeType(void);

#endif //DBC_LIBRARY_FREETYPE_H
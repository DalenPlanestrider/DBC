#include "dbc/platform/linux/lib/glslang.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_GLSLANG_STATIC

ErrorCode dbc_libLoadGLSLang(void) { return ERR_SUCCESS; }
void dbc_libUnloadGLSLang(void) { /* NO OP */ }
bool dbc_libIsLoadedGLSLang(void) { return true; }
bool dbc_libIsAvailableGLSLang(void) { return true; }

#elif DBC_LIBRARY_GLSLANG_PRESENT

static DBCLibrary libGLSLang;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libGLSLang, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_glslang_shader_create __dbc_glslang_shader_create = NULL;
PFN_glslang_shader_preprocess __dbc_glslang_shader_preprocess = NULL;
PFN_glslang_shader_get_info_log __dbc_glslang_shader_get_info_log = NULL;
PFN_glslang_shader_delete __dbc_glslang_shader_delete = NULL;
PFN_glslang_program_create __dbc_glslang_program_create = NULL;
PFN_glslang_program_add_shader __dbc_glslang_program_add_shader = NULL;
PFN_glslang_program_link __dbc_glslang_program_link = NULL;
PFN_glslang_program_delete __dbc_glslang_program_delete = NULL;
PFN_glslang_program_SPIRV_generate __dbc_glslang_program_SPIRV_generate = NULL;
PFN_glslang_program_SPIRV_get_size __dbc_glslang_program_SPIRV_get_size = NULL;
PFN_glslang_program_SPIRV_get __dbc_glslang_program_SPIRV_get = NULL;
PFN_glslang_shader_parse __dbc_glslang_shader_parse = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(glslang_shader_create, "glslang_shader_create")
    load(glslang_shader_preprocess, "glslang_shader_preprocess")
    load(glslang_shader_get_info_log, "glslang_shader_get_info_log")
    load(glslang_shader_delete, "glslang_shader_delete")
    load(glslang_program_create, "glslang_program_create")
    load(glslang_program_add_shader, "glslang_program_add_shader")
    load(glslang_program_link, "glslang_program_link")
    load(glslang_program_delete, "glslang_program_delete")
    load(glslang_program_SPIRV_generate, "glslang_program_SPIRV_generate")
    load(glslang_program_SPIRV_get_size, "glslang_program_SPIRV_get_size")
    load(glslang_program_SPIRV_get, "glslang_program_SPIRV_get")
    load(glslang_shader_parse, "glslang_shader_parse")

fail:
    return code;
}

ErrorCode dbc_libLoadGLSLang(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libglslang.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libGLSLang)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that GLSLang failed to load: {code}", code);
        dbc_libraryClose(libGLSLang);
        libGLSLang = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadGLSLang(void) {
    if (isLoaded) {
        dbc_libraryClose(libGLSLang);
        isLoaded = false;
        libGLSLang = NULL;
    }
}

bool dbc_libIsLoadedGLSLang(void) { return isLoaded; }

bool dbc_libIsAvailableGLSLang(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libglslang.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadGLSLang(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadGLSLang(void) { /* NO OP */ }
bool dbc_libIsLoadedGLSLang(void) { return false; }
bool dbc_libIsAvailableGLSLang(void) { return false; }

#endif
#include "dbc/platform/linux/lib/shaderc.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_SHADERC_STATIC

ErrorCode dbc_libLoadShaderc(void) { return ERR_SUCCESS; }
void dbc_libUnloadShaderc(void) { /* NO OP */ }
bool dbc_libIsLoadedShaderc(void) { return true; }
bool dbc_libIsAvailableShaderc(void) { return true; }

#elif DBC_LIBRARY_SHADERC_PRESENT

static DBCLibrary libShaderc;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libShaderc, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_shaderc_compiler_initialize __dbc_shaderc_compiler_initialize = NULL;
PFN_shaderc_compile_options_initialize __dbc_shaderc_compile_options_initialize = NULL;
PFN_shaderc_compile_options_add_macro_definition __dbc_shaderc_compile_options_add_macro_definition = NULL;
PFN_shaderc_compile_into_spv __dbc_shaderc_compile_into_spv = NULL;
PFN_shaderc_result_get_compilation_status __dbc_shaderc_result_get_compilation_status = NULL;
PFN_shaderc_result_get_bytes __dbc_shaderc_result_get_bytes = NULL;
PFN_shaderc_result_get_length __dbc_shaderc_result_get_length = NULL;
PFN_shaderc_result_release __dbc_shaderc_result_release = NULL;
PFN_shaderc_compile_options_release __dbc_shaderc_compile_options_release = NULL;
PFN_shaderc_compiler_release __dbc_shaderc_compiler_release = NULL;
PFN_shaderc_result_get_error_message __dbc_shaderc_result_get_error_message = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(shaderc_compiler_initialize, "shaderc_compiler_initialize")
    load(shaderc_compile_options_initialize, "shaderc_compile_options_initialize")
    load(shaderc_compile_options_add_macro_definition, "shaderc_compile_options_add_macro_definition")
    load(shaderc_compile_into_spv, "shaderc_compile_into_spv")
    load(shaderc_result_get_compilation_status, "shaderc_result_get_compilation_status")
    load(shaderc_result_get_bytes, "shaderc_result_get_bytes")
    load(shaderc_result_get_length, "shaderc_result_get_length")
    load(shaderc_result_release, "shaderc_result_release")
    load(shaderc_compile_options_release, "shaderc_compile_options_release")
    load(shaderc_compiler_release, "shaderc_compiler_release")
    load(shaderc_result_get_error_message, "shaderc_result_get_error_message")

fail:
    return code;
}

ErrorCode dbc_libLoadShaderc(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libshaderc_shared.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libShaderc)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Shaderc failed to load: {code}", code);
        dbc_libraryClose(libShaderc);
        libShaderc = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadShaderc(void) {
    if (isLoaded) {
        dbc_libraryClose(libShaderc);
        isLoaded = false;
        libShaderc = NULL;
    }
}

bool dbc_libIsLoadedShaderc(void) { return isLoaded; }

bool dbc_libIsAvailableShaderc(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libshaderc_shared.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadShaderc(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadShaderc(void) { /* NO OP */ }
bool dbc_libIsLoadedShaderc(void) { return false; }
bool dbc_libIsAvailableShaderc(void) { return false; }

#endif
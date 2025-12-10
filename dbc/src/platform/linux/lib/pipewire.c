#include "dbc/platform/linux/lib/pipewire.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_PIPEWIRE_STATIC

ErrorCode dbc_libLoadPipewire(void) { return ERR_SUCCESS; }
void dbc_libUnloadPipewire(void) { /* NO OP */ }
bool dbc_libIsLoadedPipewire(void) { return true; }
bool dbc_libIsAvailablePipewire(void) { return true; }

#elif DBC_LIBRARY_PIPEWIRE_PRESENT

static DBCLibrary libPipewire;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libPipewire, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_pw_init __dbc_pw_init = NULL;
PFN_pw_main_loop_new __dbc_pw_main_loop_new = NULL;
PFN_pw_context_new __dbc_pw_context_new = NULL;
PFN_pw_main_loop_get_loop __dbc_pw_main_loop_get_loop = NULL;
PFN_pw_context_connect __dbc_pw_context_connect = NULL;
PFN_pw_main_loop_run __dbc_pw_main_loop_run = NULL;
PFN_pw_main_loop_quit __dbc_pw_main_loop_quit = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(pw_init, "pw_init")
    load(pw_main_loop_new, "pw_main_loop_new")
    load(pw_context_new, "pw_context_new")
    load(pw_main_loop_get_loop, "pw_main_loop_get_loop")
    load(pw_context_connect, "pw_context_connect")
    load(pw_main_loop_run, "pw_main_loop_run")
    load(pw_main_loop_quit, "pw_main_loop_quit")

fail:
    return code;
}

ErrorCode dbc_libLoadPipewire(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libpipewire-0.3.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libPipewire)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Pipewire failed to load: {code}", code);
        dbc_libraryClose(libPipewire);
        libPipewire = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadPipewire(void) {
    if (isLoaded) {
        dbc_libraryClose(libPipewire);
        isLoaded = false;
        libPipewire = NULL;
    }
}

bool dbc_libIsLoadedPipewire(void) { return isLoaded; }

bool dbc_libIsAvailablePipewire(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libpipewire-0.3.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadPipewire(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadPipewire(void) { /* NO OP */ }
bool dbc_libIsLoadedPipewire(void) { return false; }
bool dbc_libIsAvailablePipewire(void) { return false; }

#endif
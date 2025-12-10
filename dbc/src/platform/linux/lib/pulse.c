#include "dbc/platform/linux/lib/pulse.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_PULSE_STATIC

ErrorCode dbc_libLoadPulse(void) { return ERR_SUCCESS; }
void dbc_libUnloadPulse(void) { /* NO OP */ }
bool dbc_libIsLoadedPulse(void) { return true; }
bool dbc_libIsAvailablePulse(void) { return true; }

#elif DBC_LIBRARY_PULSE_PRESENT

static DBCLibrary libPulse;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libPulse, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_pa_context_get_state __dbc_pa_context_get_state = NULL;
PFN_pa_operation_unref __dbc_pa_operation_unref = NULL;
PFN_pa_mainloop_quit __dbc_pa_mainloop_quit = NULL;
PFN_pa_mainloop_new __dbc_pa_mainloop_new = NULL;
PFN_pa_context_new __dbc_pa_context_new = NULL;
PFN_pa_mainloop_get_api __dbc_pa_mainloop_get_api = NULL;
PFN_pa_context_set_state_callback __dbc_pa_context_set_state_callback = NULL;
PFN_pa_context_connect __dbc_pa_context_connect = NULL;
PFN_pa_mainloop_run __dbc_pa_mainloop_run = NULL;
PFN_pa_mainloop_free __dbc_pa_mainloop_free = NULL;
PFN_pa_strerror __dbc_pa_strerror = NULL;
PFN_pa_context_errno __dbc_pa_context_errno = NULL;
PFN_pa_context_get_sink_input_info_list __dbc_pa_context_get_sink_input_info_list = NULL;
PFN_pa_context_get_sink_info_list __dbc_pa_context_get_sink_info_list = NULL;
PFN_pa_context_get_source_info_list __dbc_pa_context_get_source_info_list = NULL;
PFN_pa_context_unref __dbc_pa_context_unref = NULL;
PFN_pa_threaded_mainloop_signal __dbc_pa_threaded_mainloop_signal = NULL;
PFN_pa_threaded_mainloop_new __dbc_pa_threaded_mainloop_new = NULL;
PFN_pa_threaded_mainloop_get_api __dbc_pa_threaded_mainloop_get_api = NULL;
PFN_pa_threaded_mainloop_free __dbc_pa_threaded_mainloop_free = NULL;
PFN_pa_threaded_mainloop_lock __dbc_pa_threaded_mainloop_lock = NULL;
PFN_pa_threaded_mainloop_start __dbc_pa_threaded_mainloop_start = NULL;
PFN_pa_threaded_mainloop_unlock __dbc_pa_threaded_mainloop_unlock = NULL;
PFN_pa_threaded_mainloop_stop __dbc_pa_threaded_mainloop_stop = NULL;
PFN_pa_threaded_mainloop_wait __dbc_pa_threaded_mainloop_wait = NULL;
PFN_pa_context_disconnect __dbc_pa_context_disconnect = NULL;
PFN_pa_operation_get_state __dbc_pa_operation_get_state = NULL;
PFN_pa_stream_begin_write __dbc_pa_stream_begin_write = NULL;
PFN_pa_stream_cancel_write __dbc_pa_stream_cancel_write = NULL;
PFN_pa_stream_write __dbc_pa_stream_write = NULL;
PFN_pa_sample_spec_init __dbc_pa_sample_spec_init = NULL;
PFN_pa_stream_new __dbc_pa_stream_new = NULL;
PFN_pa_stream_unref __dbc_pa_stream_unref = NULL;
PFN_pa_stream_set_state_callback __dbc_pa_stream_set_state_callback = NULL;
PFN_pa_stream_set_write_callback __dbc_pa_stream_set_write_callback = NULL;
PFN_pa_stream_set_underflow_callback __dbc_pa_stream_set_underflow_callback = NULL;
PFN_pa_stream_connect_playback __dbc_pa_stream_connect_playback = NULL;
PFN_pa_stream_disconnect __dbc_pa_stream_disconnect = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(pa_context_get_state, "pa_context_get_state")
    load(pa_operation_unref, "pa_operation_unref")
    load(pa_mainloop_quit, "pa_mainloop_quit")
    load(pa_mainloop_new, "pa_mainloop_new")
    load(pa_context_new, "pa_context_new")
    load(pa_mainloop_get_api, "pa_mainloop_get_api")
    load(pa_context_set_state_callback, "pa_context_set_state_callback")
    load(pa_context_connect, "pa_context_connect")
    load(pa_mainloop_run, "pa_mainloop_run")
    load(pa_mainloop_free, "pa_mainloop_free")
    load(pa_strerror, "pa_strerror")
    load(pa_context_errno, "pa_context_errno")
    load(pa_context_get_sink_input_info_list, "pa_context_get_sink_input_info_list")
    load(pa_context_get_sink_info_list, "pa_context_get_sink_info_list")
    load(pa_context_get_source_info_list, "pa_context_get_source_info_list")
    load(pa_context_unref, "pa_context_unref")
    load(pa_threaded_mainloop_signal, "pa_threaded_mainloop_signal")
    load(pa_threaded_mainloop_new, "pa_threaded_mainloop_new")
    load(pa_threaded_mainloop_get_api, "pa_threaded_mainloop_get_api")
    load(pa_threaded_mainloop_free, "pa_threaded_mainloop_free")
    load(pa_threaded_mainloop_lock, "pa_threaded_mainloop_lock")
    load(pa_threaded_mainloop_start, "pa_threaded_mainloop_start")
    load(pa_threaded_mainloop_unlock, "pa_threaded_mainloop_unlock")
    load(pa_threaded_mainloop_stop, "pa_threaded_mainloop_stop")
    load(pa_threaded_mainloop_wait, "pa_threaded_mainloop_wait")
    load(pa_context_disconnect, "pa_context_disconnect")
    load(pa_operation_get_state, "pa_operation_get_state")
    load(pa_stream_begin_write, "pa_stream_begin_write")
    load(pa_stream_cancel_write, "pa_stream_cancel_write")
    load(pa_stream_write, "pa_stream_write")
    load(pa_sample_spec_init, "pa_sample_spec_init")
    load(pa_stream_new, "pa_stream_new")
    load(pa_stream_unref, "pa_stream_unref")
    load(pa_stream_set_state_callback, "pa_stream_set_state_callback")
    load(pa_stream_set_write_callback, "pa_stream_set_write_callback")
    load(pa_stream_set_underflow_callback, "pa_stream_set_underflow_callback")
    load(pa_stream_connect_playback, "pa_stream_connect_playback")
    load(pa_stream_disconnect, "pa_stream_disconnect")

fail:
    return code;
}

ErrorCode dbc_libLoadPulse(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libpulse.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libPulse)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Pulse failed to load: {code}", code);
        dbc_libraryClose(libPulse);
        libPulse = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadPulse(void) {
    if (isLoaded) {
        dbc_libraryClose(libPulse);
        isLoaded = false;
        libPulse = NULL;
    }
}

bool dbc_libIsLoadedPulse(void) { return isLoaded; }

bool dbc_libIsAvailablePulse(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libpulse.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadPulse(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadPulse(void) { /* NO OP */ }
bool dbc_libIsLoadedPulse(void) { return false; }
bool dbc_libIsAvailablePulse(void) { return false; }

#endif
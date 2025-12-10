#include "dbc/platform/linux/lib/alsa.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_ALSA_STATIC

ErrorCode dbc_libLoadAlsa(void) { return ERR_SUCCESS; }
void dbc_libUnloadAlsa(void) { /* NO OP */ }
bool dbc_libIsLoadedAlsa(void) { return true; }
bool dbc_libIsAvailableAlsa(void) { return true; }

#elif DBC_LIBRARY_ALSA_PRESENT

static DBCLibrary libAlsa;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libAlsa, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_snd_pcm_open __dbc_snd_pcm_open = NULL;
PFN_snd_pcm_set_params __dbc_snd_pcm_set_params = NULL;
PFN_snd_pcm_close __dbc_snd_pcm_close = NULL;
PFN_snd_pcm_writei __dbc_snd_pcm_writei = NULL;
PFN_snd_card_next __dbc_snd_card_next = NULL;
PFN_snd_ctl_open __dbc_snd_ctl_open = NULL;
PFN_snd_ctl_card_info __dbc_snd_ctl_card_info = NULL;
PFN_snd_pcm_info_set_device __dbc_snd_pcm_info_set_device = NULL;
PFN_snd_pcm_info_set_subdevice __dbc_snd_pcm_info_set_subdevice = NULL;
PFN_snd_pcm_info_set_stream __dbc_snd_pcm_info_set_stream = NULL;
PFN_snd_ctl_card_info_sizeof __dbc_snd_ctl_card_info_sizeof = NULL;
PFN_snd_pcm_info_sizeof __dbc_snd_pcm_info_sizeof = NULL;
PFN_snd_ctl_close __dbc_snd_ctl_close = NULL;
PFN_snd_strerror __dbc_snd_strerror = NULL;
PFN_snd_ctl_pcm_next_device __dbc_snd_ctl_pcm_next_device = NULL;
PFN_snd_ctl_card_info_get_id __dbc_snd_ctl_card_info_get_id = NULL;
PFN_snd_ctl_card_info_get_name __dbc_snd_ctl_card_info_get_name = NULL;
PFN_snd_pcm_info_get_id __dbc_snd_pcm_info_get_id = NULL;
PFN_snd_pcm_info_get_name __dbc_snd_pcm_info_get_name = NULL;
PFN_snd_ctl_pcm_info __dbc_snd_ctl_pcm_info = NULL;
PFN_snd_pcm_hw_params_any __dbc_snd_pcm_hw_params_any = NULL;
PFN_snd_pcm_hw_params_get_rate __dbc_snd_pcm_hw_params_get_rate = NULL;
PFN_snd_pcm_hw_params_get_channels __dbc_snd_pcm_hw_params_get_channels = NULL;
PFN_snd_pcm_hw_params_set_rate_near __dbc_snd_pcm_hw_params_set_rate_near = NULL;
PFN_snd_pcm_hw_params_set_channels_near __dbc_snd_pcm_hw_params_set_channels_near = NULL;
PFN_snd_pcm_hw_params_sizeof __dbc_snd_pcm_hw_params_sizeof = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(snd_pcm_open, "snd_pcm_open")
    load(snd_pcm_set_params, "snd_pcm_set_params")
    load(snd_pcm_close, "snd_pcm_close")
    load(snd_pcm_writei, "snd_pcm_writei")
    load(snd_card_next, "snd_card_next")
    load(snd_ctl_open, "snd_ctl_open")
    load(snd_ctl_card_info, "snd_ctl_card_info")
    load(snd_pcm_info_set_device, "snd_pcm_info_set_device")
    load(snd_pcm_info_set_subdevice, "snd_pcm_info_set_subdevice")
    load(snd_pcm_info_set_stream, "snd_pcm_info_set_stream")
    load(snd_ctl_card_info_sizeof, "snd_ctl_card_info_sizeof")
    load(snd_pcm_info_sizeof, "snd_pcm_info_sizeof")
    load(snd_ctl_close, "snd_ctl_close")
    load(snd_strerror, "snd_strerror")
    load(snd_ctl_pcm_next_device, "snd_ctl_pcm_next_device")
    load(snd_ctl_card_info_get_id, "snd_ctl_card_info_get_id")
    load(snd_ctl_card_info_get_name, "snd_ctl_card_info_get_name")
    load(snd_pcm_info_get_id, "snd_pcm_info_get_id")
    load(snd_pcm_info_get_name, "snd_pcm_info_get_name")
    load(snd_ctl_pcm_info, "snd_ctl_pcm_info")
    load(snd_pcm_hw_params_any, "snd_pcm_hw_params_any")
    load(snd_pcm_hw_params_get_rate, "snd_pcm_hw_params_get_rate")
    load(snd_pcm_hw_params_get_channels, "snd_pcm_hw_params_get_channels")
    load(snd_pcm_hw_params_set_rate_near, "snd_pcm_hw_params_set_rate_near")
    load(snd_pcm_hw_params_set_channels_near, "snd_pcm_hw_params_set_channels_near")
    load(snd_pcm_hw_params_sizeof, "snd_pcm_hw_params_sizeof")

fail:
    return code;
}

ErrorCode dbc_libLoadAlsa(void) {
    if (isLoaded) { return ERR_SUCCESS; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libasound.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libAlsa)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that Alsa failed to load: {code}", code);
        dbc_libraryClose(libAlsa);
        libAlsa = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadAlsa(void) {
    if (isLoaded) {
        dbc_libraryClose(libAlsa);
        isLoaded = false;
        libAlsa = NULL;
    }
}

bool dbc_libIsLoadedAlsa(void) { return isLoaded; }

bool dbc_libIsAvailableAlsa(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libasound.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadAlsa(void) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadAlsa(void) { /* NO OP */ }
bool dbc_libIsLoadedAlsa(void) { return false; }
bool dbc_libIsAvailableAlsa(void) { return false; }

#endif
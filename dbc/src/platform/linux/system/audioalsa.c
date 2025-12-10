#include "dbc/platform/linux/system/audioalsa.h"
#include "dbc/platform/linux/lib/alsa.h"
#include "dbc/core/log.h"
#include "dbc/core/string.h"

#if 0

/* NOTES:
 *
 * Alsa device enumeration is mostly implemented, though unfortunately, alsa
 * is pretty annoying to work with, and it tends to basically just report the defaults
 * for every device. So it's not super usable for actually querying system devices.
 *
 * All the other operations though, not implemented at all.
 * */

#if DBC_LIBRARY_ALSA_PRESENT

typedef struct {
    str* id;
    str* name;
} AlsaCardInfo;

typedef struct {
    int alsaCard;
    int alsaDevice;

    uint32_t card;
    str* id;
    str* name;
    bool captureSupported;
    bool playbackSupported;
    bool resamplingSupported;
    DBCAudioSinkCallback sinkCallback;
    DBCAudioSourceCallback sourceCallback;
    uint32_t channels;
    uint32_t samplerate;

} AlsaDeviceInfo;


static DBCAllocator* alloc = NULL;
static size_t cardCount = 0;
static AlsaCardInfo* cards = NULL;
static size_t deviceCount = 0;
static AlsaDeviceInfo* devices = NULL;

static DBCLog alsalog;
#define ALSA_VERBOSE(...)   dbc_logWrite(alsalog, DBC_LOGLEVEL_VERBOSE,  __VA_ARGS__)
#define ALSA_TRACE(...)     dbc_logWrite(alsalog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define ALSA_INFO(...)      dbc_logWrite(alsalog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define ALSA_WARN(...)      dbc_logWrite(alsalog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define ALSA_ERROR(...)     dbc_logWrite(alsalog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define ALSA_FATAL(...)     dbc_logWrite(alsalog, DBC_LOGLEVEL_FATAL, __VA_ARGS__); \

static ErrorCode dbc_alsaDeviceQueryInfo(uint32_t id) {
    AlsaDeviceInfo* dev = &devices[id];
    int err;

    char buffer[128] = {0};
    dbc_format(buffer, sizeof(buffer) - 1, "hw:{int},{int}", dev->alsaCard, dev->alsaDevice);

    snd_pcm_stream_t streamType = dev->playbackSupported ? SND_PCM_STREAM_PLAYBACK : SND_PCM_STREAM_CAPTURE;

    snd_pcm_t* handle;
    snd_pcm_hw_params_t* params;

    if ((err = snd_pcm_open(&handle, buffer, streamType, SND_PCM_NONBLOCK)) < 0) {
        ALSA_VERBOSE("Failed to open device {char*} - err: {char*}", buffer, snd_strerror(err));
        return ERR_LIBRARY_CALL_FAIL;
    }

    snd_pcm_hw_params_alloca(&params);
    snd_pcm_hw_params_any(handle, params);

    if ((err = snd_pcm_hw_params_get_rate(params, &dev->samplerate, 0)) < 0) {
        dev->samplerate = 44100;
        if ((err = snd_pcm_hw_params_set_rate_near(handle, params, &dev->samplerate, 0))) {
            ALSA_VERBOSE("Failed to set default sample rate on device {char*} - err: {char*}", buffer, snd_strerror(err));
            snd_pcm_close(handle);
            return ERR_LIBRARY_CALL_FAIL;
        }
    }

    if ((err = snd_pcm_hw_params_get_channels(params, &dev->channels)) < 0) {
        dev->channels = 2;
        if ((err = snd_pcm_hw_params_set_channels_near(handle, params, &dev->channels)) < 0) {
            ALSA_VERBOSE("Failed to set default channel count on device {char*} - err: {char*}", buffer, snd_strerror(err));
            snd_pcm_close(handle);
            return ERR_LIBRARY_CALL_FAIL;
        }
    }

    snd_pcm_close(handle);
    return ERR_SUCCESS;
}


static ErrorCode dbc_alsaInternalEnumerate(DBCAudioContext* nullable ctx) {
     ErrorCode code = ERR_SUCCESS;

    int card = -1;
    int err;
    snd_ctl_t* handle;
    snd_ctl_card_info_t* info;
    snd_pcm_info_t* pcminfo;
    char name[512] = {0};


    DBC_SCRATCH_PUSH();
    size_t tempCardCap = 10;
    size_t tempDevCap = 10;
    size_t tempCardCount = 0;
    size_t tempDevCount = 0;

    AlsaCardInfo* tempCards = dbc_alloc(dbc_scratchAllocator(), tempCardCap * sizeof(AlsaCardInfo));
    AlsaDeviceInfo* tempDevs = dbc_alloc(dbc_scratchAllocator(), tempDevCap * sizeof(AlsaDeviceInfo));

    if (!tempCards || !tempDevs) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    memset(tempCards, 0, tempCardCap * sizeof(*tempCards));
    memset(tempDevs, 0, tempDevCap * sizeof(*tempDevs));

    snd_ctl_card_info_alloca(&info);
    snd_pcm_info_alloca(&pcminfo);

    while(snd_card_next(&card) >= 0 && card >= 0) {
        dbc_format(name, sizeof(name) - 1, "hw:{int}", card);

        if ((err = snd_ctl_open(&handle, name, 0)) < 0) {
            ALSA_VERBOSE("Failed to open device, error: {char*}", snd_strerror(err));
            continue;
        }

        if ((err = snd_ctl_card_info(handle, info)) < 0) {
            ALSA_VERBOSE("Failed to get device info, error: {char*}", snd_strerror(err));
            snd_ctl_close(handle);
            continue;
        }

        const char* cardID = snd_ctl_card_info_get_id(info);
        const char* cardName = snd_ctl_card_info_get_name(info);

        if (tempCardCount >= tempCardCap) {
            uint8_t* newmem = dbc_realloc(dbc_scratchAllocator(), tempCards, 2 * tempCardCap * sizeof(*tempCards));
            if (!newmem) {
                code = ERR_ALLOC_FAIL;
                goto fail;
            }

            memset(newmem + tempCardCap * sizeof(*tempCards), 0, tempCardCap * sizeof(*tempCards));
            tempCardCap *= 2;
            tempCards = (AlsaCardInfo*)newmem;
        }

        tempCards[tempCardCount].id = dbc_strdupCstr(alloc, cardID);
        tempCards[tempCardCount].name = dbc_strdupCstr(alloc, cardName);

        int dev = -1;
        while(snd_ctl_pcm_next_device(handle, &dev) >= 0 && dev >= 0) {
            if (tempDevCount >= tempDevCap) {
                uint8_t* newmem = dbc_realloc(dbc_scratchAllocator(), tempDevs, 2 * tempDevCap * sizeof(*tempDevs));
                if (!newmem) {
                    code = ERR_ALLOC_FAIL;
                    goto fail;
                }

                memset(newmem + tempDevCap * sizeof(*tempDevs), 0, tempDevCap * sizeof(*tempDevs));
                tempDevCap *= 2;
                tempDevs = (AlsaDeviceInfo*)newmem;
            }

            snd_pcm_info_set_device(pcminfo, dev);
            snd_pcm_info_set_subdevice(pcminfo, 0);

            const char* playbackID = NULL;
            const char* playbackName = NULL;
            const char* recordID = NULL;
            const char* recordName = NULL;

            snd_pcm_info_set_stream(pcminfo, SND_PCM_STREAM_PLAYBACK);
            if (snd_ctl_pcm_info(handle, pcminfo) >= 0) {
                playbackID = snd_pcm_info_get_id(pcminfo);
                playbackName = snd_pcm_info_get_name(pcminfo);
            }

            snd_pcm_info_set_stream(pcminfo, SND_PCM_STREAM_CAPTURE);
            if (snd_ctl_pcm_info(handle, pcminfo) >= 0) {
                recordID = snd_pcm_info_get_id(pcminfo);
                recordName = snd_pcm_info_get_name(pcminfo);
            }

            if ((playbackID && playbackName) || (recordID && recordName)) {
                const char* id = playbackID ? playbackID : recordID;
                const char* name = playbackName ? playbackName : recordName;

                if (!((tempDevs[tempDevCount].id = dbc_strdupCstr(alloc, id)))) {
                    code = ERR_ALLOC_FAIL;
                    goto fail;
                }

                if (!((tempDevs[tempDevCount].name = dbc_strdupCstr(alloc, name)))) {
                    code = ERR_ALLOC_FAIL;
                    goto fail;
                }

                tempDevs[tempDevCount].alsaCard = card;
                tempDevs[tempDevCount].alsaDevice = dev;
                tempDevs[tempDevCount].playbackSupported = playbackName != NULL;
                tempDevs[tempDevCount].captureSupported = recordName != NULL;

                tempDevs[tempDevCount].card = tempCardCount;
                tempDevCount++;
            }
            // Silently drop the device if it has neither playback nor recording
        }

        tempCardCount++;
        snd_ctl_close(handle);
    }


    cardCount = tempCardCount;
    deviceCount = tempDevCount;

    cards = dbc_alloc(alloc, cardCount * sizeof(AlsaCardInfo));
    devices = dbc_alloc(alloc, deviceCount * sizeof(AlsaDeviceInfo));

    if (!cards || !devices) {
        dbc_free(alloc, cards);
        dbc_free(alloc, devices);
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    memcpy(cards, tempCards, cardCount * sizeof(*cards));
    memcpy(devices, tempDevs, deviceCount * sizeof(*devices));

    DBC_SCRATCH_POP();


    for(uint32_t i = 0; i < deviceCount; i++) {
        dbc_alsaDeviceQueryInfo(i);
    }


    return ERR_SUCCESS;

fail:
    for(size_t i = 0; i < tempCardCount && tempCards; i++) {
        dbc_free(tempCards[i].id->allocator, tempCards[i].id);
        dbc_free(tempCards[i].name->allocator, tempCards[i].name);
    }

    for(size_t i = 0; i < tempDevCount && tempDevs; i++) {
        dbc_free(tempDevs[i].id->allocator, tempDevs[i].id);
        dbc_free(tempDevs[i].name->allocator, tempDevs[i].name);
    }

    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode dbc_alsaEnumerateDevices(DBCAudioVtable* self, uint32_t* count, DBCAudioDeviceInfo* infosOut, DBCAudioContext* nullable ctx) {
    ErrorCode code;

    if (alloc == NULL) {
        alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
        if ((code = dbc_alsaInternalEnumerate(ctx))) {
            return code;
        }
    }

    if (count) { *count = deviceCount; }

    if (infosOut) {
        for(uint32_t i = 0; i < deviceCount; i++) {
            DBCAudioDeviceFlags flags = DBC_AUDIO_DEV_FLAGS_NONE;

            if (devices[i].playbackSupported) { flags |= DBC_AUDIO_DEV_FLAGS_SUPPORTS_PLAYBACK; }
            if (devices[i].captureSupported) { flags |= DBC_AUDIO_DEV_FLAGS_SUPPORTS_CAPTURE; }
            if (devices[i].resamplingSupported) { flags |= DBC_AUDIO_DEV_FLAGS_SUPPORTS_RESAMPLING; }

            infosOut[i] = (DBCAudioDeviceInfo){
                .id = i,
                .name = dbc_strviewFromStr(devices[i].name),
                .flags = flags,
                .channels = devices[i].channels,
                .sampleRate = devices[i].samplerate
            };
        }
    }

    return ERR_SUCCESS;
}

static void dbc_alsaDeinit(DBCAudioVtable* self) { /* NO OP */ }

DBCAudioAlsa alsatable = {
    .vtable = {
        .devicesEnumerate = dbc_alsaEnumerateDevices,
        .deinit = dbc_alsaDeinit
    }
};

DBCOptAudioVtable dbc_audioAlsaInit(DBCAllocator* a) {
    return (DBCOptAudioVtable){ .code = ERR_NOT_IMPLEMENTED };
    ErrorCode code;

    if (!dbc_libIsLoadedAlsa()) {
        if ((code = dbc_libLoadAlsa())) {
            return (DBCOptAudioVtable){ .code = code };
        }
    }

    if ((code = dbc_logCreate("ALSA", DBC_CORE_LOG_LEVEL, &alsalog))) {
        DBC_WARN("Log creation failed, alsa can't report errors");
    }

    return (DBCOptAudioVtable){
        .valid = true,
        .vtable = &alsatable.vtable
    };
}
#else
DBCOptAudioVtable dbc_audioAlsaInit(DBCAllocator* a) {
    return (DBCOptAudioVtable){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
}
#endif
#endif
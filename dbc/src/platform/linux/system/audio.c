#include "dbc/system/audio.h"
#include "dbc/platform/linux/system/audioalsa.h"
#include "dbc/platform/linux/system/audiopulse.h"
#include "dbc/platform/linux/system/audiopipewire.h"

#include "dbc/platform/linux/system/audiopulse.h"

DBCOptAudioSystem dbc_audioSystemCreate(DBCAudioContext* nullable context) {
    DBCAudioContext ctx = {
        .allocator = context && context->allocator ? context->allocator : dbc_globalAllocator(),
        .api = context ? context->api : DBC_AUDIO_API_DONT_CARE
    };

    DBCOptAudioSystem osys = dbc_audioPulseCreate(ctx.allocator);
    if (!osys.valid) { return osys; }


    if ((osys.code = osys.system->vtable.init(osys.system, &ctx))) {
        osys.valid = false;
    }

    return osys;
}

/*
typedef struct {
    DBCAudioAPI backend;
    DBCAudioIniter initer;
    bool supported;
} Backend;

static Backend preferences[] = {
    {
        DBC_AUDIO_PIPEWIRE,
        dbc_audioPipewireInit,
        DBC_LIBRARY_PIPEWIRE_PRESENT
    },
    {
        DBC_AUDIO_PULSE,
        dbc_audioPulseInit,
        DBC_LIBRARY_PULSE_PRESENT
    },
    {
        DBC_AUDIO_ALSA,
        dbc_audioAlsaInit,
        DBC_LIBRARY_ALSA_PRESENT
    },
};

static DBCAudioVtable* audio = NULL;

static ErrorCode dbc_audioInit(DBCAudioContext* nullable ctx) {
    if (ctx && ctx->customBackend) {
        audio = ctx->customBackend;
        return ERR_SUCCESS;
    }

    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    DBCAudioAPI backend = ctx ? ctx->backend : DBC_AUDIO_DONT_CARE;
    DBCOptAudioVtable oaudio = {0};

    if (backend != DBC_AUDIO_DONT_CARE) {
        for(size_t i = 0; i < sizeof(preferences) / sizeof(preferences[0]); i++) {
            if (preferences[i].backend == backend) {
                if (!preferences[i].supported) { return ERR_COMPILED_WITHOUT_SUPPORT; }

                if ((oaudio = preferences[i].initer(a)).valid) {
                    audio = oaudio.vtable;
                    return ERR_SUCCESS;
                }

                return oaudio.code;
            }
        }

        return ERR_NO_MATCH;
    }
    else {
        for(size_t i = 0; i < sizeof(preferences) / sizeof(preferences[0]); i++) {
            if (preferences[i].supported) {
                if ((oaudio = preferences[i].initer(a)).valid) {
                    audio = oaudio.vtable;
                    return ERR_SUCCESS;
                }
            }
        }

        return oaudio.valid ? ERR_SUCCESS : ERR_NO_BACKEND;
    }
}


ErrorCode dbc_audioDevicesEnumerate(uint32_t* count, DBCAudioDeviceInfo* nullable infosOut, DBCAudioContext* nullable ctx) {
    if (!audio) {
        ErrorCode code;
        if ((code = dbc_audioInit(ctx))) {
            return code;
        }
    }

    return audio->devicesEnumerate(audio, count, infosOut, ctx);
}

DBCOptAudioSource dbc_audioDeviceOpenAsSource(DBCAudioDeviceID id, DBCAudioContext* nullable ctx) {
    PARAM_CHECK(audio, return (DBCOptAudioSource){ .code = ERR_NOT_INITIALIZED }; )
    return audio->openAsSource(audio, id, ctx);
}

DBCOptAudioSink dbc_audioDeviceOpenAsSink(DBCAudioDeviceID id, DBCAudioContext* nullable ctx) {
    PARAM_CHECK(audio, return (DBCOptAudioSink){ .code = ERR_NOT_INITIALIZED }; )
    return audio->openAsSink(audio, id, ctx);
}

void dbc_audioSinkClose(DBCAudioSink sink) {
    PARAM_CHECK(audio, return; )
    audio->sinkClose(audio, sink);
}

ErrorCode dbc_audioSinkSetProperty(DBCAudioSink sink, uint32_t property, void* value) {
    PARAM_CHECK(audio, return ERR_NOT_INITIALIZED; )
    return audio->sinkSetProperty(audio, sink, property, value);
}

ErrorCode dbc_audioSinkGetProperty(DBCAudioSink sink, uint32_t property, void* valueOut) {
    PARAM_CHECK(audio, return ERR_NOT_INITIALIZED; )
    return audio->sinkGetProperty(audio, sink, property, valueOut);
}

void dbc_audioSourceClose(DBCAudioSource source) {
    PARAM_CHECK(audio, return; )
    audio->sourceClose(audio, source);
}

ErrorCode dbc_audioSourceSetProperty(DBCAudioSink source, uint32_t property, void* value) {
    PARAM_CHECK(audio, return ERR_NOT_INITIALIZED; )
    return audio->sourceSetProperty(audio, source, property, value);
}

ErrorCode dbc_audioSourceGetProperty(DBCAudioSink source, uint32_t property, void* valueOut) {
    PARAM_CHECK(audio, return ERR_NOT_INITIALIZED; )
    return audio->sourceGetProperty(audio, source, property, valueOut);
}
*/
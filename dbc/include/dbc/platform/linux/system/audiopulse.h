#ifndef DBC_AUDIOPULSE_H
#define DBC_AUDIOPULSE_H

#include "dbc/system/audio.h"

#if DBC_LIBRARY_PULSE_PRESENT

#include "dbc/core/log.h"
#include "dbc/platform/linux/lib/pulse.h"
#include "dbc/container/array.h"
#include "dbc/container/stablearray.h"

#define DBC_PULSE_DEFAULT_BUFFER_FRAMES 64

struct DBCPulseSystem;
typedef struct DBCPulseSystem DBCPulseSystem;


typedef struct {
    // Mapping data
    str* deviceName;
    str* friendlyName;
    uint32_t id;
    pa_channel_map channelMap;
    pa_sample_spec spec;
    uint32_t defaultSampleRate;

    // Saved user parameters
    DBCSinkCallback callback;
    uint32_t targetSampleRate;
    void* userData;
} DBCPulseSinkMap;

typedef struct {
    // Data from the sink map
    ssize_t mapIndex;
    strview deviceName;
    strview friendlyName;
    const pa_channel_map* channelMap;
    const pa_sample_spec* spec;

    // User data
    DBCSinkCallback callback;
    uint32_t targetSampleRate;
    void* userData;

    // Status
    bool open;
} DBCPulseSink;

typedef struct {
    // CB info
    DBCPulseSystem* system;
    DBCAudioSink sinkid;
    uint32_t channels;

    // PA info
    pa_stream* stream;

    // User data
    DBCSinkCallback callback;
    void* userData;
} DBCPulseActiveSink;

struct DBCPulseSystem {
    DBCAudioSystem base;
    ErrorCode status;

    DBCLog log;
    pa_context* context;
    pa_threaded_mainloop* mainloop;
    pa_mainloop_api* api;

    struct {
        DBCArray maps;
        DBCStableArray devices;
        DBCStableArray playbacks;
    } sinks;
};
#endif

DBCOptAudioSystem dbc_audioPulseCreate(DBCAllocator* a);

#endif //DBC_AUDIOPULSE_H

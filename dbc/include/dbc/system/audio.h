#ifndef DBC_AUDIO_H
#define DBC_AUDIO_H

#include "dbc/core/core.h"
#include "dbc/core/string.h"

struct DBCAudioSystem;
typedef struct DBCAudioSystem DBCAudioSystem;

typedef uint32_t DBCAudioSource;
typedef uint32_t DBCAudioSink;

#define DBC_AUDIO_PROPERTY_NAME 1               // Expected type: strview*
#define DBC_AUDIO_PROPERTY_SAMPLE_RATE 2        // Expected type: uin32_t*
#define DBC_AUDIO_PROPERTY_BUFFER_SIZE 3        // Expected type: uint64_t*
#define DBC_AUDIO_PROPERTY_PAUSE_STATUS 4       // Expected type: bool*
#define DBC_AUDIO_PROPERTY_USER_DATA 5          // Expected type: void* (not a void**, just pass the void* directly)
#define DBC_AUDIO_PROPERTY_LAYOUT 6             // Expected type: DBCAudioLayout*
#define DBC_AUDIO_PROPERTY_CALLBACK 7           // Expected type: DBC[Sink/Source]Callback for set, DBC[Sink/Source]Callback* for get

#define DBC_AUDIO_ACTION_GET 1
#define DBC_AUDIO_ACTION_SET 2

#define DBC_AUDIO_LAYOUT_MAX_CHANNELS 64

typedef enum {
    DBC_AUDIO_API_DONT_CARE,
    DBC_AUDIO_API_ALSA,
    DBC_AUDIO_API_PULSE,
    DBC_AUDIO_API_PIPEWIRE,
    DBC_AUDIO_API_JACK,
    DBC_AUDIO_API_WASAPI
} DBCAudioAPI;

typedef enum DBCAudioPosition {
    DBC_AUDIO_POS_NONE,
    DBC_AUDIO_POS_MONO,
    DBC_AUDIO_POS_FRONT_LEFT,
    DBC_AUDIO_POS_FRONT_RIGHT,
    DBC_AUDIO_POS_FRONT_CENTER,
    DBC_AUDIO_POS_REAR_LEFT,
    DBC_AUDIO_POS_REAR_RIGHT,
    DBC_AUDIO_POS_REAR_CENTER,
    DBC_AUDIO_POS_SIDE_LEFT,
    DBC_AUDIO_POS_SIDE_RIGHT,
    DBC_AUDIO_POS_LFE
} DBCAudioPosition;

typedef struct DBCAudioLayout {
    uint32_t channelCount;
    DBCAudioPosition channels[DBC_AUDIO_LAYOUT_MAX_CHANNELS];
} DBCAudioLayout;

typedef struct {
    DBCAudioSystem* system;
    DBCAudioSink sink;
    void* userData;
} DBCSinkCallbackInfo;

typedef struct {
    float* data;
    uint32_t channels;
    size_t requestedFrames;
    size_t writtenFrames;
} DBCSinkBuffer;

typedef ErrorCode (*DBCSinkCallback)(const DBCSinkCallbackInfo* cbinfo, DBCSinkBuffer* buffer);
typedef ErrorCode (*DBCSourceCallback)(DBCAudioSystem* system, DBCAudioSource source, const float* data, size_t frames, void* userData);

typedef struct {
    DBCAudioAPI api;
    DBCAllocator* allocator;
    strview appName;
} DBCAudioContext;

typedef struct DBCAudioSystemVtable {
    ErrorCode (*init)(DBCAudioSystem* self, DBCAudioContext* nullable ctx);
    void (*deinit)(DBCAudioSystem* self);

    ErrorCode (*enumerateSinks)(DBCAudioSystem* self, uint32_t* deviceCount, DBCAudioSink* nullable devices);
    ErrorCode (*sinkOpen)(DBCAudioSystem* self, DBCAudioSink sink);
    void (*sinkClose)(DBCAudioSystem* self, DBCAudioSink sink);
    ErrorCode (*sinkProperty)(DBCAudioSystem* self, DBCAudioSink sink, uint32_t action, uint32_t property, ...);
    ErrorCode (*defaultSink)(DBCAudioSystem* self, DBCAudioSink* sinkOut);

    ErrorCode (*enumerateSources)(DBCAudioSystem* self, uint32_t* deviceCount, DBCAudioSource* nullable devices);
    ErrorCode (*sourceOpen)(DBCAudioSystem* self, DBCAudioSource source);
    void (*sourceClose)(DBCAudioSystem* self, DBCAudioSource source);
    ErrorCode (*sourceProperty)(DBCAudioSystem* self, DBCAudioSource source, uint32_t action, uint32_t property, ...);
    ErrorCode (*defaultSource)(DBCAudioSystem* self, DBCAudioSource* sourceOut);
} DBCAudioSystemVtable;

struct DBCAudioSystem {
    DBCAudioSystemVtable vtable;
    DBCAllocator* allocator;
};

typedef struct {
    bool valid;
    ErrorCode code;
    DBCAudioSystem* system;
} DBCOptAudioSystem;


DBCOptAudioSystem dbc_audioSystemCreate(DBCAudioContext* nullable context);

static inline void dbc_audioSystemDestroy(DBCAudioSystem* system) {
    PARAM_CHECK(system, return; );
    DBCAllocator* a = system->allocator;

    system->vtable.deinit(system);
    dbc_free(a, system);
}

static inline ErrorCode dbc_audioSystemEnumerateSinks(DBCAudioSystem* system, uint32_t* deviceCount, DBCAudioSink* nullable devices) {
    PARAM_CHECK(system && deviceCount, return ERR_ILLEGAL_PARAMS; );
    return system->vtable.enumerateSinks(system, deviceCount, devices);
}

static inline ErrorCode dbc_audioSystemSinkOpen(DBCAudioSystem* system, DBCAudioSink sink) {
    PARAM_CHECK(system, return ERR_ILLEGAL_PARAMS; );
    return system->vtable.sinkOpen(system, sink);
}

static inline void dbc_audioSystemSinkClose(DBCAudioSystem* system, DBCAudioSink device) {
    PARAM_CHECK(system, return; );
    system->vtable.sinkClose(system, device);
}

static inline ErrorCode dbc_audioSystemSinkSetCallback(DBCAudioSystem* system, DBCAudioSink sink, DBCSinkCallback callback) {
    PARAM_CHECK(system, return ERR_ILLEGAL_PARAMS; );
    return system->vtable.sinkProperty(system, sink, DBC_AUDIO_ACTION_SET, DBC_AUDIO_PROPERTY_CALLBACK, callback);
}

static inline ErrorCode dbc_audioSystemGetSinkLayout(DBCAudioSystem* system, DBCAudioSink sink, DBCAudioLayout* layout) {
    PARAM_CHECK(system && layout, return ERR_ILLEGAL_PARAMS; );
    return system->vtable.sinkProperty(system, sink, DBC_AUDIO_ACTION_GET, DBC_AUDIO_PROPERTY_LAYOUT, layout);
}

static inline ErrorCode dbc_audioSystemGetSinkName(DBCAudioSystem* system, DBCAudioSink sink, strview* nameOut) {
    PARAM_CHECK(system && nameOut, return ERR_ILLEGAL_PARAMS; )
    return system->vtable.sinkProperty(system, sink, DBC_AUDIO_ACTION_GET, DBC_AUDIO_PROPERTY_NAME, nameOut);
}

static inline ErrorCode dbc_audioSystemSetSinkPaused(DBCAudioSystem* system, DBCAudioSink sink, bool paused) {
    PARAM_CHECK(system, return ERR_ILLEGAL_PARAMS; )
    return system->vtable.sinkProperty(system, sink, DBC_AUDIO_ACTION_SET, DBC_AUDIO_PROPERTY_PAUSE_STATUS, paused);
}

static inline ErrorCode dbc_audioSystemGetSinkPaused(DBCAudioSystem* system, DBCAudioSink sink, bool* pausedOut) {
    PARAM_CHECK(system, return ERR_ILLEGAL_PARAMS; )
    return system->vtable.sinkProperty(system, sink, DBC_AUDIO_ACTION_GET, DBC_AUDIO_PROPERTY_PAUSE_STATUS, pausedOut);
}
/*

typedef uint32_t DBCAudioDeviceID;
typedef uint32_t DBCAudioSource;
typedef uint32_t DBCAudioSink;

typedef void (*DBCAudioSourceCallback)(const float* data, uint32_t channels, uint32_t frames, void* pUserData);
typedef ErrorCode (*DBCAudioSinkCallback)(float* dataOut, uint32_t channels, uint32_t frames, void* pUserData);

struct DBCAudioVtable;
typedef struct DBCAudioVtable DBCAudioVtable;

typedef enum {
    DBC_AUDIO_DONT_CARE,
    DBC_AUDIO_ALSA,
    DBC_AUDIO_PULSE,
    DBC_AUDIO_PIPEWIRE,
    DBC_AUDIO_JACK,
    DBC_AUDIO_WASAPI
} DBCAudioBackend;

typedef enum {
    DBC_AUDIO_DEV_FLAGS_NONE = 0,
    DBC_AUDIO_DEV_FLAGS_SUPPORTS_CAPTURE = 0x01,
    DBC_AUDIO_DEV_FLAGS_SUPPORTS_PLAYBACK = 0x02,
    DBC_AUDIO_DEV_FLAGS_SUPPORTS_RESAMPLING = 0x04,
} DBCAudioDeviceFlags;

typedef struct DBCAudioDeviceInfo {
    DBCAudioDeviceID id;
    strview name;
    strview systemID;
    strview description;
    uint32_t channels;
    uint32_t sampleRate;
    uint64_t bufferSizeInFrames;
    bool paused;
    DBCAudioDeviceFlags flags;
} DBCAudioDeviceInfo;

typedef struct DBCAudioContext {
    // General parameters
    DBCAudioBackend backend;
    DBCAllocator* allocator;
    DBCAudioVtable* customBackend;

    // Device specific parameters
    bool startPaused;
    uint32_t channelOverride;       // Overrides will attempt to open the device with a different value, and fail if not possible
    uint32_t sampleRateOverride;
} DBCAudioContext;

typedef struct DBCOptAudioSource {
    bool valid;
    ErrorCode code;
    DBCAudioSource source;
} DBCOptAudioSource;

typedef struct DBCOptAudioSink {
    bool valid;
    ErrorCode code;
    DBCAudioSink sink;
} DBCOptAudioSink;

ErrorCode dbc_audioDevicesEnumerate(uint32_t* count, DBCAudioDeviceInfo* nullable infosOut, DBCAudioContext* nullable ctx);

DBCOptAudioSource dbc_audioDeviceOpenAsSource(DBCAudioDeviceID id, DBCAudioContext* nullable ctx);
DBCOptAudioSink dbc_audioDeviceOpenAsSink(DBCAudioDeviceID id, DBCAudioContext* nullable ctx);

void dbc_audioSinkClose(DBCAudioSink sink);
ErrorCode dbc_audioSinkSetProperty(DBCAudioSink sink, uint32_t property, void* value);
ErrorCode dbc_audioSinkGetProperty(DBCAudioSink sink, uint32_t property, void* valueOut);

void dbc_audioSourceClose(DBCAudioSource source);
ErrorCode dbc_audioSourceSetProperty(DBCAudioSink source, uint32_t property, void* value);
ErrorCode dbc_audioSourceGetProperty(DBCAudioSink source, uint32_t property, void* valueOut);

#define DBC_AUDIO_PROPERTY_NAME 1               // Expected type: strview
#define DBC_AUDIO_PROPERTY_SAMPLE_RATE 2        // Expected type: uin32_t
#define DBC_AUDIO_PROPERTY_CHANNEL_COUNT 3      // Expected type: uint32_t
#define DBC_AUDIO_PROPERTY_BUFFER_SIZE 4        // Expected type: uint64_t
#define DBC_AUDIO_PROPERTY_PAUSE_STATUS 5       // Expected type: bool
#define DBC_AUDIO_PROPERTY_USER_DATA 6          // Expected type: void* (not a void**, just pass the void* directly)
#define DBC_AUDIO_PROPERTY_CALLBACK 7           // Expected type: DBCAudioSourceCallback for sources, DBCAudioSinkCallback for sinks


struct DBCAudioVtable {
    ErrorCode (*devicesEnumerate)(DBCAudioVtable* self, uint32_t* count, DBCAudioDeviceInfo* nullable infoOut, DBCAudioContext* nullable ctx);
    DBCOptAudioSource (*openAsSource)(DBCAudioVtable* self, DBCAudioDeviceID id, DBCAudioContext* nullable ctx);
    DBCOptAudioSink (*openAsSink)(DBCAudioVtable* self, DBCAudioDeviceID id, DBCAudioContext* nullable ctx);
    void (*sinkClose)(DBCAudioVtable* self, DBCAudioSink sink);
    ErrorCode (*sinkSetProperty)(DBCAudioVtable* self, DBCAudioSink sink, uint32_t property, void* value);
    ErrorCode (*sinkGetProperty)(DBCAudioVtable* self, DBCAudioSink sink, uint32_t property, void* value);
    void (*sourceClose)(DBCAudioVtable* self, DBCAudioSource source);
    ErrorCode (*sourceSetProperty)(DBCAudioVtable* self, DBCAudioSource source, uint32_t property, void* value);
    ErrorCode (*sourceGetProperty)(DBCAudioVtable* self, DBCAudioSource source, uint32_t property, void* value);
    void (*deinit)(DBCAudioVtable* self);
};

typedef struct DBCOptAudioVtable {
    bool valid;
    ErrorCode code;
    DBCAudioVtable* vtable;
} DBCOptAudioVtable;

typedef DBCOptAudioVtable (*DBCAudioIniter)(DBCAllocator* alloc);
*/
#endif //DBC_AUDIO_H

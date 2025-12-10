#include "dbc/platform/linux/system/audiopipewire.h"
#include "dbc/platform/linux/lib/pipewire.h"
#include "dbc/core/core.h"
#include "dbc/core/log.h"
#include "dbc/core/string.h"

#if DBC_PIPEWIRE_PRESENT

#define PW_VERBOSE(...)   dbc_logWrite(pwlog, DBC_LOGLEVEL_VERBOSE,  __VA_ARGS__)
#define PW_TRACE(...)     dbc_logWrite(pwlog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define PW_INFO(...)      dbc_logWrite(pwlog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define PW_WARN(...)      dbc_logWrite(pwlog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define PW_ERROR(...)     dbc_logWrite(pwlog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define PW_FATAL(...)     dbc_logWrite(pwlog, DBC_LOGLEVEL_FATAL, __VA_ARGS__)

typedef struct {
    str* class;
    str* name;
    str* nick;
    str* desc;
    bool isSink;
    bool isSource;

    struct pw_proxy* proxy;
    struct spa_hook on_param_listener;
} PulseDeviceInfo;

static DBCAllocator* a = NULL;
static uint32_t devCount = 0;
static PulseDeviceInfo* devices = NULL;
static DBCLog pwlog;

static struct pw_data {
    struct pw_main_loop* loop;
    struct pw_context* context;
    struct pw_core* core;
    struct pw_registry* registry;
    struct spa_hook registry_listener;
    int pending;
} pw = {0};

static void on_core_done(void* data, uint32_t id, int seq) {
    struct pw_data* pw = (struct pw_data*)data;
    if (id == PW_ID_CORE && seq == pw->pending) {
        pw_main_loop_quit(pw->loop);
    }
}

static void roundtrip(struct pw_data* data) {
    static const struct pw_core_events core_events = {
        PW_VERSION_CORE_EVENTS,
        .done = on_core_done
    };

    struct spa_hook core_listener;

    pw_core_add_listener(data->core, &core_listener, &core_events, data);
    data->pending = pw_core_sync(data->core, PW_ID_CORE, 0);

    pw_main_loop_run(data->loop);

    spa_hook_remove(&core_listener);
}



/*
static void on_info(void *data, const struct pw_node_info *info) {
    printf("%p", info);
}

static void on_param(void* data, int seq, uint32_t id, uint32_t index, uint32_t next, const struct spa_pod* param) {
    printf("%p", param);
}
*/

static void registry_event_global(void* data, uint32_t id, uint32_t permissions, const char* type, uint32_t version, const struct spa_dict* props) {
    if (props == NULL) { return; }
    struct pw_data* localpw = (struct pw_data*)data;

    const char* class = spa_dict_lookup(props, PW_KEY_MEDIA_CLASS);
    const char* name = spa_dict_lookup(props, PW_KEY_NODE_NAME);
    const char* nick = spa_dict_lookup(props, PW_KEY_NODE_NICK);
    const char* desc = spa_dict_lookup(props, PW_KEY_NODE_DESCRIPTION);


    if (class && name && (dbc_strequalCToC(class, "Audio/Sink") || dbc_strequalCToC(class, "Audio/Source"))) {
        PulseDeviceInfo* newArr = dbc_allocOrResize(a, devices, devCount * sizeof(*devices), (devCount + 1) * sizeof(*devices));
        if (!newArr) {
            PW_WARN("Failed to reallocate device array, dropping device {char*}", nick);
            return;
        }

        strview c = dbc_strviewFromCstr(class);

        devices = newArr;
        devices[devCount] = (PulseDeviceInfo){
            .class = dbc_strdupCstr(a, class),
            .name = dbc_strdupCstr(a, name),
            .nick = dbc_strdupCstr(a, nick),
            .desc = dbc_strdupCstr(a, desc),
            .isSink = dbc_strviewContains(&c, "Sink"),
            .isSource = dbc_strviewContains(&c, "Source")
        };

        /*
        const static struct pw_node_events devEvents = {
            PW_VERSION_NODE_EVENTS,
            .info = on_info,
            .param = on_param,
        };

        devices[devCount].proxy = pw_registry_bind(localpw->registry, id, type, PW_VERSION_NODE, sizeof(struct spa_param_info));
        pw_node_add_listener(devices[devCount].proxy, &devices[devCount].on_param_listener, &devEvents, &devices[devCount]);
        pw_device_enum_params(devices[devCount].proxy, 0, SPA_PARAM_EnumFormat, 0, 0, NULL);
        spa_hook_remove(&devices[devCount].on_param_listener);
        */
    }
}


static void on_core_error(void* data, uint32_t id, int seq, int res, const char* message) {
    struct pw_data* pw = (struct pw_data*)data;
    PW_ERROR("Error id:{uint32_t} seq:{int} res:{int} ({char*}): {char*}", id, seq, res, spa_strerror(res), message);
    pw_main_loop_quit(pw->loop);
}

static void on_node_info(void* data, const struct pw_node_info *info) {
    DBC_VERBOSE("Node info: {uint32_t}", info->id);
}


static const struct pw_registry_events registry_events = {
    PW_VERSION_REGISTRY_EVENTS,
    .global = registry_event_global
};

static const struct pw_node_events node_events = {
    PW_VERSION_NODE_EVENTS,
    .info = on_node_info
};

static ErrorCode dbc_pwDevicesInitialEnumerate(DBCAudioContext* nullable ctx) {
    a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    int argc = dbc_getStoredArgc();
    const char* const* argv = dbc_getStoredArgv();

    pw_init(&argc, (char***)&argv);
    if (!((pw.loop = pw_main_loop_new(NULL)))) { return ERR_LIBRARY_CALL_FAIL; }
    if (!((pw.context = pw_context_new(pw_main_loop_get_loop(pw.loop), NULL, 0)))) { return ERR_LIBRARY_CALL_FAIL; }
    if (!((pw.core = pw_context_connect(pw.context, NULL, 0)))) { return ERR_LIBRARY_CALL_FAIL; }
    if (!((pw.registry = pw_core_get_registry(pw.core, PW_VERSION_REGISTRY, 0)))) { return ERR_LIBRARY_CALL_FAIL; }

    spa_zero(pw.registry_listener);
    pw_registry_add_listener(pw.registry, &pw.registry_listener, &registry_events, &pw);

    roundtrip(&pw);

    return ERR_SUCCESS;
}

static ErrorCode dbc_pwDevicesEnumerate(DBCAudioVtable* self, uint32_t* count, DBCAudioDeviceInfo* nullable infos, DBCAudioContext* nullable ctx) {
    ErrorCode code;
    if (!a) {
        if ((code = dbc_pwDevicesInitialEnumerate(ctx))) { return code; }
    }

    if (count) { *count = devCount; }
    if (infos) {
        for(size_t i = 0; i < devCount; i++) {
            DBCAudioDeviceFlags flags = DBC_AUDIO_DEV_FLAGS_NONE;
            if (devices[i].isSink) { flags |= DBC_AUDIO_DEV_FLAGS_SUPPORTS_PLAYBACK; }
            if (devices[i].isSource) { flags |= DBC_AUDIO_DEV_FLAGS_SUPPORTS_CAPTURE; }

            infos[i] = (DBCAudioDeviceInfo){
                .name = dbc_strviewFromStr(devices[i].nick),
                .description = dbc_strviewFromStr(devices[i].desc),
                .systemID = dbc_strviewFromStr(devices[i].name),
                .flags = flags
            };
        }
    }

    return ERR_SUCCESS;
}

static void dbc_pwDeinit(DBCAudioVtable* self) {
    dbc_libUnloadPipewire();
}

DBCAudioPipewire pipewire = {
    .vtable = {
        .devicesEnumerate = dbc_pwDevicesEnumerate,
        .deinit = dbc_pwDeinit
    }
};

DBCOptAudioVtable dbc_audioPipewireInit(DBCAllocator* a) {
    ErrorCode code;

    if (!dbc_libIsLoadedPipewire()) {
        if ((code = dbc_libLoadPipewire())) {
            return (DBCOptAudioVtable){ .code = code };
        }
    }

    if ((code = dbc_logCreate("PIPEWIRE", dbc_logGetLevel(DBC_CORE_LOG), &pwlog))) {
        dbc_libUnloadPipewire();
        return (DBCOptAudioVtable){ .code = code };
    }

    return (DBCOptAudioVtable){
        .valid = true,
        .vtable = &pipewire.vtable
    };
}
#endif
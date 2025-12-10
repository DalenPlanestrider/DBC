#include "dbc/platform/linux/system/audiopulse.h"
#include "dbc/platform/linux/lib/pulse.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_PULSE_PRESENT


// Util funcs

ErrorCode dbc_paLayoutToDBCLayout(const pa_channel_map* map, DBCAudioLayout* layout) {
    PARAM_CHECK(map && layout, return ERR_ILLEGAL_PARAMS; );

    layout->channelCount = map->channels;
    for(size_t i = 0; i < DBC_AUDIO_LAYOUT_MAX_CHANNELS; i++) { layout->channels[i] = DBC_AUDIO_POS_NONE; }

    for(size_t i = 0; i < map->channels; i++) {
        DBCAudioPosition pos;

        switch(map->map[i]) {
            default: return ERR_UNHANDLED_CASE;
            case PA_CHANNEL_POSITION_INVALID: pos = DBC_AUDIO_POS_NONE; break;
            case PA_CHANNEL_POSITION_MONO: pos = DBC_AUDIO_POS_MONO; break;
            case PA_CHANNEL_POSITION_FRONT_LEFT: pos = DBC_AUDIO_POS_FRONT_LEFT; break;
            case PA_CHANNEL_POSITION_FRONT_RIGHT: pos = DBC_AUDIO_POS_FRONT_RIGHT; break;
            case PA_CHANNEL_POSITION_FRONT_CENTER: pos = DBC_AUDIO_POS_FRONT_CENTER; break;
            case PA_CHANNEL_POSITION_REAR_CENTER: pos = DBC_AUDIO_POS_REAR_CENTER; break;
            case PA_CHANNEL_POSITION_REAR_LEFT: pos = DBC_AUDIO_POS_REAR_LEFT; break;
            case PA_CHANNEL_POSITION_REAR_RIGHT: pos = DBC_AUDIO_POS_REAR_RIGHT; break;
            case PA_CHANNEL_POSITION_LFE: pos = DBC_AUDIO_POS_LFE; break;
            case PA_CHANNEL_POSITION_SIDE_LEFT: pos = DBC_AUDIO_POS_SIDE_LEFT; break;
            case PA_CHANNEL_POSITION_SIDE_RIGHT: pos = DBC_AUDIO_POS_SIDE_RIGHT; break;
        }

        layout->channels[i] = pos;
    }

    return ERR_SUCCESS;
}




// Callbacks

static void context_state_cb(pa_context* context, void* data) {
    DBCPulseSystem* self = data;

    switch (pa_context_get_state(context)) {
        case PA_CONTEXT_FAILED:
        case PA_CONTEXT_TERMINATED:
            self->status = ERR_LIBRARY_CALL_FAIL;
        case PA_CONTEXT_READY:
            pa_threaded_mainloop_signal(self->mainloop, 0);
            break;
    }
}

static void sink_info_cb(pa_context* c, const pa_sink_info* info, int eol, void* userdata) {
    DBCPulseSystem* self = userdata;

    if (eol) {
        // Signal the mainloop we're done
        pa_threaded_mainloop_signal(self->mainloop, 0);
        return;
    }

    if (self->status != ERR_SUCCESS) {
        return;
    }

    ssize_t index = -1;
    ssize_t cur = 0;

    foreach(DBCPulseSinkMap*, map, &self->sinks.maps) {
        if (dbc_strequalCToStr(info->name, map->deviceName)) {
            index = cur;
            break;
        }

        cur++;
    }


    if (index < 0) {
        DBCPulseSinkMap newMap = {0};

        newMap.deviceName = dbc_strdupC(self->base.allocator, info->name);

        if (info->description && info->description[0] != '\0') {
            newMap.friendlyName = dbc_strdupC(self->base.allocator, info->description);
        }

        memcpy(&newMap.channelMap, &info->channel_map, sizeof(info->channel_map));
        memcpy(&newMap.spec, &info->sample_spec, sizeof(info->sample_spec));

        index = self->sinks.maps.size;
        if ((self->status = dbc_arrayPush(&self->sinks.maps, &newMap))) {
            return;
        }
    }

    const DBCPulseSinkMap* map = dbc_arrayAt(&self->sinks.maps, index);
    if (!map) { self->status = ERR_NO_MATCH; return; }

    DBCPulseSink newSink = {
        .mapIndex = index,
        .deviceName = dbc_strviewFromStr(map->deviceName),
        .friendlyName = dbc_strviewFromStr(map->friendlyName),
        .channelMap =  &map->channelMap,
        .spec = &map->spec,
        .callback = map->callback,
        .targetSampleRate = map->targetSampleRate
    };

    self->status = dbc_stableArrayInsert(&self->sinks.devices, index, &newSink);
}


static void sink_state_cb(pa_stream* stream, void* userdata) {

}

static void sink_write_cb(pa_stream* stream, size_t nbytes, void* userdata) {
    DBCPulseActiveSink* as = userdata;

    void* data;
    size_t bytes = nbytes;

    if (pa_stream_begin_write(stream, &data, &bytes)) {
        return;
    }

    DBCSinkCallbackInfo cbinfo = {
        .system = (DBCAudioSystem*)as->system,
        .sink = as->sinkid,
        .userData = as->userData
    };

    DBCSinkBuffer buffer = {
        .data = data,
        .channels = as->channels,
        .requestedFrames = bytes / (as->channels * sizeof(float)),
        .writtenFrames = 0
    };

    if (as->callback(&cbinfo, &buffer)) {
        pa_stream_cancel_write(stream);
        return;
    }

    pa_stream_write(as->stream, buffer.data, buffer.writtenFrames * buffer.channels * sizeof(float), NULL, 0, PA_SEEK_RELATIVE);
}

static void sink_underflow_cb(pa_stream* stream, void* userdata) {
    DBCPulseActiveSink* as = userdata;
    DBCPulseSystem* sys = as->system;
    DBCPulseSink* sink = dbc_stableArrayAt(&sys->sinks.devices, as->sinkid);
    if (!sink) { return; }

    dbc_logWrite(sys->log, DBC_LOGLEVEL_TRACE, "Device underflow: {strview}", sink->friendlyName);
}


// Methods

static ErrorCode dbc_pulseInit(DBCAudioSystem* s, DBCAudioContext* nullable ctx) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    if (!dbc_libIsLoadedPulse()) {
        if ((self->status = dbc_libLoadPulse())) {
            return self->status;
        }
    }

    self->sinks.maps = dbc_arrayInit(DBCPulseSinkMap, self->base.allocator);
    self->sinks.devices = dbc_stableArrayInit(DBCPulseSink, self->base.allocator);
    self->sinks.playbacks = dbc_stableArrayInit(DBCPulseActiveSink, self->base.allocator);

    dbc_logCreate("PULSE", DBC_CORE_LOG_LEVEL, &self->log);

    strbuf namebuf = dbc_strbufStack(4096);
    dbc_strbufAppendStrview(&namebuf, ctx && ctx->appName.len > 0 ? ctx->appName : dbc_strviewFromC("DBC"));

    if (!((self->mainloop = pa_threaded_mainloop_new()))) {
        dbc_logWrite(self->log, DBC_LOGLEVEL_ERROR, "Failed to create PA mainloop");
        return ERR_LIBRARY_CALL_FAIL;
    }

    self->api = pa_threaded_mainloop_get_api(self->mainloop);


    if (!((self->context = pa_context_new(self->api, namebuf.data)))) {
        dbc_logWrite(self->log, DBC_LOGLEVEL_ERROR, "Failed to create PA context");
        pa_threaded_mainloop_free(self->mainloop);
        return ERR_LIBRARY_CALL_FAIL;
    }

    pa_context_set_state_callback(self->context, context_state_cb, self);

    pa_threaded_mainloop_lock(self->mainloop);

    if (pa_threaded_mainloop_start(self->mainloop) < 0) {
        pa_threaded_mainloop_unlock(self->mainloop);
        pa_threaded_mainloop_free(self->mainloop);
        return ERR_LIBRARY_CALL_FAIL;
    }

    if (pa_context_connect(self->context, NULL, 0, NULL) < 0) {
        pa_threaded_mainloop_unlock(self->mainloop);
        pa_threaded_mainloop_stop(self->mainloop);
        pa_threaded_mainloop_free(self->mainloop);
        return ERR_LIBRARY_CALL_FAIL;
    }

    while (pa_context_get_state(self->context) != PA_CONTEXT_READY) {
        pa_threaded_mainloop_wait(self->mainloop);

        // Check if we failed instead of becoming ready
        pa_context_state_t state = pa_context_get_state(self->context);
        if (state == PA_CONTEXT_FAILED || state == PA_CONTEXT_TERMINATED) {
            pa_threaded_mainloop_unlock(self->mainloop);
            pa_threaded_mainloop_stop(self->mainloop);
            pa_threaded_mainloop_free(self->mainloop);
            return ERR_LIBRARY_CALL_FAIL;
        }
    }

    pa_threaded_mainloop_unlock(self->mainloop);
    return self->status;
}


static void dbc_pulseDeinit(DBCAudioSystem* s) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    for(ssize_t i = 0; i < self->sinks.maps.size; i++) {
        if (dbc_stableArrayContains(&self->sinks.playbacks, i)) {
            self->base.vtable.sinkClose((DBCAudioSystem*)self, i);
        }
    }

    dbc_arrayDeinit(&self->sinks.maps);
    dbc_stableArrayDeinit(&self->sinks.devices);
    dbc_stableArrayDeinit(&self->sinks.playbacks);

    if (self->context) {
        pa_context_disconnect(self->context);
        pa_context_unref(self->context);
        self->context = NULL;
    }

    if (self->mainloop) {
        pa_threaded_mainloop_stop(self->mainloop);
        pa_threaded_mainloop_free(self->mainloop);
        self->mainloop = NULL;
    }

    self->api = NULL;
}




static ErrorCode dbc_pulseSinkEnumerate(DBCAudioSystem* s, uint32_t* count, DBCAudioSink* nullable sinks) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    pa_threaded_mainloop_lock(self->mainloop);

    foreach(DBCPulseSink*, sink, &self->sinks.devices) {
        if (sink->open) {
            dbc_logWrite(self->log, DBC_LOGLEVEL_ERROR, "Can't re-enumerate devices while playback is active: {strview}", sink->friendlyName);
            pa_threaded_mainloop_unlock(self->mainloop);
            return ERR_INVALID_STATE;
        }
    }

    dbc_stableArrayClear(&self->sinks.devices);

    self->status = ERR_SUCCESS;

    pa_operation* op = pa_context_get_sink_info_list(self->context, sink_info_cb, self);
    if (!op) {
        pa_threaded_mainloop_unlock(self->mainloop);
        return ERR_LIBRARY_CALL_FAIL;
    }

    // Wait for enumeration to complete
    while (pa_operation_get_state(op) == PA_OPERATION_RUNNING) {
        pa_threaded_mainloop_wait(self->mainloop);
    }

    pa_operation_unref(op);
    pa_threaded_mainloop_unlock(self->mainloop);

    *count = self->sinks.devices.objCount;


    if (sinks) {
        for(size_t i = 0; i < self->sinks.devices.objCount; i++) {
            sinks[i] = self->sinks.devices.reverseIndices[i];
        }
    }

    return self->status;
}

static ErrorCode dbc_pulseSinkProperty(DBCAudioSystem* s, DBCAudioSink sink, uint32_t action, uint32_t property, ...) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    va_list args;
    va_start(args, property);

    ErrorCode code = ERR_SUCCESS;

    switch(property) {
        case DBC_AUDIO_PROPERTY_NAME:
            if (action == DBC_AUDIO_ACTION_GET) {
                DBCPulseSink* pulseSink = dbc_stableArrayAt(&self->sinks.devices, sink);
                if (!pulseSink) { code = ERR_NO_MATCH; goto end; }

                *va_arg(args, strview*) = pulseSink->friendlyName;
            }
            else {
                code = ERR_NOT_HANDLED;
            }
        break;
        case DBC_AUDIO_PROPERTY_LAYOUT:
            if (action == DBC_AUDIO_ACTION_GET) {
                DBCPulseSink* pulseSink = dbc_stableArrayAt(&self->sinks.devices, sink);
                if (!pulseSink) { code = ERR_NO_MATCH; goto end; }

                code = dbc_paLayoutToDBCLayout(pulseSink->channelMap, va_arg(args, DBCAudioLayout*));
            }
            else {
                code = ERR_NOT_HANDLED;
            }
        break;
        case DBC_AUDIO_PROPERTY_CALLBACK: {
            DBCPulseSink* pulseSink = dbc_stableArrayAt(&self->sinks.devices, sink);
            if (!pulseSink) { code = ERR_NO_MATCH; goto end; }

            DBCPulseSinkMap* map = dbc_arrayAt(&self->sinks.maps, pulseSink->mapIndex);
            if (!map) { code = ERR_NO_MATCH; goto end; }

            if (action == DBC_AUDIO_ACTION_GET) {
                *va_arg(args, DBCSinkCallback*) = pulseSink->callback;
            }
            else if (action == DBC_AUDIO_ACTION_SET) {
                if (pulseSink->open) { return ERR_INVALID_STATE; }

                map->callback = pulseSink->callback = va_arg(args, DBCSinkCallback);
            }
            else {
                code = ERR_NOT_HANDLED;
            }
            break;
        }
        default:
            code = ERR_NOT_SUPPORTED;
            break;
    }

end:
    va_end(args);
    return code;
}

static ErrorCode dbc_pulseSinkSetCallback(DBCAudioSystem* s, DBCAudioSink sink, DBCSinkCallback callback) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    DBCPulseSink* paSink = dbc_stableArrayAt(&self->sinks.devices, sink);
    if (!paSink) { return ERR_NO_MATCH; }

    if (paSink->open) { return ERR_IN_USE; }

    paSink->callback = callback;
    return ERR_SUCCESS;
}

static ErrorCode dbc_pulseSinkOpen(DBCAudioSystem* s, DBCAudioSink sink) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;
    ErrorCode code = ERR_SUCCESS;

    if (dbc_stableArrayContains(&self->sinks.playbacks, sink)) {
        return ERR_ALREADY_INIT;
    }

    DBCPulseSink* paSink = dbc_stableArrayAt(&self->sinks.devices, sink);
    if (!paSink) { return ERR_NO_MATCH; }
    if (!paSink->callback) { return ERR_INVALID_STATE; }

    DBCPulseActiveSink activeSink = {
        .system = self,
        .sinkid = sink,
        .channels = paSink->channelMap->channels,
        .callback = paSink->callback,
    };

    pa_sample_spec spec;

    pa_sample_spec_init(&spec);
    spec.format = PA_SAMPLE_FLOAT32LE;
    spec.rate = paSink->targetSampleRate == 0 ? paSink->spec->rate : paSink->targetSampleRate;
    spec.channels = paSink->channelMap->channels;

    pa_threaded_mainloop_lock(self->mainloop);

    if (!((activeSink.stream = pa_stream_new(self->context, "DBC stream", &spec, paSink->channelMap)))) {
        code = ERR_LIBRARY_CALL_FAIL;
        goto end;
    }

    if ((code = dbc_stableArrayInsert(&self->sinks.playbacks, sink, &activeSink))) {
        pa_stream_unref(activeSink.stream);
        goto end;
    }

    DBCPulseActiveSink* as = dbc_stableArrayAt(&self->sinks.playbacks, sink);
    DBC_ASSERT(as, "Something went real wrong");

    pa_stream_set_state_callback(as->stream, sink_state_cb, as);
    pa_stream_set_write_callback(as->stream, sink_write_cb, as);
    pa_stream_set_underflow_callback(as->stream, sink_underflow_cb, as);

    pa_buffer_attr bufferAttributes = {
        .maxlength = (uint32_t)-1,
        .tlength = (uint32_t)-1,
        .prebuf = (uint32_t)-1,
        .minreq = (uint32_t)-1,
        .fragsize = (uint32_t)-1
    };

    if (pa_stream_connect_playback(as->stream, paSink->deviceName.data, &bufferAttributes, PA_STREAM_ADJUST_LATENCY, NULL,NULL) < 0) {
        pa_stream_unref(as->stream);
        dbc_stableArrayRemove(&self->sinks.playbacks, sink);
        code = ERR_LIBRARY_CALL_FAIL;
        goto end;
    }

end:
    pa_threaded_mainloop_unlock(self->mainloop);
    paSink->open = code == ERR_SUCCESS;
    return code;
}

static void dbc_pulseSinkClose(DBCAudioSystem* s, DBCAudioSink sink) {
    DBCPulseSystem* self = (DBCPulseSystem*)s;

    DBCPulseSink* paSink = dbc_stableArrayAt(&self->sinks.devices, sink);
    if (!paSink || !paSink->open) { return; }

    DBCPulseActiveSink* activeSink = dbc_stableArrayAt(&self->sinks.playbacks, sink);

    pa_threaded_mainloop_lock(self->mainloop);
    pa_stream_disconnect(activeSink->stream);
    pa_stream_unref(activeSink->stream);
    pa_threaded_mainloop_unlock(self->mainloop);

    dbc_stableArrayRemove(&self->sinks.playbacks, sink);
    paSink->open = false;
}

DBCOptAudioSystem dbc_audioPulseCreate(DBCAllocator* a) {
    DBCPulseSystem* sys = dbc_alloc(a, sizeof(DBCPulseSystem));
    if (!sys) { return (DBCOptAudioSystem){ .code = ERR_ALLOC_FAIL }; }

    memset(sys, 0, sizeof(*sys));

    sys->base.allocator = a;
    sys->base.vtable = (DBCAudioSystemVtable){
        .init = dbc_pulseInit,
        .deinit = dbc_pulseDeinit,

        .enumerateSinks = dbc_pulseSinkEnumerate,
        .sinkProperty =  dbc_pulseSinkProperty,
        .sinkOpen = dbc_pulseSinkOpen,
        .sinkClose = dbc_pulseSinkClose
    };

    return (DBCOptAudioSystem) {
        .valid = true,
        .system = (DBCAudioSystem*)sys
    };
}

#else
DBCOptAudioSystem dbc_audioPulseCreate(DBCAllocator* a) {
    return (DBCOptAudioSystem){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
}
#endif
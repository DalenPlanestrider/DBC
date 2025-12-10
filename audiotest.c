#include "dbc/system/audio.h"
#include "dbc/util/entrypoint.h"
#include "dbc/system/time.h"
#include "dbc/math/math.h"
#include "dbc/core/log.h"

float state = 0.0f;
float step = 0.005f;

ErrorCode writeaudio(const DBCSinkCallbackInfo* cbinfo, DBCSinkBuffer* buffer) {
    for(size_t i = 0; i < buffer->requestedFrames; i++) {
        for(uint32_t c = 0; c < buffer->channels; c++) {
            buffer->data[i * buffer->channels + c] = 0.25f * dbc_sinf(state);
        }
        state += step;
    }

    buffer->writtenFrames = buffer->requestedFrames;

    step += 0.0001f;
    return ERR_SUCCESS;
}

ErrorCode dbc_main(int argc, const char* const * argv) {
    DBCOptAudioSystem osys = dbc_audioSystemCreate(NULL);
    if (!osys.valid) { return osys.code; }

    DBCAudioSystem* sys = osys.system;

    ErrorCode code = ERR_SUCCESS;

    uint32_t count = 0;
    if ((code = dbc_audioSystemEnumerateSinks(sys, &count, NULL))) {
        goto end;
    }

    DBCAudioSink sink;
    bool found = false;

    DBC_SCRATCH_PUSH();
    DBCAudioSink* sinks = dbc_alloc(dbc_scratchAllocator(), count * sizeof(DBCAudioSink));

    if ((code = dbc_audioSystemEnumerateSinks(sys, &count, sinks))) {
        goto end;
    }

    for(size_t i = 0; i < count; i++) {
        strview name;
        dbc_audioSystemGetSinkName(sys, sinks[i], &name);

        if (dbc_strequalCToStrview("USB Audio Speakers", &name)) {
            sink = sinks[i];
            found = true;
        }

        DBC_INFO("Sink: {strview}", name);
    }

    DBC_SCRATCH_POP();

    if (!found) {
        code = ERR_NO_MATCH;
        goto end;
    }

    if ((code = dbc_audioSystemSinkSetCallback(sys, sink, writeaudio))) {
        goto end;
    }

    DBCAudioLayout layout = {0};

    if ((code = dbc_audioSystemGetSinkLayout(sys, sink, &layout))) {
        goto end;
    }

    if ((code = dbc_audioSystemSinkOpen(sys, sink))) {
        goto end;
    }

    dbc_sleep(DBC_DURATION_SECONDS(10));

    dbc_audioSystemSinkClose(sys, sink);

end:
    dbc_audioSystemDestroy(sys);
    return code;
}

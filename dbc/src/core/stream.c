#include "dbc/core/stream.h"
#include "dbc/math/math.h"
#include "dbc/core/log.h"

CPPGUARD

DBCOptNumber dbc_streamRead(DBCOptStream* stream, void* data, size_t bytes) {
    PARAM_CHECK(stream && data && bytes > 0,
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!stream->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID}; }

    return stream->read(stream, data, bytes);
}

DBCOptNumber dbc_streamWrite(DBCOptStream* stream, const void* data, size_t bytes) {
    PARAM_CHECK(stream && data && bytes > 0,
        return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!stream->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID}; }

    return stream->write(stream, data, bytes);
}

DBCOptNumber dbc_streamSeek(DBCOptStream* stream, ssize_t offset, int whence) {
    PARAM_CHECK(stream, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS };)
    if (!stream->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return stream->seek(stream, offset, whence);
}

bool dbc_streamIsOpen(DBCOptStream* stream) {
    PARAM_CHECK(stream,
        return false;
    )

    if (!stream->valid) { return false; }

    return stream->isOpen(stream);
}

void dbc_streamClose(DBCOptStream* stream) {
    if (!stream) { return; }

    #if DBC_DEBUG
    if (!stream->close) {
        DBC_WARN("Stream is missing its close method - returning to prevent segfault, resources may be leaked. Should investigate this");
        return;
    }
    #endif
    
    if (!stream->valid) { return; }

    stream->close(stream);
}


static DBCOptNumber __dbc_dataStreamNullop(DBCOptStream* self, void* data, size_t max) {
    return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED };
}

static DBCOptNumber __dbc_dataStreamRead(DBCOptStream* self, void* data, size_t maxRead) {
    size_t toRead = MIN(maxRead, (self->data.buffer.length - self->data.buffer.pos));
    memcpy(data, ((uint8_t*)self->data.buffer.pointer) + self->data.buffer.pos, toRead);
    self->data.buffer.pos += toRead;
    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = toRead
    };
}

static DBCOptNumber __dbc_dataStreamWrite(DBCOptStream* self, const void* data, size_t maxWrite) {
    size_t toWrite = MIN(maxWrite, (self->data.buffer.length - self->data.buffer.pos));
    memcpy(((uint8_t*)self->data.buffer.pointer) + self->data.buffer.pos, data, toWrite);
    self->data.buffer.pos += toWrite;
    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = toWrite
    };
}

static void __dbc_dataStreamClose(DBCOptStream* self) {
    memset(self, 0, sizeof(*self));
}

static bool __dbc_dataStreamOpen(DBCOptStream* self) {
    return self->data.buffer.pos < self->data.buffer.length;
}


DBCOptStream dbc_dataReadStream(const void* data, size_t length) {
    return (DBCOptStream) {
        .valid = true,
        .data.buffer.pointer = (void*)data, // bit of a naughty cast, but the write op is disallowed on this stream
        .data.buffer.length = length,
        .read = __dbc_dataStreamRead,
        .write = (DBCOptNumber(*)(DBCOptStream*, const void*, size_t))__dbc_dataStreamNullop,
        .close = __dbc_dataStreamClose,
        .isOpen = __dbc_dataStreamOpen
    };
}

DBCOptStream dbc_dataWriteStream(void* buffer, size_t length) {
    return (DBCOptStream) {
        .valid = true,
        .data.buffer.pointer = buffer,
        .data.buffer.length = length,
        .read = __dbc_dataStreamNullop,
        .write = __dbc_dataStreamWrite,
        .close = __dbc_dataStreamClose,
        .isOpen = __dbc_dataStreamOpen
    };
}

DBCOptStream dbc_dataStream(void* buffer, size_t length, uint32_t flags) {

    return (DBCOptStream) {
        .valid = true,
        .flags = flags | DBC_STREAM_FLAG_SEEKABLE,
        .data.buffer.pointer = (void*)buffer, // bit of a naughty cast, but the write op is disallowed on this stream
        .data.buffer.length = length,
        .read = __dbc_dataStreamRead,
        .write = __dbc_dataStreamWrite,
        .close = __dbc_dataStreamClose,
        .isOpen = __dbc_dataStreamOpen
    };
}



CPPEND
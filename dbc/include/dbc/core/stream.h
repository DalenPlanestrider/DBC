#ifndef DBC_STREAM_H
#define DBC_STREAM_H

#include "dbc/core/core.h"
#include "dbc/core/optionals.h"
#include "dbc/core/allocator.h"

CPPGUARD

struct DBCOptStream;
typedef struct DBCOptStream DBCOptStream;

/** This stream supports read operations */
#define DBC_STREAM_FLAG_READABLE 0x01
/** This stream supports write operations */
#define DBC_STREAM_FLAG_WRITABLE 0x02
/** This stream supports seek operations */
#define DBC_STREAM_FLAG_SEEKABLE 0x04

#define DBC_SEEK_SET 0
#define DBC_SEEK_CUR 1
#define DBC_SEEK_END 2

/** The base API for streams, generic byte IO devices. */
struct DBCOptStream {
    bool valid;
    ErrorCode code;
    uint32_t flags;
    DBCAllocator* allocator;

    union {
        int fd;
        void* pointer;
        struct {
            void* pointer;
            uint64_t pos;
            uint64_t length;
        } buffer;
        struct {
            DBCOptStream* parent;
            bool owned;
        } parent;
    } data;

    DBCOptNumber (*read)(DBCOptStream* self, void* data, size_t bytes);
    DBCOptNumber (*write)(DBCOptStream* self, const void* data, size_t bytes);
    DBCOptNumber (*seek)(DBCOptStream* self, ssize_t pos, int whence);
    bool (*isOpen)(DBCOptStream* self);
    void (*close)(DBCOptStream* self);
};

/** Read an amount of bytes from the stream.
 * @param stream The stream to read from
 * @param data The location to write the bytes to
 * @param bytes The expected number of bytes to read
 * @reutrn The actual number of bytes read, OR an implementation-dependent error code
 */
DBCOptNumber dbc_streamRead(DBCOptStream* stream, void* data, size_t bytes);


/** Write an amount of bytes to the stream.
 * @param stream The stream to write to
 * @param data The location to read the bytes from
 * @param bytes The expected number of bytes to read
 * @reutrn The actual number of bytes written, OR an implementation-dependent error code
 */
DBCOptNumber dbc_streamWrite(DBCOptStream* stream, const void* data, size_t bytes);

/** Seek a stream.
* @param stream The stream to seek
* @param pos The numeric location to seek to
* @param whence The location the number is relative to, in [[DBC_SEEK_SET, DBC_SEEK_CUR, DBC_SEEK_END]]
*/
DBCOptNumber dbc_streamSeek(DBCOptStream* stream, ssize_t pos, int whence);

/** Check if a stream is open */
bool dbc_streamIsOpen(DBCOptStream* stream);

/** Close a stream. Safe to call repeatedly or on NULL streams. */
void dbc_streamClose(DBCOptStream* stream);

/** Create a memory data stream
* @param buffer The buffer to read and/or write to
* @param length How long the buffer is
* @param flags The operations to allow on the buffer (seeking always supported, but read/write are respected)
*/
DBCOptStream dbc_dataStream(void* buffer, size_t length, uint32_t flags);

/** Create a stream that only passes commands to another stream. Sometimes
* useful for reasons related to moving streams and pointers and such
* @param stream The stream to forward to
*/
DBCOptStream dbc_passthroughStream(DBCOptStream* stream);

#define dbc_streamValidRead(res) ((res).code == ERR_SUCCESS || (res).code == ERR_TRY_AGAIN)
#define dbc_streamValidClose(res) ((res).code == ERR_STREAM_CLOSED || (res).code == ERR_END_OF_STREAM)


CPPEND
#endif //DBC_STREAM_H

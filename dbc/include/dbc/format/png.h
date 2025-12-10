#ifndef DBC_PNG_H
#define DBC_PNG_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/system/file.h"

#define DBC_PNG_SIGNATURE 0x89504E470D0A1A0A

PACKED_STRUCT(DBCPNGHeader, {
    uint64_t signature;
});

PACKED_STRUCT(DBCPNGIHDR, {
    uint32_t width;
    uint32_t height;
    uint8_t bitDepth;
    uint8_t colorType;
    uint8_t compressionMethod;
    uint8_t filterMethod;
    uint8_t interlaceMethod;
});

#define DBC_PNG_IDHR_SIG 0x49484452
#define DBC_PNG_PLTE_SIG 0x504C5445
#define DBC_PNG_IDAT_SIG 0x49444154
#define DBC_PNG_IEND_SIG 0x49454E44

PACKED_STRUCT(DBCPNGChunkHeader, {
    uint32_t length;
    uint32_t type;
    // data occurs here
    // uint32_t crc;
});

typedef struct DBCPNGData {
    DBCAllocator* nullable allocator;
    void* data;
    size_t width, height, channels;
} DBCPNGData;

ErrorCode dbc_pngDecodePath(strview path, DBCPNGData* dataInOut);
ErrorCode dbc_pngDecodeFile(DBCOptFile* file, DBCPNGData* dataInOut);
ErrorCode dbc_pngDecodeStream(DBCOptStream* stream, DBCPNGData* dataInOut);
void dbc_pngDeinit(DBCPNGData* data);

#endif //DBC_PNG_H

#include "dbc/format/png.h"
#include "dbc/core/log.h"
#include "dbc/system/thread.h"

#define INTERNAL_IMPL 0

#if DBC_LIBRARY_STB_PRESENT
#include <stb_image.h>
#include <stdlib.h>

ErrorCode dbc_pngDecodePath(strview path, DBCPNGData* dataInOut) {
    PARAM_CHECK(!dbc_strviewEmpty(path) && dataInOut, return ERR_ILLEGAL_PARAMS; )

    ErrorCode code = ERR_SUCCESS;
    void* data = NULL;
    DBC_SCRATCH_PUSH();

    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());
    try(dbc_strbufAppend(&buf, path)) {
        goto end;
    }

    int x, y, channels;

    data = stbi_load(buf.data, &x, &y, &channels, 4);
    if (!data) {
        code = ERR_LIBRARY_CALL_FAIL;
        goto end;
    }

    size_t bytes = x * y * channels;

    if (!dataInOut->allocator) { dataInOut->allocator = dbc_globalAllocator(); }

    dataInOut->data = dbc_alloc(dataInOut->allocator, bytes);
    memcpy(dataInOut->data, data, bytes);

    dataInOut->width = x;
    dataInOut->height = y;
    dataInOut->channels = channels;

end:
    if (data) {
        free(data);
    }

    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_pngDecodeFile(DBCOptFile* file, DBCPNGData* dataInOut) {
    return dbc_pngDecodeStream(file, dataInOut);
}

ErrorCode dbc_pngDecodeStream(DBCOptStream* stream, DBCPNGData* dataInOut) {
    PARAM_CHECK(stream && dataInOut, return ERR_ILLEGAL_PARAMS; )
    if (!stream->valid) { return ERR_OPT_INVALID; }

    ErrorCode code = ERR_SUCCESS;
    void* data = NULL;
    DBC_SCRATCH_PUSH();

    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());
    size_t len = 0;

    char chunk[512];
    DBCOptNumber onum;

    do {
        onum = dbc_streamRead(stream, chunk, sizeof(chunk));

        if (onum.valid) {
            try(dbc_strbufAppendData(&buf, chunk, onum.val.size)) {
                goto end;
            }

            len += onum.val.size;
        }
    } while (dbc_streamValidRead(onum));

    int x, y, channels;

    data = stbi_load_from_memory((const stbi_uc*)buf.data, len, &x, &y, &channels, 4);
    if (!data) {
        code = ERR_LIBRARY_CALL_FAIL;
        goto end;
    }

    size_t bytes = x * y * channels;

    if (!dataInOut->allocator) { dataInOut->allocator = dbc_globalAllocator(); }

    dataInOut->data = dbc_alloc(dataInOut->allocator, bytes);
    memcpy(dataInOut->data, data, bytes);

    dataInOut->width = x;
    dataInOut->height = y;
    dataInOut->channels = channels;

end:
    if (data) {
        free(data);
    }

    DBC_SCRATCH_POP();
    return code;
}

void dbc_pngDeinit(DBCPNGData* data) {
    if (data && data->allocator) {
        dbc_free(data->allocator, data->data);
        memset(data, 0, sizeof(*data));
    }
}

#elif INTERNAL_IMPL
ErrorCode dbc_pngDecodePath(strview path, DBCPNGData* dataInOut) {
    DBCFileContext fctx = {
        .allocator = dataInOut->allocator
    };

    DBCOptFile file = dbc_fileOpen(path, "r", &fctx);
    if (!file.valid) { return file.code; }

    ErrorCode code = dbc_pngDecodeFile(&file, dataInOut);
    dbc_fileClose(&file);
    return code;
}

ErrorCode dbc_pngDecodeFile(DBCOptFile* file, DBCPNGData* dataInOut) {
    DBCPNGHeader header;
    DBCOptNumber num;

    if (!dataInOut->allocator) { dataInOut->allocator = dbc_globalAllocator(); }


    if (!(num = dbc_fileRead(file, &header, sizeof(header))).valid) { return num.code; }

    if (header.signature != DBC_PNG_SIGNATURE) {
        return ERR_FILE_WRONG_TYPE;
    }

    size_t index = 0;

    strbuf buffer = dbc_strbufInit(dataInOut->allocator);
    DBCPNGChunkHeader chunkHeader;

    do {
        DBC_SCRATCH_PUSH();

        if (!(num = dbc_fileRead(file, &chunkHeader, sizeof(chunkHeader))).valid) {
            DBC_SCRATCH_POP();
            return num.code;
        }

        switch(chunkHeader.type) {
            case DBC_PNG_IDHR_SIG: {
                if (index != 0) {
                    DBC_SCRATCH_POP();
                    return ERR_PARSE_FAIL;
                }

                DBCPNGIHDR ihdr;
                if (!(num = dbc_fileRead(file, &ihdr, sizeof(ihdr))).valid) {
                    DBC_SCRATCH_POP();
                    return num.code;
                }

                dataInOut->width = ihdr.width;
                dataInOut->height = ihdr.height;
                switch(ihdr.colorType) {
                    case 0: dataInOut->channels = 1; break;
                    case 2: dataInOut->channels = 3; break;
                    case 6: dataInOut->channels = 4; break;
                    case 3:
                    case 4:
                        DBC_SCRATCH_POP();
                        return ERR_NOT_IMPLEMENTED;
                    default:
                        DBC_SCRATCH_POP();
                        return ERR_PARSE_FAIL;
                }

                break;
            }
            case DBC_PNG_IDAT_SIG:
                // TODO: decompress and filter data, write to buffer
                break;
            case DBC_PNG_IEND_SIG:
                break;
            default:
                if (!(num = dbc_fileSeek(file, chunkHeader.length + 4, DBC_SEEK_CUR)).valid) {
                    DBC_SCRATCH_POP();
                    return num.code;
                }
                index++;
                continue;
        }

        uint32_t crc;
        if (!(num = dbc_fileRead(file, &crc, sizeof(crc))).valid) {
            DBC_SCRATCH_POP();
            return num.code;
        }

        index++;
    } while(chunkHeader.type != DBC_PNG_IEND_SIG);

    dataInOut->data = buffer.data;
    return ERR_SUCCESS;
}
#else
ErrorCode dbc_pngDecodePath(strview path, DBCPNGData* dataInOut) {
    return ERR_COMPILED_WITHOUT_SUPPORT;
}

ErrorCode dbc_pngDecodeFile(DBCOptFile* file, DBCPNGData* dataInOut) {
    return ERR_COMPILED_WITHOUT_SUPPORT;
}
#endif

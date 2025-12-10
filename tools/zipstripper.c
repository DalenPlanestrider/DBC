#include "dbc/util/entrypoint.h"
#include "dbc/experimental/zip.h"
#include "dbc/core/log.h"

DBCLog applog;

#define LOG_VERBOSE(...)   dbc_logWrite(applog, DBC_LOGLEVEL_VERBOSE,  __VA_ARGS__)
#define LOG_TRACE(...)     dbc_logWrite(applog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define LOG_INFO(...)      dbc_logWrite(applog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define LOG_WARN(...)      dbc_logWrite(applog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define LOG_ERROR(...)     dbc_logWrite(applog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define LOG_FATAL(...)     dbc_logWrite(applog, DBC_LOGLEVEL_FATAL, __VA_ARGS__); \

ErrorCode dbc_main(int argc, const char* const* argv) {
    ErrorCode code = ERR_SUCCESS;

    if ((code = dbc_logCreate("ZIPSTRIPPER", DBC_CORE_LOG_LEVEL, &applog))) {
        return code;
    }

    if (argc < 3) {
        LOG_ERROR("Usage: ./zipstripper [zip archive] [file]");
        LOG_INFO("Will extract the raw compressed bytes of the requested file, and save them as [file].raw");
        return ERR_ILLEGAL_PARAMS;
    }

    DBCOptZipArchive za = {0};
    DBCOptZipFile zf = {0};
    DBCOptFile f = {0};


    za = dbc_zipOpen(argv[1], NULL);
    if (!za.valid) {
        LOG_ERROR("Failed to open archive {char*}", argv[1]);
        code = za.code;
        goto fail;
    }

    DBCOptNumber fileCompressedSize = dbc_zipFileCompressedSize(&za, argv[2]);
    if (!fileCompressedSize.valid) {
        LOG_ERROR("Failed to size of file in zip {char*}", argv[2]);
        code = fileCompressedSize.code;
        goto fail;
    }

    zf = dbc_zipFileOpen(&za , argv[2], NULL);
    if (!zf.valid) {
        LOG_ERROR("Failed to open file in zip {char*}", argv[2]);
        code = zf.code;
        goto fail;
    }

    strview path = dbc_strviewFrom(argv[2]);
    strbuf writePath = dbc_strbufStack(4096);

    dbc_strviewShiftUntil(&path, &writePath, ".");
    dbc_strbufAppend(&writePath, ".raw");

    f = dbc_fileOpen(writePath.data, "wc", NULL);
    if (!f.valid) {
        LOG_ERROR("Failed to open file to write");
        code = f.code;
        goto fail;
    }

    size_t totalRead = 0;
    char chunk[512];

    do {
        DBCOptNumber amtRead = dbc_zipFileReadRaw(&zf, chunk, sizeof(chunk));
        if (!amtRead.valid) {
            LOG_ERROR("Failed to read chunk from zip");
            code = amtRead.code;
            goto fail;
        }

        DBCOptNumber written = dbc_fileWriteExact(&f, chunk, amtRead.val.size);
        if (!written.valid) {
            LOG_ERROR("Failed to write chunk to file");
            code = written.code;
            goto fail;
        }

        totalRead += amtRead.val.size;
    } while(totalRead < fileCompressedSize.val.size);

fail:
    if (f.valid) { dbc_fileClose(&f); }
    if (zf.valid) { dbc_zipFileClose(&zf); }
    if (za.valid) { dbc_zipClose(&za); }

    return code;
}

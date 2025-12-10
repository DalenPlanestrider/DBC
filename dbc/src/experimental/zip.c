#include "dbc/experimental/zip.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"
#include "dbc/math/algo.h"

#define EOCD32_HEADER 0x06054b50
#define EOCD64_HEADER 0x06064b50
#define CEN_HEADER 0x02014b50
#define LOC_HEADER 0x04034b50

PACKED_STRUCT(EOCDHeader32, {
    uint32_t signature;
    uint16_t diskNo;
    uint16_t centralDirDiskNo;
    uint16_t centralDirOnDisk;
    uint16_t centralDirTotal;
    uint32_t centralDirSize;
    uint32_t centralDirOffset;
    uint16_t cmmentLen;
});

typedef struct EOCD32 {
    EOCDHeader32 header;
    char* comment;
} EOCD32;


PACKED_STRUCT(EOCDHeader64, {
    uint32_t signature;
    uint16_t diskNo;
    uint16_t centralDirDiskNo;
    uint16_t centralDirOnDisk;
    uint16_t centralDirTotal;
    uint32_t centralDirSize;
    uint32_t centralDirOffset;
    uint16_t cmmentLen;
});

typedef struct EOCD64 {
    EOCDHeader64 header;
    char* comment;
} EOCD64;


typedef struct EOCD {
    bool is64Bit;

    union {
        EOCD32 eocd32;
        EOCD64 eocd64;
    } data;
} EOCD;

PACKED_STRUCT(CEN32Header, {
    uint32_t signature;
    uint16_t versionMadeBy;
    uint16_t versionNeeded;
    uint16_t bitflag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
    uint16_t fileCommentLen;
    uint16_t diskFileStart;
    uint16_t internalFileAttribs;
    uint32_t externalFileAttribs;
    uint32_t localHeaderRelativeOffset;
});

typedef struct CEN32 {
    CEN32Header header;
    char* fileName;
    char* extra;
    char* comment;
} CEN32;


PACKED_STRUCT(CEN64Header, {
    uint32_t signature;
    uint16_t versionMadeBy;
    uint16_t versionNeeded;
    uint16_t bitflag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
    uint16_t fileCommentLen;
    uint16_t diskFileStart;
    uint16_t internalFileAttribs;
    uint32_t externalFileAttribs;
    uint32_t localHeaderRelativeOffset;
});

typedef struct CEN64 {
    CEN64Header header;
    char* fileName;
    char* extra;
    char* comment;
} CEN64;

typedef struct CEN {
    bool is64Bit;

    union {
        CEN32 cen32;
        CEN64 cen64;
    } data;
} CEN;

PACKED_STRUCT(LOC32Header, {
    uint32_t signature;
    uint16_t versionNeededToExtract;
    uint16_t bitFlag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
});

PACKED_STRUCT(LOC64Header, {
    uint32_t signature;
    uint16_t versionNeededToExtract;
    uint16_t bitFlag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
});

typedef struct LOC32 {
    LOC32Header header;
    char* fileName;
    char* extra; 
} LOC32;


typedef struct LOC64 {
    LOC64Header header;
    char* fileName;
    char* extra; 
} LOC64;

typedef struct LOC {
    bool is64Bit;

    union {
        LOC32 loc32;
        LOC64 loc64;
    } data;
} LOC;

typedef struct ZipArchive {
    DBCAllocator* allocator;
    DBCOptFile systemFile;
    bool is64Bit;
    EOCD eocd;
    CEN* cens;
    size_t cenCount;
    size_t fileOffset;
} ZipArchive;

typedef struct ZipFile {
    ZipArchive* parentArchive;
    DBCOptFile* file;
    CEN* cen;
    LOC loc;
    size_t fileLoc;
    size_t filePos;
    size_t fileMaxPos;

    DBCOptStream rawZipStream;

    bool isCompressed;
    DBCOptStream decompressionStream;
} ZipFile;


static void __dbc_zipArchiveDeinit(ZipArchive* archive) {
    dbc_fileClose(&archive->systemFile);
    dbc_free(archive->allocator, archive->cens);
    dbc_free(archive->allocator, archive);
}







DBCOptZipArchive dbc_zipOpen(strview path, DBCZipContext* nullable ctx) {
    PARAM_CHECK(!dbc_strviewEmpty(path), return (DBCOptZipArchive){ .code = ERR_ILLEGAL_PARAMS}; );

    if (!dbc_fileExists(path)) { return (DBCOptZipArchive){ .code = ERR_FILE_NOT_FOUND }; }

    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    ErrorCode code;

    ZipArchive* archive = dbc_alloc(a, sizeof(ZipArchive));
    if (!archive) {
        return (DBCOptZipArchive){ .code = ERR_ALLOC_FAIL };
    }


    memset(archive, 0, sizeof(*archive));
    archive->allocator = a;

    const ssize_t fileSize = (ssize_t)dbc_fileSize(path);

    DBCFileContext fctx = {
        .allocator = a
    };


    archive->systemFile = dbc_fileOpen(path, "r", &fctx);
    if (!archive->systemFile.valid) {
        code = archive->systemFile.code;
        goto zipfail;
    }

    // Search backward through the file for the EOCD. Complex,
    // because it does it in chunks for efficiency, and has to
    // handle files of various sizes, including those smaller
    // than the chunk size
    #define CHUNK_SIZE 1024
    char checkBuffer[CHUNK_SIZE];

    const int32_t sig1 = EOCD32_HEADER;
    const int32_t sig2 = EOCD64_HEADER;

    const ssize_t chunkCount = (fileSize + CHUNK_SIZE - 1) / CHUNK_SIZE;

    ssize_t filePos;

    for(ssize_t i = 0; i < chunkCount; i++) {
        ssize_t chunkSize, offset;

        if (i == chunkCount - 1) {
            offset = 0;
            chunkSize = (fileSize < CHUNK_SIZE) ? fileSize : fileSize % CHUNK_SIZE;
            if (chunkSize == 0) { chunkSize = CHUNK_SIZE; }
        }
        else {
            offset = fileSize - (i + 1) * CHUNK_SIZE;
            chunkSize = CHUNK_SIZE;
        }

        DBCOptNumber loc = dbc_fileSeek(&archive->systemFile, offset, DBC_SEEK_SET);
        if (!loc.valid) { code = loc.code; goto zipfail; }

        DBCOptNumber read = dbc_fileRead(&archive->systemFile, checkBuffer, chunkSize);
        if (!read.valid) { code = loc.code; goto zipfail; }

        for(ssize_t j = chunkSize - sizeof(sig1); j >= 0; j--) {
            const char* start = checkBuffer + j;

            if (memcmp(start, &sig1, sizeof(sig1)) == 0 || memcmp(start, &sig2, sizeof(sig2)) == 0) {
                filePos = offset + j;
                goto eocd_found;
            }
        }
    }
    #undef CHUNK_SIZE

    code = ERR_FILE_WRONG_TYPE;
    goto zipfail;

eocd_found:
    {}

    DBCOptNumber loc = dbc_fileSeek(&archive->systemFile, filePos, DBC_SEEK_SET);
    if (!loc.valid) { code = loc.code; goto zipfail; }

    int32_t sig = 0;
    dbc_fileRead(&archive->systemFile, &sig, sizeof(sig));

    if (sig == EOCD32_HEADER) {
        loc = dbc_fileSeek(&archive->systemFile, filePos, DBC_SEEK_SET);
        if (!loc.valid) { code = loc.code; goto zipfail; }

        dbc_fileRead(&archive->systemFile, &archive->eocd.data.eocd32.header, sizeof(archive->eocd.data.eocd32.header));

        if (archive->eocd.data.eocd32.header.cmmentLen > 0) {
            archive->eocd.data.eocd32.comment = dbc_alloc(a, archive->eocd.data.eocd32.header.cmmentLen + 1);
            if (!archive->eocd.data.eocd32.comment) {
                code = ERR_ALLOC_FAIL;
                goto zipfail;
            }

            dbc_fileRead(&archive->systemFile, archive->eocd.data.eocd32.comment, archive->eocd.data.eocd32.header.cmmentLen);
            archive->eocd.data.eocd32.comment[archive->eocd.data.eocd32.header.cmmentLen] = '\0';
        }
    }
    else if (sig == EOCD64_HEADER) {
        archive->eocd.is64Bit = true;
        DBC_ASSERT(false, "64 bit zip not implemented");
    }
    else {
        code = ERR_LOGIC_TRAP;
        goto zipfail;
    }

    archive->is64Bit = archive->eocd.is64Bit;


    loc = dbc_fileSeek(&archive->systemFile, archive->eocd.data.eocd32.header.centralDirOffset, DBC_SEEK_SET);
    if (!loc.valid) { code = loc.code; goto zipfail; }

    archive->cenCount = archive->eocd.data.eocd32.header.centralDirTotal;
    archive->cens = dbc_alloc(a, sizeof(CEN) * archive->cenCount);
    if (!archive->cens) { code = ERR_ALLOC_FAIL; goto zipfail; }

    memset(archive->cens, 0, sizeof(CEN) * archive->cenCount);

    for(size_t i = 0; i < archive->cenCount; i++) {
        CEN* cen = &archive->cens[i];
        cen->is64Bit = archive->eocd.is64Bit;

        if (!archive->eocd.is64Bit) {
            dbc_fileRead(&archive->systemFile, &cen->data.cen32.header, sizeof(cen->data.cen32.header));
            CEN32* c32 = &cen->data.cen32;

            if (c32->header.signature != CEN_HEADER) {
                code = ERR_INVALID_STATE;
                goto zipfail;
            }

            if (c32->header.fileNameLen > 0) {
                c32->fileName = dbc_alloc(a, c32->header.fileNameLen + 1);
                if(!c32->fileName) { code = ERR_ALLOC_FAIL; goto zipfail; }

                dbc_fileRead(&archive->systemFile, c32->fileName, c32->header.fileNameLen);
                c32->fileName[c32->header.fileNameLen] = '\0';
            }

            if (c32->header.extraFieldLen > 0) {
                c32->extra = dbc_alloc(a, c32->header.extraFieldLen + 1);
                if(!c32->extra) { code = ERR_ALLOC_FAIL; goto zipfail; }

                dbc_fileRead(&archive->systemFile, c32->extra, c32->header.extraFieldLen);
                c32->extra[c32->header.extraFieldLen] = '\0';
            }

            if (c32->header.fileCommentLen > 0) {
                c32->comment = dbc_alloc(a, c32->header.fileCommentLen + 1);
                if(!c32->comment) { code = ERR_ALLOC_FAIL; goto zipfail; }

                dbc_fileRead(&archive->systemFile, c32->comment, c32->header.fileCommentLen);
                c32->comment[c32->header.fileCommentLen] = '\0';
            }
        }
        else {
            DBC_ASSERT(false, "64 bit zip not implemented");
        }
    }

    // Set to beginning of file to make the position tracking accurate
    dbc_fileSeek(&archive->systemFile, 0, DBC_SEEK_SET);

    return (DBCOptZipArchive){ 
        .valid = true,
        .archive = archive
    };

zipfail:
    __dbc_zipArchiveDeinit(archive);
    return (DBCOptZipArchive){ .code = code };
}

void dbc_zipClose(DBCOptZipArchive* zip) {
    if (zip->valid) {
        __dbc_zipArchiveDeinit((ZipArchive*)zip->archive);
        memset(zip, 0, sizeof(*zip));
    }
}





/*
static void __dbc_zipFileClose(DBCOptStream* stream) {
    if (stream->valid) {
        ZipFile* zf = (ZipFile*)stream->data.pointer;

        dbc_free(zf->parentArchive->allocator, zf);
        stream->valid = false;
    }
}

static bool __dbc_zipFileIsOpen(DBCOptStream* stream) {
    return stream->valid;
}

static DBCOptNumber __dbc_zipFileWrite(DBCOptStream* stream, const void* buf, size_t bytes) {
    return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED };
}

static DBCOptNumber __dbc_zipFileRead(DBCOptStream* stream, void* buf, size_t bytes) {
    if (!stream->valid) {
        return (DBCOptNumber){ .code = ERR_STREAM_CLOSED };
    }
    
    ZipFile* zf = (ZipFile*)stream->data.pointer;
    ZipArchive* za = zf->parentArchive;

    size_t requiredOffset = zf->fileLoc + zf->filePos;

    if (za->fileOffset != requiredOffset) {
        DBCOptNumber loc = dbc_fileSeek(&za->systemFile, requiredOffset, DBC_SEEK_SET);
        if (!loc.valid) { return (DBCOptNumber){ .code = loc.code }; }
        DBC_INFO("Seeking to byte {size_t} in zip archive", loc.val.size);
        za->fileOffset = requiredOffset;
    }

    size_t fileRemain = zf->fileMaxPos - zf->filePos;

    if (fileRemain == 0) {
        return (DBCOptNumber){ .code = ERR_END_OF_STREAM };
    }

    size_t toRead = MIN(fileRemain, bytes);

    DBCOptNumber ret = dbc_fileRead(&za->systemFile, buf, toRead);
    if (ret.valid) {
        zf->filePos += ret.val.size;
        za->fileOffset += ret.val.size;
    }

    return ret;
}
*/

static ErrorCode __dbc_zipFileReadLoc(ZipFile* zf) {
    ZipArchive* za = zf->parentArchive;

    zf->loc.is64Bit = zf->cen->is64Bit;

    if (!zf->loc.is64Bit) {
        DBCOptNumber seekloc = dbc_fileSeek(
            &za->systemFile,
            zf->cen->data.cen32.header.localHeaderRelativeOffset,
            DBC_SEEK_SET
        );

        if (!seekloc.valid) { return seekloc.code; }

        DBCOptNumber read = dbc_fileRead(&za->systemFile, &zf->loc.data.loc32.header, sizeof(zf->loc.data.loc32.header));
        if (!read.valid) { return read.code; }

        if (zf->loc.data.loc32.header.signature != LOC_HEADER) {
            return ERR_INVALID_STATE;
        }

        if (zf->loc.data.loc32.header.fileNameLen > 0) {
            zf->loc.data.loc32.fileName = dbc_alloc(za->allocator, zf->loc.data.loc32.header.fileNameLen + 1);
            if (!zf->loc.data.loc32.fileName) { return ERR_ALLOC_FAIL; }

            read = dbc_fileRead(&za->systemFile, zf->loc.data.loc32.fileName, zf->loc.data.loc32.header.fileNameLen);
            zf->loc.data.loc32.fileName[zf->loc.data.loc32.header.fileNameLen] = '\0';
        } 

        if (zf->loc.data.loc32.header.extraFieldLen > 0) {
            zf->loc.data.loc32.extra = dbc_alloc(za->allocator, zf->loc.data.loc32.header.extraFieldLen + 1);
            if (!zf->loc.data.loc32.extra) { return ERR_ALLOC_FAIL; }

            read = dbc_fileRead(&za->systemFile, zf->loc.data.loc32.extra, zf->loc.data.loc32.header.extraFieldLen);
            zf->loc.data.loc32.extra[zf->loc.data.loc32.header.extraFieldLen] = '\0';
        } 
    }
    else {
        DBC_ASSERT(false, "64 bit loc");
    }

    return ERR_SUCCESS;
}

static void __dbc_zipFileClose(DBCOptStream* stream) {
    if (stream->valid) {
        ZipFile* zf = stream->data.pointer;

        if (zf->isCompressed) {
            dbc_streamClose(&zf->decompressionStream);
        }

        dbc_free(zf->parentArchive->allocator, zf);
        stream->valid = false;
    }
}

static bool __dbc_zipFileIsOpen(DBCOptStream* stream) {
    return stream->valid;
}

static DBCOptNumber __dbc_zipFileWrite(DBCOptStream* stream, const void* buf, size_t bytes) {
    return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED };
}

static DBCOptNumber __dbc_zipFileRawRead(DBCOptStream* self, void* buf, size_t bytes) {
    if (!self->valid) { return (DBCOptNumber){ .code = ERR_STREAM_CLOSED }; }

    ZipFile* zf = self->data.pointer;
    ZipArchive* za = zf->parentArchive;

    ssize_t requiredOffset = zf->fileLoc + zf->filePos;

    if (za->fileOffset != requiredOffset) {
        DBCOptNumber loc = dbc_fileSeek(&za->systemFile, requiredOffset, DBC_SEEK_SET);
        if (!loc.valid) { return (DBCOptNumber){ .code = loc.code }; }
        DBC_TRACE("Seeking to byte {size_t} in zip archive", loc.val.size);

        char bytes[4];

        dbc_fileRead(&za->systemFile, bytes, sizeof(bytes));
        loc = dbc_fileSeek(&za->systemFile, requiredOffset, DBC_SEEK_SET);
        if (!loc.valid) { return (DBCOptNumber){ .code = loc.code }; }

        DBC_TRACE("First four bytes of the zip: {uint8_t:x} {uint8_t:x} {uint8_t:x} {uint8_t:x}", bytes[0], bytes[1], bytes[2], bytes[3]);

        za->fileOffset = requiredOffset;
    }

    size_t fileRemain = zf->fileMaxPos - zf->filePos;

    if (fileRemain == 0) {
        return (DBCOptNumber){ .code = ERR_END_OF_STREAM };
    }

    size_t toRead = MIN(fileRemain, bytes);

    DBCOptNumber ret = dbc_fileRead(&za->systemFile, buf, toRead);
    if (ret.valid) {
        zf->filePos += ret.val.size;
        za->fileOffset += ret.val.size;
    }

    return ret;
}





static DBCOptNumber __dbc_zipFileRead(DBCOptStream* self, void* buf, size_t bytes) {
    ZipFile* zf = self->data.pointer;

    if (zf->isCompressed) {
        return dbc_streamRead(&zf->decompressionStream, buf, bytes);
    }
    else {
        return __dbc_zipFileRawRead(self, buf, bytes);
    }
}

DBCOptZipFile dbc_zipFileOpen(DBCOptZipArchive* zip, const char* path, DBCZipContext* nullable ctx) {
    PARAM_CHECK(zip && path && path[0] != '\0', return (DBCOptZipFile){ .code = ERR_ILLEGAL_PARAMS }; )
    if (!zip->valid) { return (DBCOptZipFile){ .code = ERR_OPT_INVALID }; }

    ZipArchive* za = zip->archive;
    CEN* fileCen = NULL;

    for(size_t i = 0; i < za->cenCount; i++) {
        CEN* cen = &za->cens[i];
        const char* cenPath = cen->is64Bit ? cen->data.cen64.fileName : cen->data.cen32.fileName;

        if (dbc_strequalCToC(path, cenPath)) {
            fileCen = cen;
            break;
        }
    }

    if (fileCen == NULL) {
        return (DBCOptZipFile){ .code = ERR_FILE_NOT_FOUND };
    }

    ZipFile* zf = dbc_alloc(za->allocator, sizeof(ZipFile));
    if (!zf) {
        return (DBCOptZipFile){ .code = ERR_ALLOC_FAIL };
    }

    memset(zf, 0, sizeof(*zf));


    zf->parentArchive = za;
    zf->cen = fileCen;
    zf->file = &zf->parentArchive->systemFile;

    ErrorCode code;

    if ((code = __dbc_zipFileReadLoc(zf))) {
        dbc_free(za->allocator, zf);
        return (DBCOptZipFile){ .code = code };
    }

    size_t locSize = 0;

    if (!zf->loc.is64Bit) {
        locSize = sizeof(zf->loc.data.loc32.header);
        locSize += zf->loc.data.loc32.header.fileNameLen;
        locSize += zf->loc.data.loc32.header.extraFieldLen;
    }
    else {
        DBC_ASSERT(false, "loc64 offset math");
    }

    zf->fileLoc = zf->cen->is64Bit ?
        zf->cen->data.cen64.header.localHeaderRelativeOffset + locSize :
        zf->cen->data.cen32.header.localHeaderRelativeOffset + locSize;

    zf->fileMaxPos = zf->cen->is64Bit ?
        zf->cen->data.cen64.header.compressedSize :
        zf->cen->data.cen32.header.compressedSize;


    zf->isCompressed = zf->loc.is64Bit ?
        zf->loc.data.loc64.header.compressionMethod != 0 :
        zf->loc.data.loc32.header.compressionMethod != 0;

    zf->rawZipStream = (DBCOptStream){
        .valid = true,
        .flags = DBC_STREAM_FLAG_READABLE,
        .data.pointer = zf,
        .close = __dbc_zipFileClose,
        .isOpen = __dbc_zipFileIsOpen,
        .write = __dbc_zipFileWrite,
        .read = __dbc_zipFileRawRead
    };


    if (zf->isCompressed) {
        DBCDeflateContext dctx = {
            .alloc = za->allocator,
        };

        zf->decompressionStream = dbc_deflateDecompress(&zf->rawZipStream, &dctx);

        if (!zf->decompressionStream.valid) {
            code = zf->decompressionStream.code;
            dbc_free(za->allocator, zf);
            return (DBCOptZipFile){ .code = code };
        }
    }

    return (DBCOptZipFile){
        .valid = true,
        .flags = DBC_STREAM_FLAG_READABLE,
        .data.pointer = zf,
        .read = __dbc_zipFileRead,
        .close = __dbc_zipFileClose,
        .isOpen = __dbc_zipFileIsOpen,
        .write = __dbc_zipFileWrite,
    };
}

void dbc_zipFileClose(DBCOptZipFile* file) {
    if (file && file->valid) {
        file->close(file);
    }
}

DBCOptNumber dbc_zipFileRead(DBCOptZipFile* file, void* buf, size_t maxBytes) {
    PARAM_CHECK(file, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS}; );
    if (!file->valid) {return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    return file->read(file, buf, maxBytes);
}

DBCOptNumber dbc_zipFileReadRaw(DBCOptZipFile* file, void* buf, size_t maxBytes) {
    PARAM_CHECK(file, return (DBCOptNumber){ .code = ERR_ILLEGAL_PARAMS}; );
    if (!file->valid) {return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    // TODO: fix this stupid work around
    ZipFile* zf = file->data.pointer;
    bool isComp = zf->isCompressed;
    zf->isCompressed = false;

    DBCOptNumber ret = file->read(file, buf, maxBytes);
    zf->isCompressed = isComp;

    return ret;
}

bool dbc_zipContains(DBCOptZipArchive* zip, const char* path) {
    PARAM_CHECK(zip && path, return false; );

    if (!zip->valid) { return false; }

    ZipArchive* archive = zip->archive;

    for(size_t i = 0; i < archive->cenCount; i++) {
        CEN* cen = &archive->cens[i];
        const char* cenPath = cen->is64Bit ? cen->data.cen64.fileName : cen->data.cen32.fileName;

        if (dbc_strequalCToC(path, cenPath)) {
            return true;
        }
    }

    return false;
}

DBCOptNumber dbc_zipFileSize(DBCOptZipArchive* zip, const char* path) {
    if (!zip->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    ZipArchive* archive = zip->archive;

    for(size_t i = 0; i < archive->cenCount; i++) {
        CEN* cen = &archive->cens[i];
        const char* cenPath = cen->is64Bit ? cen->data.cen64.fileName : cen->data.cen32.fileName;

        if (dbc_strequalCToC(path, cenPath)) {
            return (DBCOptNumber){
                .valid = true,
                .type = DBC_NUMBER_SIZE,
                .val.size = cen->is64Bit ?
                    cen->data.cen64.header.uncompressedSize : 
                    cen->data.cen32.header.uncompressedSize,
            };
        }
    }

    return (DBCOptNumber){ .code = ERR_FILE_NOT_FOUND };
}

DBCOptNumber dbc_zipFileCompressedSize(DBCOptZipArchive* zip, const char* path) {
    if (!zip->valid) { return (DBCOptNumber){ .code = ERR_OPT_INVALID }; }

    ZipArchive* archive = zip->archive;

    for(size_t i = 0; i < archive->cenCount; i++) {
        CEN* cen = &archive->cens[i];
        const char* cenPath = cen->is64Bit ? cen->data.cen64.fileName : cen->data.cen32.fileName;

        if (dbc_strequalCToC(path, cenPath)) {
            return (DBCOptNumber){
                .valid = true,
                .type = DBC_NUMBER_SIZE,
                .val.size = cen->is64Bit ?
                    cen->data.cen64.header.compressedSize :
                    cen->data.cen32.header.compressedSize,
            };
        }
    }

    return (DBCOptNumber){ .code = ERR_FILE_NOT_FOUND };
}


#if 0

#define EOCD32_HEADER 0x06054b50
#define EOCD64_HEADER 0x06064b50
#define CEN_HEADER 0x02014b50
#define LOC_HEADER 0x04034b50

#define EOCD_CHUNK_SIZE 512

ErrorCode findZipEOCD(DBCOptFile* file, size_t* locationOut, bool* is64Out) {
    if (file->code != ERR_SUCCESS) { return ERR_ILLEGAL_PARAMS; }

    static const uint32_t HEAD32 = EOCD32_HEADER;
    static const uint32_t HEAD64 = EOCD64_HEADER;
    char chunk[EOCD_CHUNK_SIZE];
    ErrorCode code;
    DBCOptNumber fileSize;
    size_t fileRemain;
    size_t chunkIndex = 0;
    size_t readIndex = 0;
    size_t filePos;
    size_t amtRead;
    size_t rewindAmt = 0;

    // While technically possible to preserve the bytes in the chunk itself,
    // this gets complex if fileRead reads an amount that is not CHUNK_SIZE-3
    char copyBuf[3];
    memset(copyBuf, 0, sizeof(copyBuf));

    fileSize = dbc_fileSeek(file, 0, DBC_SEEK_END);
    //if (fileSize == -1) { return ERR_CASCADING; }
    fileRemain = fileSize;

    while((EOCD_CHUNK_SIZE * chunkIndex) < MIN(fileSize, 70000) && fileRemain > 0) {
        chunkIndex++;
        filePos = dbc_fileSeek(file, MIN(fileSize, chunkIndex * EOCD_CHUNK_SIZE) * -1, DBC_SEEK_END);
        if (filePos == 0) { return ERR_CASCADING; }

        if ((code = dbc_fileRead(file, chunk, MIN(EOCD_CHUNK_SIZE - 3, fileRemain), &amtRead)) != ERR_SUCCESS) {
            return code;
        }

        fileRemain -= amtRead;

        memcpy(chunk + amtRead, copyBuf, 3);

        for(int64_t i = amtRead; i >= 0; i--) {
            if (memcmp(&HEAD32, &chunk[i], 4) == 0)  {
                *is64Out = false;
                *locationOut = fileSize - rewindAmt;
                return ERR_SUCCESS;
            }
            else if (memcmp(&HEAD64, &chunk[i], 4) == 0)  {
                *is64Out = true;
                *locationOut = fileSize - rewindAmt;
                return ERR_SUCCESS;
            }
            rewindAmt++;
        }

        if (amtRead >= 3) {
            memcpy(copyBuf, chunk, 3);
        }
        else {
            break;
        }
    }

    return ERR_NO_MATCH;
}

PACKED_STRUCT(EOCDHeader32_t {
    uint32_t signature;
    uint16_t diskNo;
    uint16_t centralDirDiskNo;
    uint16_t centralDirOnDisk;
    uint16_t centralDirTotal;
    uint32_t centralDirSize;
    uint32_t centralDirOffset;
    uint16_t cmmentLen;
} EOCDHeader32);

typedef struct EOCD32_t {
    EOCDHeader32 header;
    char* comment;
} EOCD32;

PACKED_STRUCT(EOCDHeader64_t {
    uint32_t signature;
    uint64_t eocdSize; // minus 12 for some reason
    uint16_t versionMadeBy;
    uint16_t versionNeededExtract;
    uint32_t diskNo;
    uint32_t centralDirDiskNo;
    uint64_t centralDirOnDisk;
    uint64_t centralDirTotal;
    uint64_t centralDirSizeBytes;
    uint64_t centralDirOffset;
} EOCDHeader64);

typedef struct EOCD64_t {
    EOCDHeader32 header;
    char* comment;
} EOCD64;

PACKED_STRUCT(CENHeader_t {
    uint32_t signature;
    uint16_t versionMadeBy;
    uint16_t versionNeeded;
    uint16_t bitflag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
    uint16_t fileCommentLen;
    uint16_t diskFileStart;
    uint16_t internalFileAttribs;
    uint32_t externalFileAttribs;
    uint32_t localHeaderRelativeOffset;
} CENHeader);

typedef struct CEN_t {
    CENHeader header;
    char* fileName;
    char* extra;
    char* comment;
} CEN;


PACKED_STRUCT(Z64Extra_t {
    uint16_t headerID;
    uint16_t fieldChunkSize;
    uint64_t uncompressedSize;
    uint64_t compressedSize;
    uint64_t localHeaderOffset;
    uint32_t diskFileStart;
} Z64Extra);

typedef struct CEN64_t {
    CENHeader header;
    char* fileName;
    char* extra;
    char* comment;
    bool extraFieldsPresent;
    Z64Extra extraFields;
} CEN64;

PACKED_STRUCT(LOCHeader_t {
    uint32_t signature;
    uint16_t versionNeededToExtract;
    uint64_t bitFlag;
    uint16_t compressionMethod;
    uint16_t lastModTime;
    uint16_t lastModDate;
    uint32_t crc32;
    uint32_t compressedSize;
    uint32_t uncompressedSize;
    uint16_t fileNameLen;
    uint16_t extraFieldLen;
} LOCHeader);

typedef struct LOC_t {
    LOCHeader header;
    char* fileName;
    char* extra;
} LOC;

typedef struct LOC64_t {
    LOCHeader header;
    char* name;
    char* extra;
    bool extraFieldsPresent;
    Z64Extra extraFields;
} LOC64;

typedef struct DBCZipInfo_t {
    DBCOptFile sysfile;
    DBCAllocator* allocator;
    bool is64Bit;
    size_t eocdStart;
    size_t cenStart;
    size_t cenCount;
    size_t cenLoaded; // a -1 indicates the file is loaded in cenInMemory=false, and you have to read the file each time
    size_t filesOpen;

    union {
        EOCD32 eocd32;
        EOCD64 eocd64;
    };

    union {
        CEN* cens;
        CEN64* cen64s;
    };
} DBCZipInfo;

typedef struct DBCZipFileInfo_t {
    DBCZipInfo* parentArchive;

    char* dataBuffer;
    size_t dataBufferSize;
    size_t dataBufferIndex;

    uint16_t* huffmanTable;
    size_t huffmanTableSize;

    bool is64bit;
    size_t fileOffset;
    size_t remainingData;
    bool ownsCENPtrs;

    union {
        CEN cen;
        CEN64 cen64;
    };

    union {
        LOC loc;
        LOC64 loc64;
    };
} DBCZipFileInfo;


static ErrorCode readOptionalField(DBCOptFile file, size_t fieldLen, DBCAllocator* alloc, void** fieldOut) {
    if (file.code != ERR_SUCCESS || !alloc || !fieldOut) { return ERR_ILLEGAL_PARAMS; }

    if (fieldLen == 0) { *fieldOut = NULL; return ERR_SUCCESS; }

    ErrorCode code;
    size_t amtRead;
    char* mem = dbc_alloc(alloc, fieldLen + 1);
    if (!mem) { return ERR_ALLOC_FAIL; }

    if ((code = dbc_fileRead(file, mem, fieldLen, &amtRead)) != ERR_SUCCESS) { return code; }
    mem[fieldLen] = '\0';
    *fieldOut = mem;

    return ERR_SUCCESS;
}


static ErrorCode readOneLOC(DBCOptFile file, DBCAllocator* alloc, LOC* locOut) {
    if (file.code != ERR_SUCCESS || !alloc || !locOut) { return ERR_ILLEGAL_PARAMS; }

    ErrorCode code;
    size_t amtRead;
    LOCHeader* head = &locOut->header;

    memset(locOut, 0, sizeof(LOC));

    if ((code = dbc_fileRead(file, head, sizeof(LOCHeader), &amtRead)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = readOptionalField(file, head->fileNameLen, alloc, (void**)&locOut->fileName)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = readOptionalField(file, head->extraFieldLen, alloc, (void**)&locOut->extra)) != ERR_SUCCESS) {
        return code;
    }

    return ERR_SUCCESS;
}


static ErrorCode readOneCEN(DBCOptFile file, DBCAllocator* alloc, CEN* cenOut) {
    if (file.code != ERR_SUCCESS || !alloc || !cenOut) { return ERR_ILLEGAL_PARAMS; }

    ErrorCode code;
    size_t amtRead;
    CENHeader* head = &cenOut->header;

    memset(cenOut, 0, sizeof(CEN));

    if ((code = dbc_fileRead(file, head, sizeof(CENHeader), &amtRead)) != ERR_SUCCESS) {
        return code;
    }

    if (amtRead != sizeof(CENHeader) || head->signature != CEN_HEADER) {
        return ERR_LOGIC_TRAP;
    }

    if ((code = readOptionalField(file, head->fileNameLen, alloc, (void**)&cenOut->fileName)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = readOptionalField(file, head->extraFieldLen, alloc, (void**)&cenOut->extra)) != ERR_SUCCESS) {
        return code;
    }

    if ((code = readOptionalField(file, head->fileCommentLen, alloc, (void**)&cenOut->comment)) != ERR_SUCCESS) {
        return code;
    }

    return ERR_SUCCESS;
}

static ErrorCode readAllCens(DBCZipInfo* zinfo) {
    if (!zinfo) { return ERR_ILLEGAL_PARAMS; }
    if (!zinfo->allocator) { return ERR_NO_ALLOCATOR; }

    ErrorCode code;
    size_t index = 0;

    if (zinfo->is64Bit) {
        zinfo->cen64s = dbc_alloc(zinfo->allocator, sizeof(CEN64) * zinfo->cenCount);
        if (!zinfo->cen64s) { return ERR_ALLOC_FAIL; }
    }
    else {
        zinfo->cens = dbc_alloc(zinfo->allocator, sizeof(CEN) * zinfo->cenCount);
        if (!zinfo->cens) { return ERR_ALLOC_FAIL; }
    }

    dbc_fileSeek(zinfo->sysfile, zinfo->cenStart, DBC_SEEK_SET);

    while (index < zinfo->cenCount) {
        if (zinfo->is64Bit) {
            return ERR_NOT_IMPLEMENTED;
        }
        else {
            if ((code = readOneCEN(zinfo->sysfile, zinfo->allocator, &zinfo->cens[index]))) {
                return code;
            }
        }

        index++;
    }

    zinfo->cenLoaded = zinfo->cenCount;

    return ERR_SUCCESS;
}

static ErrorCode readEOCD(DBCZipInfo* zinfo) {
    ErrorCode code;

    size_t loc = dbc_fileSeek(zinfo->sysfile, zinfo->eocdStart, DBC_SEEK_SET);

    size_t amtRead;

    if (zinfo->is64Bit) {
        if ((code = dbc_fileRead(zinfo->sysfile, &zinfo->eocd64.header, sizeof(EOCDHeader64), &amtRead)) != ERR_SUCCESS) {
            return code;
        }

        if (amtRead != sizeof(EOCDHeader64)) {
            return ERR_LOGIC_TRAP;
        }

        if (zinfo->eocd64.header.signature != EOCD64_HEADER) {
            return ERR_LOGIC_TRAP;
        }

        if ((code = readOptionalField(zinfo->sysfile, zinfo->eocd64.header.cmmentLen, zinfo->allocator, (void**)&zinfo->eocd64.comment)) != ERR_SUCCESS) {
            return code;
        }

        zinfo->cenStart = zinfo->eocd64.header.centralDirOffset;
        zinfo->cenCount = zinfo->eocd64.header.centralDirTotal;
    }
    else {
        if ((code = dbc_fileRead(zinfo->sysfile, &zinfo->eocd32.header, sizeof(EOCDHeader32), &amtRead)) != ERR_SUCCESS) {
            return code;
        }

        if (amtRead != sizeof(EOCDHeader32)) {
            return ERR_LOGIC_TRAP;
        }

        if (zinfo->eocd32.header.signature != EOCD32_HEADER) {
            return ERR_LOGIC_TRAP;
        }


        if ((code = readOptionalField(zinfo->sysfile, zinfo->eocd32.header.cmmentLen, zinfo->allocator, (void**)&zinfo->eocd32.comment)) != ERR_SUCCESS) {
            return code;
        }

        zinfo->cenStart = zinfo->eocd32.header.centralDirOffset;
        zinfo->cenCount = zinfo->eocd32.header.centralDirTotal;
    }

    return ERR_SUCCESS;
}

DBCZipArchive dbc_zipOpen(const char* path, DBCZipContext* nullable ctx) {
    if (!path || path[0] == '\0') { return (DBCZipArchive){ NULL, ERR_ILLEGAL_PARAMS }; }

    DBCOptFile file;
    ErrorCode code;

    if (!dbc_fileExists(path)) {
        return (DBCZipArchive){ NULL, ERR_FILE_NOT_FOUND };
    }

    if ((file = dbc_fileOpen(path, "r", NULL)).code != ERR_SUCCESS) {
        return (DBCZipArchive){ NULL, file.code };
    }

    DBCAllocator* alloc = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    DBCZipInfo* zinfo = dbc_alloc(alloc, sizeof(DBCZipInfo));
    if (!zinfo) { return (DBCZipArchive){ NULL, ERR_ALLOC_FAIL }; }

    DBCZipArchive archive = {
        zinfo,
        ERR_SUCCESS
    };

    memset(zinfo, 0, sizeof(DBCZipInfo));
    zinfo->allocator = alloc;
    zinfo->sysfile = file;

    if ((code = findZipEOCD(file, &zinfo->eocdStart, &zinfo->is64Bit)) != ERR_SUCCESS) {
        dbc_zipClose(archive);

        if (code == ERR_NO_MATCH) {
            return (DBCZipArchive){ NULL, ERR_FILE_WRONG_TYPE };
        }
        else {
            return (DBCZipArchive){ NULL, code };
        }
    }

    if ((code = readEOCD(zinfo)) != ERR_SUCCESS) {
        dbc_zipClose(archive);
        return (DBCZipArchive){ NULL, code };
    }

    if ((code = readAllCens(zinfo)) != ERR_SUCCESS) {
        dbc_zipClose(archive);
        return (DBCZipArchive){ NULL, code };
    }

    return archive;
}

void dbc_zipClose(DBCZipArchive zip) {
    if (zip.code != ERR_SUCCESS) return;

    DBCZipInfo* zinfo = zip.archive;
    if (!zinfo->allocator) { return; }

    if (zinfo->is64Bit) {
        for(size_t i = 0; i < zinfo->cenCount; i++) {
            CEN64* c = &zinfo->cen64s[i];
            dbc_free(zinfo->allocator, c->fileName);
            dbc_free(zinfo->allocator, c->extra);
            dbc_free(zinfo->allocator, c->comment);
        }

        dbc_free(zinfo->allocator, zinfo->cens);
    }
    else {
        for(size_t i = 0; i < zinfo->cenCount; i++) {
            CEN* c = &zinfo->cens[i];
            dbc_free(zinfo->allocator, c->fileName);
            dbc_free(zinfo->allocator, c->extra);
            dbc_free(zinfo->allocator, c->comment);
        }

        dbc_free(zinfo->allocator, zinfo->cen64s);
    }

    dbc_free(zinfo->allocator, zinfo);
}

bool dbc_zipContains(DBCZipArchive zip, const char* path) {
    if (zip.code != ERR_SUCCESS || !path || path[0] == '\0') { return false; }

    DBCZipInfo* zinfo = zip.archive;

    if (path[0] == '/') {
        path++;
    }

    for(size_t i = 0; i < zinfo->cenLoaded; i++) {
        CEN* cen = zinfo->is64Bit ? (CEN*)&zinfo->cen64s[i] : &zinfo->cens[i];

        if (strcmp(path, cen->fileName) == 0) {
            return true;
        }
    }

    return false;
}

size_t dbc_zipFileSize(DBCZipArchive zip, const char* path) {
    if (zip.code != ERR_SUCCESS || !path || path[0] == '\0') { return 0; }

    DBCZipInfo* zinfo = zip.archive;

    if (path[0] == '/') {
        path++;
    }

    for(size_t i = 0; i < zinfo->cenLoaded; i++) {
        CEN* cen = zinfo->is64Bit ? (CEN*)&zinfo->cen64s[i] : &zinfo->cens[i];

        if (strcmp(path, cen->fileName) == 0) {
            return cen->header.uncompressedSize;
        }
    }

    return 0;
}

DBCZipFile dbc_zipFileOpen(DBCZipArchive zip, const char* path, DBCZipContext* nullable ctx) {
    if (zip.code != ERR_SUCCESS || !path || path[0] == '\0') { return (DBCZipFile){ NULL, ERR_ILLEGAL_PARAMS }; }

    DBCZipInfo* zinfo = zip.archive;
    DBCZipFileInfo* finfo = dbc_alloc(zinfo->allocator, sizeof(DBCZipInfo));
    if (!finfo) { return (DBCZipFile){ NULL, ERR_ALLOC_FAIL }; }

    DBCZipFile file = {
        finfo,
        ERR_SUCCESS
    };

    ssize_t loc;
    ErrorCode code;

    memset(finfo, 0, sizeof(DBCZipFileInfo));

    finfo->is64bit = zinfo->is64Bit;

    if (path[0] == '/') {
        path++;
    }

    for(size_t i = 0; i < zinfo->cenLoaded; i++) {
        CEN* cen = zinfo->is64Bit ? (CEN*)&zinfo->cen64s[i] : &zinfo->cens[i];

        if (strcmp(path, cen->fileName) == 0) {
            if (zinfo->is64Bit) { finfo->cen64 = *((CEN64*)cen); }
            else { finfo->cen = *cen; }

            loc = dbc_fileSeek(zinfo->sysfile, finfo->cen.header.diskFileStart, DBC_SEEK_SET);
            if (loc == -1) { return (DBCZipFile){ NULL, ERR_CASCADING }; }

            if ((code = readOneLOC(zinfo->sysfile, zinfo->allocator, &finfo->loc))) {
                dbc_free(zinfo->allocator, finfo);
                return (DBCZipFile){ NULL, code };
            }

            finfo->fileOffset = dbc_fileTell(zinfo->sysfile);
            if (finfo->fileOffset == 0) {
                dbc_free(zinfo->allocator, finfo);
                return (DBCZipFile){ NULL, ERR_CASCADING };
            }


            ssize_t compSz =
                finfo->is64bit ?
                finfo->cen.header.compressedSize :
                finfo->cen64.header.compressedSize;

            ssize_t ucompSz =
                finfo->is64bit ?
                finfo->cen.header.uncompressedSize :
                finfo->cen64.header.uncompressedSize;


            finfo->remainingData = compSz;

            // TODO: this should be more configurable, and not just simply try to load
            // the whole file in in all cases
            finfo->dataBufferSize = ucompSz;
            finfo->dataBuffer = dbc_alloc(finfo->parentArchive->allocator, ucompSz);
            if (!finfo->dataBuffer) {
                dbc_zipFileClose(file);
                return (DBCZipFile){ NULL, ERR_ALLOC_FAIL };
            }


            return file;
        }
    }

    return (DBCZipFile){ NULL, ERR_FILE_NOT_FOUND };
}

void dbc_zipFileClose(DBCZipFile file) {
    if (file.code != ERR_SUCCESS) { return; }

    DBCZipFileInfo* finfo = file.file;

    if (!finfo || !finfo->parentArchive) { return; }

    finfo->parentArchive->filesOpen--;

    if (finfo->ownsCENPtrs) {
        dbc_free(finfo->parentArchive->allocator, finfo->cen.fileName);
        dbc_free(finfo->parentArchive->allocator, finfo->cen.extra);
        dbc_free(finfo->parentArchive->allocator, finfo->cen.comment);
    }

    dbc_free(finfo->parentArchive->allocator, finfo->dataBuffer);
    dbc_free(finfo->parentArchive->allocator, finfo->loc.extra);
    dbc_free(finfo->parentArchive->allocator, finfo->loc.fileName);
    dbc_free(finfo->parentArchive->allocator, finfo);
}



ErrorCode dbc_zipFileRead(DBCZipFile file, void* buffer, size_t maxBytes, size_t* amtReadOut) {
    if (file.code != ERR_SUCCESS || !buffer || maxBytes == 0) { return ERR_ILLEGAL_PARAMS; }

    DBCZipFileInfo* finfo = file.file;

    ErrorCode code;
    size_t amtRead;
    unsigned char blockHeader;


    while (true) {
        if ((code = dbc_fileRead(finfo->parentArchive->sysfile, &blockHeader, 1, &amtRead)) != ERR_SUCCESS) {
            return code;
        }

        bool isFinalBlock = blockHeader & 0x1;
        unsigned char blockType = (blockHeader >> 1) & 0x3;

        if (blockType == 0) { // uncompressed block
            uint16_t lenValues[2]; // The first is blockLen, the second is ~blockLen

            if ((code = dbc_fileRead(finfo->parentArchive->sysfile, lenValues, sizeof(lenValues), &amtRead)) != ERR_SUCCESS) {
                return code;
            }

            if ((code = dbc_fileRead(finfo->parentArchive->sysfile, finfo->dataBuffer + finfo->dataBufferIndex, lenValues[0], &amtRead)) != ERR_SUCCESS) {
                return code;
            }

            finfo->dataBufferIndex += lenValues[0];
        }
        else if (blockType == 1) { // fixed table block

        }
        else if (blockType == 2) { // dynamic table block

        }
        else {
            return ERR_WRONG_TYPE;
        }

        if (isFinalBlock) {
            break;
        }
    }

    return ERR_SUCCESS;
}
#endif
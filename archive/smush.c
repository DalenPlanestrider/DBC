#include "dbc/experimental/smush.h"
#include "dbc/core/log.h"
#include "dbc/math/hash.h"
#include "dbc/math/math.h"

bool dbc_smushPathIsArchive(const char* path) {
    DBCOptFile f = dbc_fileOpen(path, "r", NULL);
    if (!f.valid) { return false; }

    int8_t magic[5];
    int8_t expected[5] = { DBC_SMUSH_MAGIC1, DBC_SMUSH_MAGIC2, DBC_SMUSH_MAGIC3, DBC_SMUSH_MAGIC4, DBC_SMUSH_MAGIC5 };

    if (dbc_fileRead(&f, magic, 5).val.size != 5 || memcmp(magic, expected, sizeof(magic)) != 0) {
        dbc_fileClose(&f);
        return false;
    }

    dbc_fileClose(&f);
    return true;
}

bool dbc_smushFileIsArchive(DBCOptFile* file) {
    DBCOptNumber curPos = dbc_fileTell(file);
    if (!curPos.valid) { return false; }

    if (curPos.val.size != 0) {
        dbc_fileSeek(file, 0, DBC_SEEK_SET);
    }

    bool is = true;

    int8_t magic[5];
    int8_t expected[5] = { DBC_SMUSH_MAGIC1, DBC_SMUSH_MAGIC2, DBC_SMUSH_MAGIC3, DBC_SMUSH_MAGIC4, DBC_SMUSH_MAGIC5 };
    if (dbc_fileRead(file, magic, 5).val.size != 5 || memcmp(magic, expected, sizeof(magic)) != 0) {
        is = false;
    }

    if (curPos.val.size != 0) {
        dbc_fileSeek(file, curPos.val.size , DBC_SEEK_SET);
    }

    return is;
}


DBCOptSmushArchive dbc_smushOpen(const char* path, const char* nullable mode, DBCSmushContext* nullable ctx) {
    DBCOptFile f = {0};

    DBCAllocator* a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();

    DBCFileContext fctx = {
        .allocator = a
    };

    strview modeview = dbc_strviewFromC(mode);

    size_t windex = 2;
    char compositeMode[32] = { 'r', 'w' };
    bool create = false, overwrite = false;

    while(modeview.len && windex < sizeof(compositeMode) - 1) {
        char chara;
        switch(chara = dbc_strviewPopChar(&modeview)) {
            case 'c': compositeMode[windex++] = 'c'; create = true; break;
            case 'x': compositeMode[windex++] = 'x'; create = true; break;
            case 'o':
                compositeMode[windex++] = 'x';
                compositeMode[windex++] = 'c';
                overwrite = true;
                create = true; break;
            default:
                DBC_WARN("Unrecognized mode character, ignoring: {char}", chara);
                break;
        }
    }

    if (overwrite) {
        dbc_fileDelete(path);
    }

    f = dbc_fileOpen(path, compositeMode, &fctx);
    if (!f.valid) { return (DBCOptSmushArchive){ .code =  f.code }; }

    if (create) {
        DBCSmushHeader header = {
            .magic = { DBC_SMUSH_MAGIC1, DBC_SMUSH_MAGIC2, DBC_SMUSH_MAGIC3, DBC_SMUSH_MAGIC4, DBC_SMUSH_MAGIC5},
            .version = 1,
            .width = 64,
            .dirOffset = sizeof(DBCSmushHeader)
        };

        dbc_fileWrite(&f, &header, sizeof(header));

        DBCSmushDirectory dir = {
            .dirSize = sizeof(DBCSmushDirectory),
            .entryCount = 0
        };

        dbc_fileWrite(&f, &dir, sizeof(dir));
    }

    DBCOptSmushArchive archive = dbc_smushFromFile(&f, ctx);
    if (!archive.valid) { dbc_fileClose(&f); }

    return archive;
}

DBCOptSmushArchive dbc_smushFromFile(DBCOptFile* f, DBCSmushContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();

    if (!f->valid) { return (DBCOptSmushArchive){ .code = f->code }; }

    DBCOptNumber osize = dbc_fileTell(f);
    if (!osize.valid) { return (DBCOptSmushArchive){ .code = osize.code }; }

    if (osize.val.size != 0) {
        if (!(osize = dbc_fileSeek(f, 0, DBC_SEEK_SET)).valid) {
            return (DBCOptSmushArchive){ .code = osize.code };
        }
    }

    DBCSmushHeader header = {0};
    osize = dbc_fileRead(f, &header, sizeof(header));

    if (!osize.valid) {
        return (DBCOptSmushArchive){ .code = osize.code };
    }
    else if (osize.val.size != sizeof(header)) {
        return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
    }

    int8_t expected[5] = { DBC_SMUSH_MAGIC1, DBC_SMUSH_MAGIC2, DBC_SMUSH_MAGIC3, DBC_SMUSH_MAGIC4, DBC_SMUSH_MAGIC5 };
    if (memcmp(header.magic, expected, sizeof(expected)) != 0) {
        return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
    }

    if (header.width != 64) {
        DBC_ERROR("Smush file has non-64 bit width. File from the future, or just corrupted?");
        return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
    }

    if (!(osize = dbc_fileSeek(f, header.dirOffset, DBC_SEEK_SET)).valid) {
        return (DBCOptSmushArchive){ .code = osize.code };
    }

    DBCSmushDirectory dir = {0};
    osize = dbc_fileRead(f, &dir, sizeof(dir));

    if (!osize.valid) {
        return (DBCOptSmushArchive){ .code = osize.code };
    }
    else if (osize.val.size != sizeof(dir)) {
        return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
    }

    DBCOptSmushArchive archive = {
        .valid = true,
        .alloc = a,
        .header = header,
        .directory = dir
    };

    if (archive.directory.entryCount > 0) {
        DBCSmushEntry* entries = dbc_alloc(a, archive.directory.entryCount * sizeof(DBCSmushEntry));

        if (!entries) {
            return (DBCOptSmushArchive){ .code = ERR_ALLOC_FAIL };
        }

        memset(entries, 0, archive.directory.entryCount * sizeof(DBCSmushEntry));
        archive.entries = entries;

        strbuf namebuf = dbc_strbufStack(8192);

        for(size_t i = 0; i < archive.directory.entryCount; i++) {
            DBCSmushEntry* entry = &entries[i];

            dbc_strbufClear(&namebuf);

            size_t targetBytes = sizeof(DBCSmushEntry) - sizeof(str*);
            osize = dbc_fileRead(f, entry, targetBytes);

            if (!osize.valid) {
                dbc_free(a, entries);
                return (DBCOptSmushArchive){ .code = osize.code };
            }
            else if (osize.val.size != targetBytes) {
                dbc_free(a, entries);
                return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
            }

            char byte;

            do {
                osize = dbc_fileRead(f, &byte, 1);

                if (!osize.valid) {
                    dbc_free(a, entries);
                    return (DBCOptSmushArchive){ .code = osize.code };
                }
                else if (osize.val.size != 1) {
                    dbc_free(a, entries);
                    return (DBCOptSmushArchive){ .code = ERR_PARSE_FAIL };
                }

                if (byte) { dbc_strbufAppendChar(&namebuf, byte); }
            } while (byte != '\0');

            entry->fileName = dbc_strdupStrbuf(a, &namebuf);
        }
    }

    archive.file = *f;
    memset(f, 0, sizeof(*f));

    return archive;
}

void dbc_smushClose(DBCOptSmushArchive* archive) {
    if (!archive || !archive->valid) { return; }

    dbc_fileClose(&archive->file);

    for(size_t i = 0; i < archive->directory.entryCount; i++) {
        dbc_free(archive->alloc, archive->entries[i].fileName);
    }

    dbc_free(archive->alloc, archive->entries);

    memset(archive, 0, sizeof(*archive));
}



static ErrorCode __dbc_smushAppendUncompressed(DBCOptSmushArchive* archive, const char* path, const void* data, size_t dataSize, DBCSmushEntry* entry) {
    str* name = dbc_strdupC(archive->alloc, path);
    if (!name) { return ERR_ALLOC_FAIL; }

    *entry = (DBCSmushEntry){
        .fileOffset = archive->header.dirOffset,
        .fileUncompressedSize = dataSize,
        .fileCompressedSize = dataSize,
        .compressionMethod = DBC_SMUSH_UNCOMPRESSED,
        .fileCRC = crc64(data, dataSize),
        .fileNameLen = name->len,
        .fileName = name
    };

    // Update the header's dir offset
    DBCOptNumber osize = dbc_fileSeek(&archive->file, offsetof(DBCSmushHeader, dirOffset), DBC_SEEK_SET);
    archive->header.dirOffset += entry->fileCompressedSize;

    osize = dbc_fileWrite(&archive->file, &archive->header.dirOffset, sizeof(archive->header.dirOffset));

    // Write the file
    osize = dbc_fileSeek(&archive->file, entry->fileOffset, DBC_SEEK_SET);
    dbc_fileWrite(&archive->file, data, dataSize);

    return ERR_SUCCESS;
}

#define TANS_SYMBOL_COUNT 256
#define TANS_TABLE_SIZE 1024
#define TANS_LBITS 10        // Must be log_2(TANS_TABLE_SIZE)


static ErrorCode __dbc_smushBuildTANSFrequencies(DBCOptStream* stream, uint32_t* frequencies) {
    uint8_t buf[512];
    DBCOptNumber osize;

    memset(frequencies, 0, TANS_SYMBOL_COUNT * sizeof(*frequencies));

    do {
        osize = dbc_streamRead(stream, buf, sizeof(buf));
        if (!osize.valid) { return osize.code; }

        for(size_t i = 0; i < osize.val.size; i++) {
            frequencies[buf[i]]++;
        }
    } while(dbc_streamValidRead(osize) && osize.val.size == sizeof(buf));

    return ERR_SUCCESS;
}

/*
// Normalizes the frequencies to a specific integer range
static void __dbc_smushNormalizeTANSFrequencies(uint32_t* frequencies, size_t dataSize) {
    for(size_t i = 0; i < TANS_SYMBOL_COUNT; i++) {
        if (frequencies[i] > 0) {
            frequencies[i] = (frequencies[i] * TANS_TABLE_SIZE + dataSize - 1) / dataSize;
            if (frequencies[i] == 0) { frequencies[i] = 1; }
        }
    }
}

static void __dbc_smushBuildTANSBase(uint32_t* base, uint32_t* normalizedFreq) {
    memset(base, 0, TANS_SYMBOL_COUNT * sizeof(*base));

    for(size_t i = 0; i < TANS_SYMBOL_COUNT - 1; i++) {
        base[i+1] = base[i] + normalizedFreq[i];
    }
}

static void __dbc_smushBuildTANSTable(DBCTANSEntry* encodingTable, uint32_t* normalizedFreq, uint32_t* base) {
    int pos = 0;
    for(int symbol = 0; symbol < 256; symbol++) {
        for(uint32_t i = 0; i < normalizedFreq[symbol]; i++) {
            encodingTable[pos].symbol = symbol;
            encodingTable[pos].nextState =
                ((pos / normalizedFreq[symbol]) << TANS_LBITS) +
                (pos % normalizedFreq[symbol]) + base[symbol];

            pos++;
        }
    }
}

typedef struct {
    uint32_t state;
    uint64_t bitBuffer;
    int bitCount;
} TANSEncoderState;

static ErrorCode __dbc_smushAppendTANS(DBCOptSmushArchive* archive, const char* path, const void* data, size_t dataSize, DBCSmushEntry* entry) {
    // Build our tANS table
    uint32_t frequencies[TANS_SYMBOL_COUNT];
    DBCOptStream dstream = dbc_dataReadStream(data, dataSize);

    ErrorCode code;
    if ((code = __dbc_smushBuildTANSFrequencies(&dstream, frequencies))) {
        return code;
    }

    __dbc_smushNormalizeTANSFrequencies(frequencies, dataSize);

    uint32_t base[TANS_SYMBOL_COUNT];

    __dbc_smushBuildTANSBase(base, frequencies);

    DBCTANSEntry encodingTable[TANS_TABLE_SIZE];

    __dbc_smushBuildTANSTable(encodingTable, frequencies, base);



    size_t totalBytesWritten = 0;

    // Fill out our entry in the directory
    str* name = dbc_strdupCstr(archive->alloc, path);
    if (!name) {
        return ERR_ALLOC_FAIL;
    }

    *entry = (DBCSmushEntry){
        .fileOffset = archive->header.dirOffset,
        .fileUncompressedSize = dataSize,
        .fileCRC = crc64(data, dataSize),
        .compressionMethod = DBC_SMUSH_TANS,
        .fileNameLen = name->len,
        .fileName = name
    };



    // Seek to the beginning of the file in the archive, and start writing the tANS header
    DBCOptNumber osize = dbc_fileSeek(&archive->file, entry->fileOffset, DBC_SEEK_SET);
    if (!osize.valid) {
        dbc_free(archive->alloc, name);
        return osize.code;
    }

    uint64_t entryCount = sizeof(encodingTable) / sizeof(encodingTable[0]);
    osize = dbc_fileWrite(&archive->file, &entryCount, sizeof(entryCount));
    if (!osize.valid) {
        dbc_free(archive->alloc, name);
        return osize.code;
    }
    totalBytesWritten += sizeof(entryCount);

    for(size_t i = 0; i < entryCount; i++) {
        osize = dbc_fileWrite(&archive->file, &encodingTable[i], sizeof(*encodingTable));
        if (!osize.valid) {
            dbc_free(archive->alloc, name);
            return osize.code;
        }
        totalBytesWritten += sizeof(*encodingTable);
    }


    // Write the file data
    uint8_t symbol;
    size_t dataPos = 0;
    DBCOptNumber writeSize;
    TANSEncoderState state = {
        .state = TANS_TABLE_SIZE - 1
    };

    while(dataPos < dataSize) {
        symbol = ((uint8_t*)data)[dataPos++];

        uint32_t entry = encodingTable[state.state].nextState;     // Transition state based on current state
        state.bitBuffer |= (uint64_t)state.state << state.bitCount;         // Insert the state into the bit buffer
        state.bitCount += entry >> 16;                                      // The upper 16 bits are the number of bits to output
        state.state = entry & 0xFFFF;                                       // The lower 16 bits are the new state

        while(state.bitCount >= 8) {
            uint8_t byte = state.bitBuffer & 0xFF;
            writeSize = dbc_fileWrite(&archive->file, &byte, 1);
            if (!writeSize.valid) { return writeSize.code; }
            state.bitBuffer >>= 8;
            state.bitCount -= 8;
            totalBytesWritten++;
        }
    }

    if (state.bitCount > 0) {
        uint8_t byte = state.bitBuffer & 0xFF;
        writeSize = dbc_fileWrite(&archive->file, &byte, 1);
        if (!writeSize.valid) return writeSize.code;
        totalBytesWritten++;
    }

    entry->fileCompressedSize = totalBytesWritten;


    return ERR_SUCCESS;
}
*/

ErrorCode dbc_smushAppend(DBCOptSmushArchive* archive, const char* path, const void* data, size_t dataSize, uint16_t compressionMethod) {
    PARAM_CHECK(archive && archive->valid && path && path[0] && (data && dataSize || !dataSize), return ERR_ILLEGAL_PARAMS; )

    void* newMem = dbc_allocOrResize(archive->alloc,
        archive->entries,
        archive->directory.entryCount * sizeof(DBCSmushEntry),
        (archive->directory.entryCount + 1) * sizeof(DBCSmushEntry)
    );

    if (!newMem) { return ERR_ALLOC_FAIL; }

    archive->entries = newMem;

    DBCSmushEntry* entry = &archive->entries[archive->directory.entryCount];

    ErrorCode code;

    switch(compressionMethod) {
        case DBC_SMUSH_UNCOMPRESSED:
            code = __dbc_smushAppendUncompressed(archive, path, data, dataSize, entry);
            break;
        /*
        case DBC_SMUSH_TANS:
            code = __dbc_smushAppendTANS(archive, path, data, dataSize, entry);
            break;
        */
        default:
            code = ERR_ILLEGAL_PARAMS;
            break;
    }

    if (code) { return code; }


    archive->directory.entryCount++;
    archive->directory.dirSize += sizeof(*entry) - sizeof(str*) + entry->fileNameLen + 1;
    //                            entry  |    wrong string encode | correct string encode | null term

    dbc_fileWrite(&archive->file, &archive->directory, sizeof(archive->directory));

    for(size_t i = 0; i < archive->directory.entryCount; i++) {
        DBCSmushEntry* ent = &archive->entries[i];
        str* entName = ent->fileName;

        dbc_fileWrite(&archive->file, ent, sizeof(*ent) - sizeof(str*));
        dbc_fileWrite(&archive->file, entName->data, entName->len + 1);
    }

    return ERR_SUCCESS;
}

bool dbc_smushContains(DBCOptSmushArchive* archive, const char* path) {
    for(size_t i = 0; i < archive->directory.entryCount; i++) {
        if (dbc_strequalStrToC(archive->entries[i].fileName, path)) {
            return true;
        }
    }

    return false;
}



typedef struct {
    DBCOptSmushArchive* parent;
    DBCSmushEntry* entry;
    size_t fileReadOffset;

    uint8_t readByte;
    size_t bytePos;
} DBCSmushFileData;

static ErrorCode __dbc_smushFileReadBit(DBCSmushFileData* data, uint8_t* bitOut) {
    if (data->bytePos >= 8) {
        DBCOptNumber osize = dbc_fileRead(&data->parent->file, &data->readByte, 1);
        if (!osize.valid) { return osize.code; }
        data->bytePos = 0;
    }

    *bitOut = data->readByte & (1 >> data->bytePos++);
    return ERR_SUCCESS;
}

static DBCOptNumber __dbc_smushFileReadUncompressed(DBCSmushFileData* data, void* buffer, size_t maxRead) {
    DBCOptNumber osize = dbc_fileSeek(&data->parent->file, data->entry->fileOffset + data->fileReadOffset, DBC_SEEK_SET);
    if (!osize.valid) { return osize; }

    size_t remain = data->entry->fileCompressedSize - data->fileReadOffset;
    size_t toRead = MIN(remain, maxRead);
    osize = dbc_fileRead(&data->parent->file, buffer, toRead);

    if (osize.valid) { data->fileReadOffset += osize.val.size;  }

    return osize;
}

static DBCOptNumber __dbc_smushFileRead(DBCOptStream* self, void* buffer, size_t maxRead) {
    DBCSmushFileData* data = (DBCSmushFileData*)self->data.pointer;

    switch(data->entry->compressionMethod) {
        case DBC_SMUSH_UNCOMPRESSED:
            return __dbc_smushFileReadUncompressed(data, buffer, maxRead);
        default:
            return (DBCOptNumber){ .code = ERR_INVALID_STATE };
    }
}

static bool __dbc_smushFileIsOpen(DBCOptStream* self) {
    return self && self->valid && self->data.pointer;
}

static void __dbc_smushFileClose(DBCOptStream* self) {
    DBCSmushFileData* data = (DBCSmushFileData*)self->data.pointer;
    dbc_free(data->parent->alloc, data);
    memset(self, 0, sizeof(*self));
}

static DBCOptNumber __dbc_smushFileWrite(DBCOptStream* self, const void* data, size_t maxWrite) {
    return (DBCOptNumber){ .code = ERR_NOT_SUPPORTED };
}

DBCOptSmushFile dbc_smushFileOpen(DBCOptSmushArchive* archive, const char* path) {
    PARAM_CHECK(archive && path && path[0], return (DBCOptSmushFile){ .code = ERR_ILLEGAL_PARAMS }; )
    if (!archive->valid) { return (DBCOptSmushFile){ .code =  ERR_OPT_INVALID}; }

    for(size_t i = 0; i < archive->directory.entryCount; i++) {
        if (dbc_strequalStrToC(archive->entries[i].fileName, path)) {
            DBCOptSmushFile file = {
                .valid = true,
                .data.pointer = dbc_alloc(archive->alloc, sizeof(DBCSmushFileData)),
                .read = __dbc_smushFileRead,
                .write =  __dbc_smushFileWrite,
                .isOpen = __dbc_smushFileIsOpen,
                .close = __dbc_smushFileClose
            };

            if (!file.data.pointer) {
                return (DBCOptFile){ .code =  ERR_ALLOC_FAIL };
            }

            *((DBCSmushFileData*)file.data.pointer) = (DBCSmushFileData){
                .parent =  archive,
                .entry = &archive->entries[i],
            };

            return file;
        }
    }

    return (DBCOptSmushFile){
        .code = ERR_FILE_NOT_FOUND
    };
}

ssize_t dbc_smushFileUncompressedSize(DBCOptSmushFile* file) {
    if (!file) { return ERR_ILLEGAL_PARAMS; }
    if (!file->valid) { return ERR_OPT_INVALID; }

    DBCSmushFileData* data = (DBCSmushFileData*)file->data.pointer;
    return data->entry->fileUncompressedSize;
}
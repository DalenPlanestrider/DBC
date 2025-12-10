#ifndef DBC_SMUSH_H
#define DBC_SMUSH_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#define DBC_SMUSH_MAGIC1 0x53
#define DBC_SMUSH_MAGIC2 0x4D
#define DBC_SMUSH_MAGIC3 0x55
#define DBC_SMUSH_MAGIC4 0x53
#define DBC_SMUSH_MAGIC5 0x48

PACKED_STRUCT({
    int8_t magic[5];
    uint16_t version;
    uint16_t width;
    uint64_t dirOffset;
    int8_t reserved[9];
} DBCSmushHeader);

#define DBC_SMUSH_UNCOMPRESSED 0
#define DBC_SMUSH_TANS 1

PACKED_STRUCT({
    uint64_t fileOffset;
    uint64_t fileUncompressedSize;
    uint64_t fileCompressedSize;
    uint64_t fileCRC;
    uint16_t compressionMethod;
    uint64_t fileNameLen;
    str* fileName;
} DBCSmushEntry);

PACKED_STRUCT({
    uint64_t dirSize;
    uint64_t entryCount;
} DBCSmushDirectory);

typedef struct {
    bool valid;
    ErrorCode code;

    DBCAllocator* alloc;
    DBCOptFile file;

    DBCSmushHeader header;
    DBCSmushDirectory directory;
    DBCSmushEntry* entries;
} DBCOptSmushArchive;

typedef DBCOptFile DBCOptSmushFile;

typedef struct {
    DBCAllocator* alloc;
} DBCSmushContext;

bool dbc_smushPathIsArchive(const char* path);
bool dbc_smushFileIsArchive(DBCOptFile* file);

DBCOptSmushArchive dbc_smushOpen(const char* path, const char* nullable mode, DBCSmushContext* nullable ctx);
DBCOptSmushArchive dbc_smushFromFile(DBCOptFile* file, DBCSmushContext* nullable ctx); // Takes ownership of the file
void dbc_smushClose(DBCOptSmushArchive* archive);

ErrorCode dbc_smushAppend(DBCOptSmushArchive* archive, const char* path, const void* data, size_t dataSize, uint16_t compressionMethod);
bool dbc_smushContains(DBCOptSmushArchive* archive, const char* path);

DBCOptSmushFile dbc_smushFileOpen(DBCOptSmushArchive* archive, const char* path);
ssize_t dbc_smushFileUncompressedSize(DBCOptSmushFile* file);


/* Smush Documentation
 *
 * A smush archive comes in four data regions. The file begins with a header with the following fields.
 * The size of the 64-bit header is 26 bytes.
 *
 * |       Name       | Size in Bytes | Description
 * +------------------+---------------+-------------------------------
 * | Magic            |       5       | The ascii values for "SMUSH"
 * | Version          |       2       | The archive's version
 * | Width            |       2       | The bit width for the largest sizes in the archive. Later entries will
 * |                  |               | be of size [SIZE] to indicate that you should use this field to determine
 * |                  |               | their size
 * | Directory Offset |     [SIZE]    | The offset within the archive that marks the beginning of the directory
 * | Reserved         |       9       | 9 bytes currently reserved
 *
 * After that header, file data follows sequentially for all files in compressed and uncompressed formats.
 *
 * Immediately following the file data is the directory. The directory is where file entries begin,
 * and it only has two fields.
 * The size of the 64-bit directory header is 16 bytes.
 *
 * |    Name     | Size in Bytes | Description
 * +-------------+---------------+------------
 * | Size        |    [SIZE]     | The total size of the directory, including all entries, in bytes
 * | Entry Count |    [SIZE]     | The number of entries
 *
 * Immediately following that is an array of file entries of size Directory.EntryCount. Entries are of the form:
 * The size of the entry varies with the file name length.
 *
 * |          Name           | Size in Bytes | Description
 * +-------------------------+---------------+------------------------------------------------
 * | File Offset             |    [SIZE]     | The offset in the archive where this file begins
 * | File Uncompressed Size  |    [SIZE]     | The size of the file when uncompressed, in bytes
 * | File Compressed Size    |    [SIZE]     | The size of the file actually within the archive, in bytes
 * | File CRC                |      ?        | The checksum for the file
 * | Compression Method      |      2        | An enum of a compression method. Valid values are below
 * | File Name Length        |    [SIZE]     | The length of the file name field, excluding the null terminator
 * | File Name               |    [LENGTH]   | The file's name. See restrictions below.
 *
 * The compression method can be one of the following values
 * 00 - Uncompressed
 * 01 - tANS coded
 *
 * For the file name, it must conform to these requirements:
 * 1. A UTF-8 encoded string
 * 2. Null terminated
 * 3. \ is the escape character. Use \\ to indicate an actual '\' character
 * 4. / is the path separator. It may not appear in file and directory names, unless escaped
 * 5. \0 may not appear in file and directory names
 *
 * The usual process of reading a smush archive is
 * 1. Read in the header
 * 2. Verify its magic numbers
 * 3. Seek to the directory
 * 4. Enumerate the entries
 * 5. Locate any files of interest
 * 6. Seek to the file data
 * 7. Begin reading data, uncompressing as required, until all required data is read, or data is exhausted,
 *    as specified by the entry's compressed size field
 */


#endif //DBC_SMUSH_H

#ifndef DBC_ZIP_H
#define DBC_ZIP_H

#include "dbc/system/file.h"

CPPGUARD

typedef struct DBCOptZipArchive {
    bool valid;
    ErrorCode code;
    void* archive;
} DBCOptZipArchive;

typedef DBCOptStream DBCOptZipFile;

typedef struct DBCZipContext {
    DBCAllocator* allocator;
    const char* zipPassword;
    bool cenInMemory;   // Keep all the CENs loaded in memory. Faster queries, but more memory consumption. Default: true
} DBCZipContext;

/** Open a zip archive
 * @param path The path to the archive
 * @param ctx (optional) A context to control behavior of the archive
 * @return ERR_SUCCESS - on success
 * @return ERR_ILLEGAL_PARAMS - if any non-optional parameter is null/empty
 * @return ERR_FILE_NOT_FOUND - if the path can't be located
 * @return ERR_WRONG_TYPE - if the file can't be read as a zip
 * @return ERR_LOGIC_TRAP - if the stream gets out of sync between read operations
 * @return ERR_ALLOC_FAIL - if any allocations in the process fail
 */
DBCOptZipArchive dbc_zipOpen(strview path, DBCZipContext* nullable ctx);

/** Close a zip archive 
 * @param zip The archive to close
*/
void dbc_zipClose(DBCOptZipArchive* zip);

/** Open a file inside a zip for reading
 * @param zip The zip that contains the file
 * @param path The path of the file, relative to the archive's root
 * @param ctx (optional) A context to control file behavior
 * @return ERR_SUCCESS - on success
 * @return ERR_ILLEGAL_PARAMS - if any non-optional parameter is null/empty
 * @return ERR_ALLOC_FAIL - if any allocations in the process fail
 * @return ERR_FILE_NOT_FOUND - if the file can't be located in the archive
 */
DBCOptZipFile dbc_zipFileOpen(DBCOptZipArchive* zip, const char* path, DBCZipContext* nullable ctx);

/** Close a file that was opened from a zip archive
 * @param file The file to close
 */
void dbc_zipFileClose(DBCOptZipFile* file);

DBCOptNumber dbc_zipFileRead(DBCOptZipFile* file, void* buf, size_t maxBytes);
DBCOptNumber dbc_zipFileReadRaw(DBCOptZipFile* file, void* buf, size_t maxBytes);

/** Check if a zip archive contains a given file
 * @param zip the archive to query
 * @param path the file to search for
 */
bool dbc_zipContains(DBCOptZipArchive* zip, const char* path);

/** Query an archive for a file's size when uncompressed
 * @param zip the archive to query
 * @param path the file to search for
 * @return The size of the file if found, 0 otherwise
 */
DBCOptNumber dbc_zipFileSize(DBCOptZipArchive* zip, const char* path);

DBCOptNumber dbc_zipFileCompressedSize(DBCOptZipArchive* zip, const char* path);

CPPEND

#endif
#ifndef DBC_FILE_H
#define DBC_FILE_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/core/stream.h"
#include "dbc/system/time.h"

CPPGUARD

typedef DBCOptStream DBCOptFile;

typedef void* DBCLibrary;

typedef struct DBCFileContext {
    DBCAllocator* allocator;

    struct {
        int permFlags;          // The flags to use when creating a file. Defaults to 0755
    } linuxconf;

    struct {
        uint32_t shareMode;     // The share mode to use when opening a file. Defaults to FILE_SHARE_READ
        uint32_t fileAttribs;   // The file attribs to use. Defaults to FILE_ATTRIBUTE_NORMAL
        void* securityAttribs;  // The SECURITY_ATTRIBUTES to use. Defaults to NULL
    } windows;
} DBCFileContext;

typedef struct DBCLibContext {
    DBCAllocator* allocator;

    struct {
        int libFlags;       // The flags to pass to dlopen, defaults to RTLD_LAZY
    } linuxconf;

    struct {
        uint32_t loadFlags; // The flags to pass to LoadLibraryEx, defaults to 0
    } windows;
} DBCLibContext;


typedef enum DBCSpecialDir {
    DBC_SPECIALDIR_NONE,
    DBC_SPECIALDIR_EXECUTABLE_DIR,
    DBC_SPECIALDIR_CWD,
    DBC_SPECIALDIR_USER_FOLDER,
    DBC_SPECIALDIR_DOCUMENTS,
    DBC_SPECIALDIR_APPDATA,
    DBC_SPECIALDIR_TEMPDIR,
    DBC_SPECIALDIR_MAX,
} DBCSpecialDir;

typedef struct DBCSpecialDirContext {
    strview appName;
    bool createIfNotExist;

    struct {
        int dirPerms;
    } linuxconf;
} DBCSpecialDirContext;


/** Retrieve a special directory on the system. While the context is optional for some
 * special dirs, it is required for others.
 *
 * @param dir The special directory to get
 * @param ctx The context
 * @param bufOut The buffer to write the path to
 * @return (platform dependent)
 */
ErrorCode dbc_specialDir(DBCSpecialDir dir, DBCSpecialDirContext* nullable ctx, strbuf* bufOut);

/** Generate a path to a temporary file
 * @param pathOut A strbuf that will contain the generated path.
 */
ErrorCode dbc_specialfileTempFile(strbuf* pathOut);

/** Open a file for reading.
 *
 * Mode String options:
 * r - read
 * w - write
 * a - open to append
 * c - create if not exist, open otherwise
 * x - create if not exist, ERR_FILE_EXISTS otherwise
 * t - truncate the file on open, deleting its contents
 * @param path The path to the file
 * @param mode The mode string. See above documentation for details
 * @param ctx (optional) A context that can be used to control other aspects of file creation
 * @return { DBCSysFile file, ErrorCode (platform dependent) }
 */
DBCOptFile dbc_fileOpen(strview path, const char* mode, DBCFileContext* nullable ctx);

/** Close a file
 * @param file the file to close
 */
void dbc_fileClose(DBCOptFile* file);

/** Read a number of bytes from the file
 * @param file The file to read from. Must be a text, binary, or matching child file.
 * @param buf The buffer to write the data to
 * @param maxBytes The maximum space of of the buffer
 * @param amtReadOut (optional) [return value] the amount actually read
 * @return (platform dependent) An error code representing the operation status
 */
DBCOptNumber dbc_fileRead(DBCOptFile* file, void* buf, size_t maxBytes);

/** Write a number of bytes to the file
 * @param file The file to write to. Must be a text, binary, or matching child file.
 * @param buf The buffer to read the data from
 * @param bytes The number of bytes to write
 * @return (platform dependent) The number of bytes written, or an error code
 */
DBCOptNumber dbc_fileWrite(DBCOptFile* file, const void* buf, size_t bytes);

/** Move the cursor in a file
 * @param file The file to modify the state of. Must be a text, binary, or matching child file
 * @param offset The amount to move by
 * @param whence The location to move relative to
 * @return The resulting location of the cursor in the file. 0 on failure
 */
DBCOptNumber dbc_fileSeek(DBCOptFile* file, ssize_t offset, int whence);

/** Retrieve the position of the cursor in a file
 * @param file The file to query. Must be a text, binary, or matching child file.
 * @return The current position of the cursor. 0 on failure
 */
DBCOptNumber dbc_fileTell(DBCOptFile* file);

/** Delete a file
 * @param path The path to the file to delete
 * @return ErrorCode (platform dependent)
 */
ErrorCode dbc_fileDelete(strview path);

/** Truncate a file at the position of the read head. Everything after that will be deleted.
 * @param file The file to truncate
 * @return ErrorCode (platform dependent)
 */
ErrorCode dbc_fileTruncate(DBCOptFile* file);



/** Guarantees an exact number of bytes will be written to the file, as long
 * as all writes succeed. Equivalent to dbc_fileWrite in a loop.
 * @param file The file to write to. Must be a text, binary, or matching child file.
 * @param buf The buffer to read the data from
 * @param bytes The number of bytes to write
 * @return (platform dependent) The number of bytes written, or an error code
*/
DBCOptNumber dbc_fileWriteExact(DBCOptFile* file, const void* buf, size_t bytes);


/** Query a file's size
 * @param path The path of the file
 * @return The size of the file. 0 on failure
 */
size_t dbc_fileSize(strview path);

/** Check if a file exists
 * @param path The path of the file
 * @return Whether the file exists
 */
bool dbc_fileExists(strview path);

typedef struct DBCFileInfo {
    size_t size;
    Timestamp creationTime;
    Timestamp lastModified;
    bool isDir;
} DBCFileInfo;

/** Get the file info for a file
 *
 * @param path The path to the file
 * @param finfo The returned file info
 * @return (platform dependent)
 */
ErrorCode dbc_fileInfo(strview path, DBCFileInfo* finfo);


/** Read the entire contents of a file into a strbuf
 * @param file The file to read from
 * @param buf The file to read into
 * @return An optional size, indicating how much was read, or an erron on failure
 */
DBCOptNumber dbc_fileReadIntoStrbuf(DBCOptFile* file, strbuf* buf);

/** Read the entire contents of a file path into a string
 * @param path The path to the file to read
 * @return A string containing the file's contents. NULL on failure
 */
str* dbc_fileReadAllAsText(strview path);


typedef void* DBCDirIter;

typedef enum DBCDirEntryType {
    DBC_DIRENT_END,
    DBC_DIRENT_FILE,
    DBC_DIRENT_DIR,
    DBC_DIRENT_SYMLINK,
    DBC_DIRENT_OTHER,
} DBCDirEntryType;

#define DBC_DIRENT_MAX_NAME_LEN 256

typedef struct DBCDirEntry {
    char name[DBC_DIRENT_MAX_NAME_LEN];
    DBCDirEntryType type;
    size_t fileSize;
    Timestamp created;
    Timestamp lastModified;
} DBCDirEntry;

typedef struct DBCDirIterContext {
    DBCAllocator* allocator;
    bool skipDetails; // Some platforms ignore, but if true, only name and type are emitted
} DBCDirIterContext;

/** Open a directory for iterating its contents
 *
 * @param path The path to the directory
 * @param dirOut The returned iterator, NULL on failure
 * @param ctx (optional) The additional settings to use
 * @return (platform dependent)
 */
ErrorCode dbc_dirIter(strview path, DBCDirIter** dirOut, DBCDirIterContext* nullable ctx);

/** Close a directory iterator */
void dbc_dirClose(DBCDirIter* dir);

/** Get the next entry in a directory iterator. Type is set to DBC_DIRENT_END
 * if it's the last entry.
 *
 * @param dir The iterator
 * @param entryOut The return entry
 * @return (platform dependent)
 */
ErrorCode dbc_dirNext(DBCDirIter* dir, DBCDirEntry* entryOut);


typedef struct DBCMkdirContext {
    struct {
        int perms;          // Defaults to 0755
        bool recursive;     // Defaults to false
    } linuxconf;
} DBCMkdirContext;

/** Create a directory
 *
 * @param path The path to create the directory at
 * @param ctx (optional) additional settings to use while creating the directory
 * @return (platform dependent)
 */
ErrorCode dbc_mkdir(strview path, DBCMkdirContext* nullable ctx);


/** Open a library for loading symbols from
 * @param path The system path to load from
 * @param ctx (optional) A context to control behavior of the library
 * @param libOut The lcoation to write the libary to
 * @return (platform dependent)
 */
ErrorCode dbc_libraryOpen(strview path, DBCLibContext* nullable ctx, DBCLibrary* libOut);

/** Close a library
 * @param library The library to close
 */
void dbc_libraryClose(DBCLibrary library);

/** Load a symbol from the library
 * @param library The library to load the symbol from
 * @param name The name of the symbol to load
 * @param symbolOut The location to write the symbol to if found, or NULL otherwise
 * @return (platform dependent)
 */
ErrorCode dbc_librarySymbol(DBCLibrary library, const char* name, void** symbolOut);


/** Attempt to locate a library on the system. While platform dependent, it should (roughly) work like:
 * 1. Check the local folder
 * 2. Use any system tools like ldconfig
 * 3. Check known system paths
 *
 * @param name The full name of the library to find, with extension
 * @param bufOut The buffer to write the path into
 * @return (platform dependent) An error code representing the operation status
 */
ErrorCode dbc_libraryLocate(const char* name, strbuf* bufOut);

/** Attempt to locate an executable on the system. While platform dependent, it should (roughly) work like:
 * 1. Check the local folder
 * 2. Check the system's PATH
 *
 * @param name The executable name
 * @param bufOut The buffer to write the path into
 * @return (platform dependent) An error code representing the operation status
 */
ErrorCode dbc_executableLocate(const char* name, strbuf* bufOut);

typedef ErrorCode (*DBCLoaderFunc)(DBCLibrary library, const char* name, void** symbolOut);

CPPEND
#endif //DBC_FILE_H

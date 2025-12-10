#ifndef DBC_OS_H
#define DBC_OS_H

#include "dbc/core/allocator.h"
#include "dbc/core/stream.h"

CPPGUARD

/** Write some text to the current process's stdout
 * @param buf A pointer to the data to write
 * @param amt The number of bytes to write
 * @return An optional size - an error code, or the number of bytes written
 */
DBCOptNumber dbc_stdoutWrite(const char* buf, size_t amt);

/** Write some text to the current process's stderr
 * @param buf A pointer to the data to write
 * @param amt The number of bytes to write
 * @return An optional size - an error code, or the number of bytes written
 */
DBCOptNumber dbc_stderrWrite(const char* buf, size_t amt);

/** Read some text from the current process's stdin
 * @param buf The buffer to read the data into
 * @param amt The maximum number of bytes to read
 * @return An optional size - an error code, or the number of bytes actually read
 */
DBCOptNumber dbc_stdinRead(char* buf, size_t amt);

/** Allocate N pages
 * @param count The number of pages to get
 * @return The allocated memory, or NULL on failure
*/
void* dbc_pageAlloc(size_t count);

/** Free a block of allocated pages
 * @param pages The pages
 */
void dbc_pageFree(void* pages);

/** Get the exact size of a page on this machine */
size_t dbc_pageSize(void);

/** Insert a page into the linked list of pages. Freeing a page
 * in a linked list of pages will free all pages that occur after it
 * @param start The page that you want to link from
 * @param next The page that you want to link to
 */
void dbc_pageChain(void* start, void* next);

/** Retrieve the next page in a page linked list
 * @param page The current page
 * @return The next page in the linked list, or NULL if one is not present
 */
void* dbc_pageNext(void* page);

/** Retrieve a page by index in a page linked list.
 * @param page The linked list
 * @param index The index to fetch
 * @return The found page, or NULL if out of bounds
 */
void* dbc_pageByIndex(void* page, size_t index);

/** Get the number of pages in a page allocation */
size_t dbc_pageAllocCount(void* page);

/** Get the amount of space lost to tracking data. The formula
 * for using this is
 * 
 * size_t allocationUsableArea = (dbc_pageSize() * numberOfPages) - dbc_pageOverhead()
 * 
*/
size_t dbc_pageOverhead(void);

/** Retrieve the page header for the current page. To actually use it,
 * you'll have to cast it to the appropriate OS-specific type.
 *
 * @param page The page to get the header of
 * @return The header, or NULL for NULL pages
*/
void* dbc_pageHeader(void* page);

/** Get the environment pointer for the current process */
const char** dbc_getEnvp(void);

/** Get a specific environment variable for the current process */
const char* dbc_getEnv(const char* name);

typedef DBCOptStream DBCOptProc;

typedef struct DBCProcessCTX_t {
    DBCAllocator* alloc;
    bool isWritable;        // Defaults to false
    bool isReadable;        // Defaults to true
    bool isBlocking;        // Defaults to true
    bool waitForExit;       // Defaults to true
    bool checkPath;         // Defaults to true
} DBCProcessCTX;

/** Spawn a child process with a duplex pipe connection for reading and writing from it.
 * @param exec The program to execute
 * @param args (optional) A null-terminated array of arguments to pass to the program
 * @param ctx (optional) A DBCProcessCTX to configure parameters of the child process
 * @return An optional process handle
 */
DBCOptProc dbc_processSpawn(const char* exec, const char** nullable args, DBCProcessCTX* nullable ctx);

/** Close a child process that was opened. Must always be called on any spawned proceses.
 * @param process The process to close
 */
void dbc_processClose(DBCOptProc* process);

/** Get the return code of a spawn process.
 * @param process The process to get the return code for
 * @return The process's return code
 */
int dbc_processReturnCode(DBCOptProc* process);

/** Close a process's stdin, making it impossible to write to it
 * @param process The process to modify
 */
void dbc_processCloseStdin(DBCOptProc* process);

/** Immediately execute a process, waiting for it to exit, and
 * return its exit code. Not possible to read/write to the child
 * process with this interface. If that's needed, use processSpawn
 *
 * @param exec The program to execute
 * @param args (optional) A null-terminated array of arguments to pass to the program
 * @return The program's exit code
 */
int dbc_processExec(const char* exec, const char** nullable args);

/** Halt execution of the program
 *  @param code The program's exit code
 */
DBC_NORETURN void dbc_exit(int code) noexcept;

CPPEND

#endif
 
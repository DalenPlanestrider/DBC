#ifndef DBC_DEBUG_H
#define DBC_DEBUG_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

#define DBC_BACKTRACE_MAX 64
typedef struct {
    DBCAllocator* alloc;
    int count;
    str* pointers[DBC_BACKTRACE_MAX];
} DBCBacktrace;

/** Take a backtrace at the current point of execution.
* @param alloc The allocator to create the trace with. NULL for the global allocator.
* @return A pointer to an allocated backtrace, or NULL on failure
*/
DBCBacktrace* dbc_backtraceInit(DBCAllocator* nullable alloc);

/** Deinitialize a backtrace. NULL safe. */
void dbc_backtraceDeinit(DBCBacktrace* trace);

typedef enum {
    DBC_MEMPROT_NONE = 0x00,
    DBC_MEMPROT_READ = 0x01,
    DBC_MEMPROT_WRITE = 0x02,
    DBC_MEMPROT_EXEC = 0x04,
} DBCMemProtFlags;

typedef struct DBCMemoryMapping {
    void* pageBegin;
    void* pageEnd;
    size_t bytes;
    size_t pages;
    DBCMemProtFlags protFlags;
} DBCMemoryMapping;

ErrorCode dbc_getMemoryMappings(DBCMemoryMapping* mappings, size_t* mappingCount, size_t max);


#ifdef DBC_INTERNAL
ErrorCode __dbc_constructor_debug(void);
ErrorCode __dbc_destructor_debug(void);
#endif

#endif
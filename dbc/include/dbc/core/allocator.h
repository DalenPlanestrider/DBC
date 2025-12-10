#ifndef DBC_ALLOCATOR_H
#define DBC_ALLOCATOR_H

#include "dbc/core/core.h"

CPPGUARD

/** Align a value forward. Alignment must be a power of two.
* @param addr The pointer or value to align
* @param alignment The alignment to align to. Must be power of two.
* @return The aligned value
*/
uintptr_t dbc_alignForward(uintptr_t addr, size_t alignment);

/* ################### */
/* Allocator interface */
/* ################### */

typedef uint32_t DBCAllocatorTraits;
#define DBC_ALLOCATOR_INITIALIZED         0x00000001        // Ready for use
#define DBC_ALLOCATOR_FIXED_SIZE          0x00000003        // Can only make fixed-size blocks. Size ignored on alloc
#define DBC_ALLOCATOR_INDIVIDUAL_FREE     0x00000004        // Can free individual pointers. Else, free is a no op
#define DBC_ALLOCATOR_ARENA_FREE          0x00000008        // Can reset the whole arena at once
#define DBC_ALLOCATOR_THREAD_SAFE         0x00000010        // Is thread safe
#define DBC_ALLOCATOR_NO_REALLOC          0x00000020        // Does not support realloc
#define DBC_ALLOCATOR_CHECKPOINT          0x00000040        // Supports checkpoint creation/rollback
#define DBC_ALLOCATOR_REFCOUNTED          0x00000080        // Supports refcounting pointers

#define DBC_ALLOC_OP_NONE 0             // Sig: ()
#define DBC_ALLOC_OP_ALLOC 1            // Sig: (size_t bytes, void** ptrOut)
#define DBC_ALLOC_OP_FREE 2             // Sig: (void* ptrIn)
#define DBC_ALLOC_OP_REALLOC 3          // Sig: (void* ptrIn, size_t bytes, void** ptrOut)
#define DBC_ALLOC_OP_RESET 4            // Sig: ()
#define DBC_ALLOC_OP_DEINIT 5           // Sig: ()
#define DBC_ALLOC_OP_BLOCKSIZE 6        // Sig: (size_t* valOut)
#define DBC_ALLOC_OP_PUSH_CHECK 7       // Sig: ()
#define DBC_ALLOC_OP_POP_CHECK 8        // Sig: ()
#define DBC_ALLOC_OP_INCREMENT 9        // Sig: (void* ptrIn)

/** The allocator interface all allocators must conform to. When creating a custom allocator,
 *  either use this directly, or if you must create a custom type, use this as the FIRST field
 *  in your struct.
 */
typedef struct DBCAllocator {
    DBCAllocatorTraits traits;
    ErrorCode code;
    ErrorCode (*dispatch)(void* self, uint32_t optype, ...);
    ErrorCode (*dispatchVA)(void* self, uint32_t optype, va_list args);
} DBCAllocator;

/* #################### */
/* Allocator operations */
/* #################### */


/** Check if an allocator supports a particular trait
 * @param allocator The allocator to check
 * @param trait The trait to check for
 * @return Whether the trait is supported
 */
bool dbc_allocatorHasTrait(void* allocator, DBCAllocatorTraits trait);

/** Allocate a block of memory
 * @param alloc The allocator
 * @param bytes The number of bytes to allocate. Not all allocators need respect this parameter
 * @return The memory, or NULL on failure
 */
void* dbc_alloc(void* alloc, size_t bytes);

/** Free a block of memory. Not all allocators support this operation.
 * @param alloc The allocator
 * @param ptr The pointer to free (that must have come from this allocator)
 */
void dbc_free(void* alloc, void* ptr);

/** Resize a block of memory. Not all allocators support this operation
 * @param alloc The allocator
 * @param ptr The pointer to resize
 * @param bytes The new requested size
 * @return The resized pointer, or NULL on failure
 */
void* dbc_realloc(void* alloc, void* ptr, size_t bytes);

/** Reset the allocator, marking all of its memory unused. Not all allocators support this operation
 * @param alloc The allocator to reset
 */
void dbc_allocatorReset(void* alloc);

/** Clean up any resources used by the allocator. Resettables must reset during this. Non-resettables
 * will leak any remaining memory if not manually cleaned up before this call
 * @param alloc The allocator to deinit
 */
void dbc_allocatorDeinit(void* alloc);

/** For fixed size allocators, get the block size they allocate. Not all allocators support this operation.
 * @param alloc The allocator
 * @return The block size, or 0 for no block size
 */
size_t dbc_allocatorBlockSize(void* alloc);

/** Push a checkpoint onto the checkpoint stack. When it's popped,
 * any allocations created since this function was called are freed.
 * @param alloc The allocator
 * @return ERR_SYSCALL_FAIL if a system allocation failed
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_allocatorCheckpointPush(void* alloc);

/** Pop a checkpoint, freeing any memory since last checkpoint
 * creation. Safe to call with no checkpoints present
 * @param alloc The allocator
 */
void dbc_allocatorCheckpointPop(void* alloc);

/** Increment the refcount for a pointer from an
 * allocator that supports refcounting
 * @param alloc The allocator the pointer came from
 * @param ptr The pointer
 */
ErrorCode dbc_refctIncrement(void* alloc, void* ptr);

/** Equivalent to memory = curSize == 0 ? alloc(alloc, targetSize) : realloc(alloc, memory, targetSize)
 *
 * @param alloc The allocator
 * @param memory The existing memory pointer, or NULL if one is not present
 * @param curSize The current size of the memory region, 0 if no memory is allocated
 * @param targetSize The size desired
 * @return The resized memory, or NULL on failure
 */
void* dbc_allocOrResize(void* alloc, void* memory, size_t curSize, size_t targetSize);

/** Set only the new portion of memory to zero. Handles both initial allocations
 * and reallocs.
 *
 * @param memory The memory to set
 * @param oldSize How big the memory was before. 0 if this is the first alloc.
 * @param newSize How bit the memory is now.
 */
void dbc_zeroNewMemory(void* memory, size_t oldSize, size_t newSize);

/* ########################### */
/* Existing allocators offered */
/* ########################### */


#if !DBC_FREESTANDING
/** Init a mallocator - an allocator that just wraps the system libc's malloc
* @param mallocator The mallocator to init
* @return ERR_SUCCESS
* @return ERR_ILLEGAL_PARAMS - if mallocator is NULL
*/
ErrorCode dbc_mallocatorInit(DBCAllocator* mallocator);
#endif

/** Init a page allocator - an allocator that grabs OS pages.
* Each alloc call always allocates exactly one page. Realloc operations not permitted.
* @param pageAllocator The page allocator to init
* @return platform dependent
*/
ErrorCode dbc_pageAllocatorInit(DBCAllocator* pageAllocator);

typedef struct DBCBump_t {
    DBCAllocator base;
    void* mem;
    void* head;
    size_t size;
} DBCBump;

/** Initialize a bump allocator. The bump allocator does not allocate memory directly,
* it merely dices up an existing buffer, and just OOMs when it runs out. Supports
* resetting, but not freeing.
*
* @param bump The allocator to init
* @param mem The backing memory
* @param bytes The size of the backing memory in bytes
*/
ErrorCode dbc_bumpAllocatorInit(DBCBump* bump, void* mem, size_t bytes);

typedef struct DBCArena_t {
    DBCAllocator base;
    void* chainStart;
    void* curBlock;
    void* curHead;
    size_t curBlockCount;
} DBCArena;


/** Initialize an arena allocator. Like a bump allocator in that it merely
* advances a pointer, but unlike the bump allocator, will acquire new pages
* as necessary. Supports resetting, but not freeing
*
* @param arena The allocator to init
*/
ErrorCode dbc_arenaAllocatorInit(DBCArena* arena);


typedef struct {
    DBCAllocator base;
    void* checkpointStack;
    void* pageList;
    ssize_t currentChkIndex;
    size_t chunkSize;

    bool debugPrints;
} DBCCheckpointAllocator;

/** Create a checkpoint allocator.
 * @param checkpoint The allocator to initialize
 * @return ERR_ALLOC_FAIL on system page acquisition failure
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_checkpointAllocatorInit(DBCCheckpointAllocator* checkpoint);

typedef struct {
    DBCAllocator base;
    void* pageList;
    void* head;
    bool refct;
    size_t chunkSize;
    size_t typeSize;
    size_t nodeSize;
    void (*destructor)(void* self);
} DBCPoolAllocator;

/** Create a pool allocator.
 * @param pool The pool allocator to initialize
 * @param typeSize The size of the type stored in the pool allocator
 * @return ERR_ALLOC_FAIL on system page acquisition failure
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_poolAllocator(DBCPoolAllocator* pool, size_t typeSize);

/** Retrieve the global allocator
* @return The global allocator
*/
DBCAllocator* dbc_globalAllocator(void);

/** Set the global allocator. Whatever pointer is supplied must last the duration of the program
* @param allocator The allocator to use
*/
void dbc_globalAllocatorSet(DBCAllocator* allocator);

/** Get the scratch allocator, which is intended for short lived allocations that only
 * live for the around the lifetime of a function's frame. Note that it is thread local.
 */
DBCAllocator* dbc_scratchAllocator();

/** Set the scratch allocator for the current thread.*/
void dbc_scratchAllocatorSet(DBCAllocator* allocator);

/** Returns true if the passed allocator is not the scratch allocator
* Primarily used to ensure scratch isn't being passed down function boundaries
* in ways it shouldn't be
*/
bool dbc_notScratch(DBCAllocator* allocator);

/** Push a scope onto the scratch allocator, if it's a checkpoint allocator */
#define DBC_SCRATCH_PUSH() dbc_allocatorCheckpointPush(dbc_scratchAllocator())
/** Pop a scope from the scratch allocator, if it's a checkpoint allocator */
#define DBC_SCRATCH_POP() dbc_allocatorCheckpointPop(dbc_scratchAllocator());


/** Tracks the location/size/address of pointers allocated by other allocators,
 * and prints the full stack trace of all of them on destruction. The global allocator
 * is automatically wrapped with one of these in debug mode.
 */
typedef struct DBCLeakTracker {
    DBCAllocator base;
    DBCAllocator* realAllocator;
    void* trackArray;
    size_t ptrCount;
    DBCAllocator mallocator;
} DBCLeakTracker;

/** Initialize a leak tracker.
 * @param wrapper The tracking wrapper to initialize
 * @param allocator The allocator to track
 * @return ERR_ALLOC_UNSUITABLE if it's an allocator that can't be tracked
 * @return ERR_ALLOC_FAIL on system page acquisition failure
 * @return ERR_SUCCESS otherwise
 */
ErrorCode dbc_leakTracker(DBCLeakTracker* wrapper, DBCAllocator* allocator);

/** Get the number of pointers currently allocated by the child allocator.
 * @param wrapper The tracker
 * @return The number of allocated pointers
 */
size_t dbc_leakTrackerAllocCount(DBCLeakTracker* wrapper);

#define KILOBYTES(num) num * 1024ull
#define MEGABYTES(num) KILOBYTES(num) * 1024ull
#define GIGABYTES(num) MEGABYTES(num) * 1024ull


#ifdef DBC_INTERNAL
ErrorCode __dbc_constructor_memory(void);
ErrorCode __dbc_destructor_memory(void);
#endif


CPPEND


#endif //DBC_ALLOCATOR_H
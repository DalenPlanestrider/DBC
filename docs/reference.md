# Core Module
The core features DBC and most programs can't go without.
## Functions
### init
```c
ErrorCode dbc_init(int arg, const char* argv)
```
Initialize DBC. Not required to call this if you're using `dbc_main` from entrypoint.h
#### Parameters
* `argc` - main's argc
* `argv` - main's argv
#### Returns
Platform dependent error code

### deinit
```c
ErrorCode dbc_deinit()
```
Deinitialize DBC. Not required to call this if you're using `dbc_main` from entrypoint.h
#### Returns
Platform dependent error code

### getStoredArgc
```c
int dbc_getStoredArgc()
```
#### Returns
The argc stored from `dbc_init`

### getStoredArgv
```c
const char* const* dbc_getStoredArgv()
```
#### Returns
The argv stored from `dbc_init`

### errName
```c
const char* dbc_errName(ErrorCode code)
```
Given an error code, get a C-string representing the name of the error.
#### Parameters
* `code` - The code to get the name of
#### Returns
The name of the error, or "Unknown error code" if it's an unrecognized error

### alignForward
```c
uintptr_t dbc_alignForward(uintptr_t addr, size_t alignment)
```
Align an address or value to to a power of two
#### Parameters
* `addr` - The address or value to align
* `alignment` - The power of two to align to
#### Returns
The aligned value

### allocatorHasTrait
```c
bool allocatorHasTrait(void* allocator, AllocatorTraits trait)
```
Check if an allocator supports a particular trait.
#### Parameters
* `allocator` - The allocator to check
* `trait` - The trait to check for. See `DBCAllocatorTraits`.
#### Returns
True if the allocator has the trait, false otherwise

### alloc
```c
void* dbc_alloc(void* alloc, size_t bytes)
```
Allocate some memory.
#### Parameters
* `alloc` - The allocator to allocate from
* `bytes` - The number of bytes to allocate. Not all allocators respect this parameter.
#### Returns
The pointer to the allocated memory, or NULL on failure. On failure,
the allocator's code field is set.

### free
```c
void dbc_free(void* alloc, void* ptr)
```
Free a piece of memory. For allocators with reference counting
(indicated by the trait DBC_ALLOCATOR_REFCOUNTED), this
acts as the decrement for reference counts.
#### Parameters
* `alloc` - The allocator to allocate from
* `ptr` - The pointer to free - must be allocated from the provided allocator

### realloc
```c
void* dbc_realloc(void* alloc, void* ptr, size_t bytes);
```
Resize a piece of memory
#### Parameters
* `alloc` - The allocator the pointer came from, and to allocate new memory from
* `ptr` - The existing pointer to resize
* `bytes` - The desired size to reallocate to
#### Returns
The pointer to the allocated memory, or NULL on failure. On failure,
the allocator's code field is set.

### allocatorReset
```c
void dbc_allocatorReset(void* alloc)
```
Reset an allocator, freeing all memory it has allocated.
Not all allocators support this, it's continent on the trait
DBC_ALLOCATOR_ARENA_FREE.
#### Parameters
* `alloc` - The allocator to reset

### allocatorDeinit
```c
void dbc_allocatorDeinit(void* alloc)
```
Clean up all resources used by the allocator. Resettable allocators reset during
this operation, but non-resettables will not clean up any allocated memory, and
will leak said memory if not freed before this call.
#### Parameters
* `alloc` - The allocator to deinit

### allocatorBlockSize
```c
size_t dbc_allocatorBlockSize(void* alloc)
```
If an allocator has a fixed block size, query that block size. Not all allocators
support this operation, it's contingent on the trait DBC_ALLOCATOR_FIXED_SIZE.
#### Parameters
* `alloc` - The allocator to query
#### Returns
The allocator's block size, or 0 if not applicable.

### allocatorCheckpointPush
```c
ErrorCode dbc_allocatorCheckpointPush(void* alloc)
```
For allocators that support checkpointing (indicated by having
the trait DBC_ALLOCATOR_CHECKPOINT), push a checkpoint. This
creates a temporary scope which popping will later free all memory
allocated between the two calls.
#### Parameters
* `alloc` - The allocator to create a checkpoint in
#### Returns
* `ERR_SYSCALL_FAIL` - if a system allocation failed
* `ERR_SUCCESS` - otherwise

### allocatorCheckpointPop
```c
void dbc_allocatorCheckpointPop(void* alloc)
```
For allocators that support checkpointing (indicated by having
the trait DBC_ALLOCATOR_CHECKPOINT), pop a checkpoint. This frees
all memory allocated since the last call to `dbc_allocatorCheckpointPush`
#### Parameters
* `alloc` - The allocator to pop

### refctIncrement
```c
ErrorCode dbc_refctIncrement(void* alloc, void* ptr)
```
For allocators that support refcounting (indicated by having
the trait DBC_ALLOCATOR_REFCOUNTED), increment a pointer's reference
count.
#### Parameters
* `alloc` - The allocator the pointer came from
* `ptr` - The pointer to increment
#### Returns
TODO: What does this return? lol

### allocOrResize
```c
void* dbc_allocOrResize(void* alloc, void* memory, size_t curSize, size_t targetSize)
```
A utility function to handle either initial allocation, or resizing of a block of memory. Equivalent to 
```
memory = curSize == 0 ? alloc(alloc, targetSize) : realloc(alloc, memory, targetSize)
```
#### Parameters
* `alloc` - The allocator to use
* `memory` - The existing memory, or NULL if none
* `curSize` - The current size of the memory, or 0 if none
* `targetSize` - The desired size of the memory
#### Returns
The resized or new memory, or NULL on failure. On failure, the allocator's
code field is set.

### zeroNewMemory
```c
void dbc_zeroNewMemory(void* memory, size_t oldSize, size_t newSize)
```
Zero only the new region of a block of memory that has been allocated or resized.
#### Parameters
* `memory` - The beginning of the memory
* `oldSize` - How big the memory used to be, or 0 if this is the initial allocation
* `newSize` - The new size of the memory

### mallocatorInit
```c
ErrorCode dbc_mallocatorInit(DBCAllocator* mallocator)
```
Create a mallocator - an allocator that wraps the system libc's malloc.
#### Parameters
* `mallocator` - The mallocator to init
#### Returns
* `ERR_ILLEGAL_PARAMS` - if `mallocator` is NULL
* `ERR_SUCCESS` - otherwise

### pageAllocatorInit
```c
ErrorCode dbc_pageAllocatorInit(DBCAllocator* pageAllocator)
```
Create a page allocator - an allocator that directly maps system pages.
For the bytes parameter, it allocates a number of pages to fit that many bytes.
Its block size it returns is the usable area of a single page.
#### Parameters
* `pageAllocator` - The page allocator to init
#### Returns
A platform dependent error code

### bumpAllocatorInit
```c
ErrorCode dbc_bumpAllocatorInit(DBCBump* bump, void* mem, size_t bytes)
```
Initialize a bump allocator. The bump allocator does not allocate memory directly,
it merely dices up an existing buffer, and just OOMs when it runs out. Supports
resetting, but not freeing.
#### Parameters
* `bump` - The bump allocator to init
* `mem` - The backing memory
* `bytes` - How big the backing memory is
#### Returns
TODO: what does this return lol?

### arenaAllocatorInit
```c
ErrorCode dbc_arenaAllocatorInit(DBCArena* arena)
```
Initialize an arena allocator. Like a bump allocator in that it merely
advances a pointer, but unlike the bump allocator, will acquire new pages
as necessary. Supports resetting, but not freeing.
#### Parameters
* `arena` - The arena to init
#### Returns
TODO: what does this return lol?

### checkpointAllocatorInit
```c
ErrorCode dbc_checkpointAllocatorInit(DBCCheckpointAllocator* checkpoint)
```
Create a checkpoint allocator, an arena which supports rolling back
to a specified checkpoint.
#### Parameters
* `checkpoint` - The checkpoint allocator to init
#### Returns
* `ERR_ALLOC_FAIL` - on system page acquisition failure
* `ERR_SUCCESS` - otherwise


# System Module
The OS and hardware abstraction layer

# Math Module
Floating point, vector, matrix, quaternion, and RNG math

# Container Module
Generic containers of various flavors

# Format Module
File format readers and parsers

# Window Module
Window and surface management

# Render Module
2D/3D rendering layer
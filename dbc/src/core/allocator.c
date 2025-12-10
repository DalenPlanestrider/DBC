#include "dbc/core/allocator.h"
#include "dbc/core/log.h"
#include "dbc/system/os.h"
#include "dbc/math/math.h"
#include "dbc/core/debug.h"

bool dbc_allocatorHasTrait(void* allocator, DBCAllocatorTraits trait) {
    DBCAllocator* a = allocator;
    return a && a->traits & trait;
}

void* dbc_alloc(void* alloc, size_t bytes) {
    DBC_ASSERT(alloc, "Null allocator->alloc called");

    DBCAllocator* a = alloc;

    void* ret = NULL;
    a->code = a->dispatch(a, DBC_ALLOC_OP_ALLOC, bytes, &ret);

    return ret;
}

void dbc_free(void* alloc, void* ptr) {
    DBC_ASSERT(alloc, "Null allocator->free called");
    if (!ptr) { return; }

    DBCAllocator* a = alloc;
    a->code = a->dispatch(a, DBC_ALLOC_OP_FREE, ptr);
}

void* dbc_realloc(void* alloc, void* ptr, size_t bytes) {
    DBC_ASSERT(alloc, "Null allocator->realloc called");
    if (!ptr) { return NULL; }

    DBCAllocator* a = alloc;

    void* ret = NULL;
    a->code = a->dispatch(a, DBC_ALLOC_OP_REALLOC, ptr, bytes, &ret);

    return ret;
}

void dbc_allocatorReset(void* alloc) {
    DBC_ASSERT(alloc, "Null allocator->reset called");

    DBCAllocator* a = alloc;
    a->code = a->dispatch(a, DBC_ALLOC_OP_RESET);
}


void dbc_allocatorDeinit(void* alloc) {
    DBC_ASSERT(alloc, "Null allocator->deinit called");

    DBCAllocator* a = alloc;

    a->dispatch(a, DBC_ALLOC_OP_DEINIT);
}

size_t dbc_allocatorBlockSize(void* alloc) {
    DBC_ASSERT(alloc, "Null allocator->blockSize called");

    DBCAllocator* a = alloc;

    size_t sz = 0;
    a->code = a->dispatch(a, DBC_ALLOC_OP_DEINIT, &sz);

    return sz;
}

ErrorCode dbc_allocatorCheckpointPush(void* alloc) {
    DBC_ASSERT(alloc, "Null allocator->pushCheckpoint called");

    DBCAllocator* a = alloc;

    return a->code = a->dispatch(a, DBC_ALLOC_OP_PUSH_CHECK);
}

void dbc_allocatorCheckpointPop(void* alloc) {
    DBC_ASSERT(alloc, "Null allocator->popCheckpoint called");

    DBCAllocator* a = alloc;

    a->code = a->dispatch(a, DBC_ALLOC_OP_POP_CHECK);
}

ErrorCode dbc_refctIncrement(void* alloc, void* ptr) {
    DBC_ASSERT(alloc, "Null allocator->refctIncrement called");

    DBCAllocator* a = alloc;

    return a->code = a->dispatch(a, DBC_ALLOC_OP_INCREMENT, ptr);
}

void* dbc_allocOrResize(void* alloc, void* memory, size_t curSize, size_t targetSize) {
    if (curSize == 0) {
        return dbc_alloc(alloc, targetSize);
    }
    else if (targetSize > curSize) {
        return dbc_realloc(alloc, memory, targetSize);
    }
    else {
        return memory;
    }
}


void dbc_zeroNewMemory(void* memory, size_t oldSize, size_t newSize) {
    DBC_ASSERT(newSize > oldSize, "The allocation shrunk!");

    if (oldSize == 0) {
        memset(memory, 0, newSize);
    }
    else {
        uint8_t* newStart = memory;
        newStart += oldSize;
        size_t newLength = newSize - oldSize;
        memset(newStart, 0, newLength);
    }
}


uintptr_t dbc_alignForward(uintptr_t addr, size_t alignment) {
    return (addr + (alignment - 1)) & ~(alignment - 1);
}


ErrorCode __dbc_defaultDispatch(void* self, uint32_t optype, ...) {
    va_list args;
    va_start(args, optype);
    ErrorCode code = ((DBCAllocator*)self)->dispatchVA(self, optype, args);
    va_end(args);
    return code;
}




static ErrorCode __dbc_bumpDispatchVA(void* self, uint32_t optype, va_list args) {
    ErrorCode code = ERR_SUCCESS;
    DBCBump* bump = self;

    switch(optype) {
        case DBC_ALLOC_OP_RESET: {
            bump->head = bump->mem;
            break;
        }
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            size_t used = (uint8_t*)bump->head - (uint8_t*)bump->mem;
            size_t remain = bump->size - used;

            size_t realAmount = dbc_alignForward(bytes, DBC_ALIGNMENT);

            if (realAmount <= remain) {
                *retptr = bump->head;
                bump->head = ((uint8_t*)bump->head) + realAmount;
            }
            else {
                code = ERR_INSUFFICIENT_SPACE;
            }
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            memset(bump, 0, sizeof(*bump));
            break;
        }
        default:
            code = ERR_NOT_SUPPORTED;
            break;
    }

    return code;
}

ErrorCode dbc_bumpAllocatorInit(DBCBump* bump, void* mem, size_t bytes) {
    bump->base = (DBCAllocator){
        .traits = DBC_ALLOCATOR_INITIALIZED | DBC_ALLOCATOR_ARENA_FREE | DBC_ALLOCATOR_NO_REALLOC,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_bumpDispatchVA,
    };

    bump->mem = mem;
    bump->head = mem;
    bump->size = bytes;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_arenaAlloc(DBCArena* arena, size_t b, void** ptrOut) {
    size_t curblockTotal = (arena->curBlockCount * dbc_pageSize()) - dbc_pageOverhead();
    size_t curblockUsed = (uint8_t*)arena->curHead - (uint8_t*)arena->curBlock;
    size_t curblockAvail = curblockTotal - curblockUsed;

    size_t realAmount = dbc_alignForward(b + sizeof(size_t), DBC_ALIGNMENT);

    if (realAmount <= curblockAvail) {
        void* base = arena->curHead;
        arena->curHead = (uint8_t*)arena->curHead + realAmount;

        size_t* sizeptr = base;
        *sizeptr = b;

        *ptrOut = sizeptr + 1;
    }
    else {
        // Calculate how many pages we need
        size_t requiredPages = 1;
        while(((requiredPages * dbc_pageSize()) - dbc_pageOverhead()) < realAmount) {
            requiredPages++;
        }

        void* newBlock = dbc_pageAlloc(requiredPages);
        if (!newBlock) { return ERR_SYSCALL_FAIL; }

        dbc_pageChain(arena->chainStart, newBlock);

        // Set the new block as current
        arena->curBlock = newBlock;
        arena->curHead = arena->curBlock;
        arena->curBlockCount = requiredPages;

        void* base = arena->curHead;
        arena->curHead = (uint8_t*)arena->curHead + realAmount;


        size_t* sizeptr = base;
        *sizeptr = b;

        *ptrOut = sizeptr + 1;
    }

    return ERR_SUCCESS;
}

static ErrorCode __dbc_arenaRealloc(DBCArena* a, void* ptr, size_t b, void** ptrOut) {
    size_t* sizeptr = ptr;
    sizeptr--;

    size_t existing = *sizeptr;

    if (existing >= b) {
        *ptrOut = ptr;
        return ERR_SUCCESS;
    }

    void* newm = NULL;
    ErrorCode code;

    if ((code = __dbc_arenaAlloc(a, b, &newm))) { return code; }
    memcpy(newm, ptr, existing);

    *ptrOut = newm;
    return ERR_SUCCESS;
}

static void __dbc_arenaReset(DBCArena* arena) {

    size_t totalPages = 0;
    size_t totalBlocks = 0;

    void* cur = arena->chainStart;

    do {
        totalPages += dbc_pageAllocCount(cur);
        cur = dbc_pageNext(cur);
        totalBlocks++;
    } while(cur);

    // If we have more than 1 block, coalesce
    if (totalBlocks > 1) {
        dbc_pageFree(arena->chainStart);
        arena->chainStart = dbc_pageAlloc(totalPages);
        arena->curBlock = arena->chainStart;
        arena->curBlockCount = totalPages;
        arena->curHead = arena->curBlock;
    }
    else { // else, just reset our head
        arena->curHead = arena->curBlock;
    }
}

static void __dbc_arenaDeinit(DBCArena* arena) {
    dbc_pageFree(arena->chainStart);
    memset(arena, 0, sizeof(DBCArena));
}

static ErrorCode __dbc_arenaDispatchVA(void* a, uint32_t optype, va_list args) {
    DBCArena* arena = a;
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            code = __dbc_arenaAlloc(arena, bytes, retptr);
            break;
        }
        case DBC_ALLOC_OP_REALLOC: {
            void* ptr = va_arg(args, void*);
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            code = __dbc_arenaRealloc(arena, ptr, bytes, retptr);
            break;
        }
        case DBC_ALLOC_OP_RESET: {
            __dbc_arenaReset(arena);
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            __dbc_arenaDeinit(arena);
            break;
        }
        default:
            code = ERR_NOT_SUPPORTED;
            break;
    }

    return code;
}

ErrorCode dbc_arenaAllocatorInit(DBCArena* arena) {
    memset(arena, 0, sizeof(DBCArena));

    arena->chainStart = dbc_pageAlloc(1);

    if (!arena->chainStart) {
        return ERR_ALLOC_FAIL;
    }

    arena->curBlock = arena->chainStart;
    arena->curHead = arena->chainStart;
    arena->curBlockCount = 1;

    arena->base = (DBCAllocator){
        .traits = DBC_ALLOCATOR_INITIALIZED | DBC_ALLOCATOR_ARENA_FREE,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_arenaDispatchVA
    };

    return ERR_SUCCESS;
}




#if !DBC_UNHOSTED

#include <stdlib.h>

#if DBC_OS_LINUX
    #define DBC_OS_MALLOC_TRAITS (DBC_ALLOCATOR_INDIVIDUAL_FREE | DBC_ALLOCATOR_THREAD_SAFE)
#endif

#if DBC_OS_WINDOWS
    #define DBC_OS_MALLOC_TRAITS (DBC_ALLOCATOR_INDIVIDUAL_FREE | DBC_ALLOCATOR_THREAD_SAFE)
#endif

#ifndef DBC_OS_MALLOC_TRAITS
    #error "You must define DBC_OS_MALLOC_TRAITS appropriate for the system's malloc"
#endif

static void* dmal_alloc(void* a, size_t b) { return malloc(b); }
static void dmal_free(void* a, void* p) { free(p); }
static void* dmal_realloc(void* a, void* p, size_t b) { return realloc(p, b); }

static ErrorCode __dbc_mallocatorDispatchVA(void* a, uint32_t optype, va_list args){
    DBCAllocator* mal = a;
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            if (!((*retptr = malloc(bytes)))) {
                code = ERR_ALLOC_FAIL;
            }

            break;
        }
        case DBC_ALLOC_OP_REALLOC: {
            void* ptr = va_arg(args, void*);
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            if (!((*retptr = realloc(ptr, bytes)))) {
                code = ERR_ALLOC_FAIL;
            }

            break;
        }
        case DBC_ALLOC_OP_FREE: {
            void* ptr = va_arg(args, void*);
            free(ptr);
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            memset(mal, 0, sizeof(*mal));
            break;
        }
        default: {
            code = ERR_NOT_SUPPORTED;
            break;
        }
    }

    return code;
}


ErrorCode dbc_mallocatorInit(DBCAllocator* mallocator) {
    if (!mallocator) { return ERR_ILLEGAL_PARAMS; }

    *mallocator = (DBCAllocator){
        .traits =  DBC_ALLOCATOR_INITIALIZED | DBC_OS_MALLOC_TRAITS,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_mallocatorDispatchVA,
    };

    return ERR_SUCCESS;
}

static DBCAllocator globalMallocator = {
    .traits = DBC_OS_MALLOC_TRAITS | DBC_ALLOCATOR_INITIALIZED,
    .dispatch = __dbc_defaultDispatch,
    .dispatchVA = __dbc_mallocatorDispatchVA,
};

static DBCAllocator* globalAlloc = &globalMallocator;

void dbc_globalAllocatorSet(DBCAllocator* allocator) {
    if (globalAlloc && globalAlloc != &globalMallocator) {
        dbc_allocatorDeinit(globalAlloc);
    }

    if (allocator == NULL) {
        allocator = &globalMallocator;
    }
    else {
        globalAlloc = allocator;
    }
}

#else

static DBCAllocator* globalAlloc = NULL;

void dbc_globalAllocatorSet(DBCAllocator* allocator) {
    if (globalAlloc) {
        dbc_allocatorDeinit(globalAlloc);
    }

    globalAlloc = allocator;
}
#endif


#if DBC_DEBUG
DBCLeakTracker globalWrapper;
#endif

DBCAllocator* dbc_globalAllocator(void) {
    return globalAlloc;
}

static DBCCheckpointAllocator check;

static thread_local DBCCheckpointAllocator chk_scratch;
static thread_local DBCAllocator* scratchAllocator = NULL;

DBCAllocator* dbc_scratchAllocator(void) {
    return scratchAllocator;
}

void dbc_scratchAllocatorSet(DBCAllocator* alloc) {
    if (!alloc) {
        scratchAllocator = (DBCAllocator*)&chk_scratch;
    }
    else {
        scratchAllocator = alloc;
    }
}

bool dbc_notScratch(DBCAllocator* allocator) {
    return allocator != scratchAllocator;
}




typedef struct {
    size_t startPageNo;
    size_t endPageNo;
    size_t startHead;
    size_t curHead;
} DBCCheckpoint;

/** Fetch or create the checkpoint at a given index. Works by treating all the pages
 * in the checkpoint stack linked list as just arrays of checkpoints
 *
 * @param alloc The allocator
 * @param index The index of the checkpoint to fetch
 * @param create Whether to create it or no
 * @return The checkpoint if found or created, NULL otherwise
 */
static DBCCheckpoint* dbc_chkFetchCheckpoint(DBCCheckpointAllocator* alloc, ssize_t index, bool create) {
    void* lastPage = NULL;
    void* curPage = alloc->checkpointStack;

    size_t perPage = (alloc->chunkSize * dbc_pageSize() - dbc_pageOverhead()) / sizeof(DBCCheckpoint);
    size_t pageIndex = index / perPage;

    for(size_t i = 0; i < pageIndex; i++) {
        lastPage = curPage;
        curPage = dbc_pageNext(curPage);
    }

    if (curPage) {
        size_t idxInPage = index % perPage;
        return &((DBCCheckpoint*)curPage)[idxInPage];
    }
    else if (lastPage && create) {
        curPage = dbc_pageAlloc(alloc->chunkSize);
        if (!curPage) { return NULL; }

        dbc_pageChain(lastPage, curPage);

        return curPage;
    }

    return NULL;
}

ErrorCode dbc_chkCheckpointPush(void* alloc);

static void* dbc_chkAlloc(DBCCheckpointAllocator* a, size_t bytes) {

    // Get the current checkpoint as the head. If we don't have one, make one
    DBCCheckpoint* cur = a->currentChkIndex < 0 ? NULL : dbc_chkFetchCheckpoint(a, a->currentChkIndex, false);

    if (!cur) {
        if ((a->base.code = dbc_chkCheckpointPush(a))) { return NULL; }
        cur = dbc_chkFetchCheckpoint(a, a->currentChkIndex, false);
    }

    // Get the page that checkpoint refers to
    void* curPage = a->pageList;
    for(size_t i = 0; i < cur->endPageNo; i++) {
        curPage = dbc_pageNext(curPage);
    }

    // Compute the space available and required
    size_t pageBytes = dbc_pageAllocCount(curPage) * dbc_pageSize() - dbc_pageOverhead();
    size_t remainBytes = pageBytes - cur->curHead;
    size_t requiredBytes = dbc_alignForward(bytes + sizeof(size_t), DBC_ALIGNMENT);

    // Check if any pages already follow this page, and how much space they have
    void* nextPage = dbc_pageNext(curPage);
    size_t nextBytes = nextPage ? dbc_pageAllocCount(nextPage) * dbc_pageSize() - dbc_pageOverhead() : 0;

    if (remainBytes >= requiredBytes) { // enough space in the current page, use that
        uint8_t* block = ((uint8_t*)curPage) + cur->curHead;
        cur->curHead += requiredBytes;

        *((size_t*)block) = bytes;
        block += sizeof(size_t);

        return block;
    }
    else if (nextBytes >= requiredBytes) { // enough space in the following page, use that
        cur->endPageNo++;
        cur->curHead = 0;

        uint8_t* block = nextPage;
        cur->curHead += requiredBytes;

        *((size_t*)block) = bytes;
        block += sizeof(size_t);

        #if DBC_DEBUG
        if (a->debugPrints) {
            DBC_TRACE("CHK: Using existing extra page");
        }
        #endif
        return block;
    }
    else {
        size_t requiredPages = a->chunkSize;
        while(requiredPages * dbc_pageSize() - dbc_pageOverhead() < requiredBytes) {
            requiredPages++;
        }

        void* newPage = dbc_pageAlloc(requiredPages);
        if (!newPage) { a->base.code = ERR_SYSCALL_FAIL; }

        dbc_pageChain(curPage, newPage);
        cur->endPageNo++;
        cur->curHead = 0;

        uint8_t* block = (uint8_t*)newPage;
        cur->curHead += requiredBytes;

        *((size_t*)block) = bytes;
        block += sizeof(size_t);

        #if DBC_DEBUG
        if (a->debugPrints) {
            DBC_TRACE("CHK: allocating extra page size {size_t}. New layout - {debug_pagechain}", requiredPages, a->pageList);
        }
        #endif
        return block;
    }
}

static void dbc_chkFree(void* alloc, void* ptr) { /* NO OP */}

static void* dbc_chkRealloc(void* alloc, void* ptr, size_t bytes) {
    /* TODO: this could be optimized to extend the allocation if it's the last allocation, but I'll do that later */
    uint8_t* m = ptr;
    uint8_t* sizeLoc = m - sizeof(size_t);
    size_t oldBytes = *((size_t*)sizeLoc);

    // Avoid the copy by just handing back their old memory if they don't need an increase
    if (bytes <= oldBytes) { return ptr; }

    size_t toCopy = MIN(bytes, oldBytes);
    void* newMem = dbc_chkAlloc(alloc, bytes);

    if (!newMem) { return NULL; }

    memcpy(newMem, ptr, toCopy);
    return newMem;
}

static void dbc_chkDeinit(void* alloc) {
    DBCCheckpointAllocator* a = alloc;
    dbc_pageFree(a->pageList);
    dbc_pageFree(a->checkpointStack);
    memset(alloc, 0, sizeof(DBCCheckpointAllocator));
}

static void dbc_chkReset(void* alloc) {
    DBCCheckpointAllocator* a = alloc;

    size_t blockCount = 0;
    size_t pageCount = 0;
    void* page = a->pageList;

    while(page) {
        blockCount++;
        pageCount += dbc_pageAllocCount(page);
        page = dbc_pageNext(page);
    }

    if (blockCount > 1) {
        void* newPages = dbc_pageAlloc(pageCount);
        dbc_pageFree(a->pageList);
        a->pageList = newPages;

        #if DBC_DEBUG
        if (a->debugPrints) {
            DBC_TRACE("CHK: coalescing. New layout - {debug_pagechain}", a->pageList);
        }

        memset(a->pageList, 'X', pageCount * dbc_pageSize() - dbc_pageOverhead());
        #endif
    }

    a->currentChkIndex = -1;
}

ErrorCode dbc_chkCheckpointPush(void* alloc) {
    DBCCheckpointAllocator* a = alloc;

    if (a->currentChkIndex < 0) {
        DBCCheckpoint* chk = dbc_chkFetchCheckpoint(a, 0, true);
        if (!chk) { return ERR_SYSCALL_FAIL; }

        *chk = (DBCCheckpoint){
            .startPageNo = 0,
            .endPageNo = 0,
            .startHead = 0,
            .curHead = 0
        };

        a->currentChkIndex = 0;

        return ERR_SUCCESS;
    }
    else {
        DBCCheckpoint* prev = dbc_chkFetchCheckpoint(alloc, a->currentChkIndex, false);
        DBCCheckpoint* next = dbc_chkFetchCheckpoint(alloc, a->currentChkIndex + 1, true);

        if (!next) { return ERR_SYSCALL_FAIL; }
        memset(next, 0, sizeof(*next));

        next->startPageNo = next->endPageNo = prev->endPageNo;
        next->startHead = next->curHead = prev->curHead;

        a->currentChkIndex++;

        return ERR_SUCCESS;
    }
}

void dbc_chkCheckpointPop(void* alloc) {
    DBCCheckpointAllocator* a = alloc;

    if (a->currentChkIndex == 0) {
        dbc_chkReset(alloc);
    }
    else if (a->currentChkIndex > 0) {
        DBCCheckpoint* cur = dbc_chkFetchCheckpoint(a, a->currentChkIndex, false);
        DBC_ASSERT(cur , "Strange error occurred when getting current checkpoints?");

        size_t pageSpan = cur->endPageNo - cur->startPageNo;

        void* mergeStart;
        void* chainAppendTarget;

        if (cur->startHead == 0 && pageSpan > 0) { // Case 1: cur begins a page. In this case, that and all subsequent pages are mergeable
            mergeStart = dbc_pageByIndex(a->pageList, cur->startPageNo);

            if (cur->startPageNo == 0) { // Case 1.1: cur is the start of the chain, there's no append target - we have to replace the whole chain
                chainAppendTarget = NULL;
            }
            else { // Case 1.2: It doesn't start the chain, so we can append to a preceding page
                chainAppendTarget = dbc_pageByIndex(a->pageList, cur->startPageNo - 1);
            }
        }
        else if (pageSpan > 2) { // Case 2: We have interior pages that can definitely be merged. But skip the first page
            mergeStart = dbc_pageByIndex(a->pageList, cur->startPageNo + 1);
            chainAppendTarget = dbc_pageByIndex(a->pageList, cur->startPageNo);
        }
        else { // Case 3: cur does not cross a page boundary or only crosse one unmergeable one. No action.
            a->currentChkIndex--;
            return;
        }

        // Begin the merge operation, fusing something like [2] -> [14] list into [16]
        void* curPage = mergeStart;

        size_t blocks = 0;
        size_t totalPages = 0;

        // Count the total pages
        while(curPage) {
            blocks++;
            totalPages += dbc_pageAllocCount(curPage);
            curPage = dbc_pageNext(curPage);
        }

        // Create the merged block
        if (blocks > 1) {
            if (chainAppendTarget) { // Merge case 1: We're replacing a sub-range of the chain with a merged chunk
                dbc_pageFree(mergeStart);
                void* newBlock = dbc_pageAlloc(totalPages);

                #if DBC_DEBUG
                memset(newBlock , 'X', totalPages * dbc_pageSize() - dbc_pageOverhead());
                #endif

                dbc_pageChain(chainAppendTarget, newBlock);
            }
            else { // Merge case 2: We're replacing the entire chain
                dbc_pageFree(a->pageList);
                void* newBlock = dbc_pageAlloc(totalPages);

                #if DBC_DEBUG
                memset(newBlock , 'X', totalPages * dbc_pageSize() - dbc_pageOverhead());
                #endif

                a->pageList = newBlock;
            }


            #if DBC_DEBUG
            if (a->debugPrints) {
                DBC_TRACE("CHK: coalescing. New layout - {debug_pagechain}", a->pageList);
            }
            #endif
        }

        /*
        #if DBC_DEBUG
        size_t totalPageBytes = dbc_pageAllocCount(chainAppendTarget) * dbc_pageSize() - dbc_pageOverhead();
        size_t amountToSet = totalPageBytes - cur->startHead;

        memset(((uint8_t*)chainAppendTarget) + cur->startHead, 'X', amountToSet);
        #endif
        */

        a->currentChkIndex--;
    }
}


static ErrorCode __dbc_chkDispatchVA(void* a, uint32_t optype, va_list args) {
    DBCCheckpointAllocator* chk = a;
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            *retptr = dbc_chkAlloc(chk, bytes);
            break;
        }
        case DBC_ALLOC_OP_REALLOC: {
            void* ptr = va_arg(args, void*);
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            *retptr = dbc_chkRealloc(chk, ptr, bytes);
            break;
        }
        case DBC_ALLOC_OP_RESET: {
            dbc_chkReset(chk);
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            dbc_chkDeinit(chk);
            break;
        }
        case DBC_ALLOC_OP_PUSH_CHECK: {
            code = dbc_chkCheckpointPush(chk);
            break;
        }
        case DBC_ALLOC_OP_POP_CHECK: {
            dbc_chkCheckpointPop(chk);
            break;
        }
        default: {
            code = ERR_NOT_SUPPORTED;
            break;
        }
    }

    code = chk->base.code;
    return code;
}

ErrorCode dbc_checkpointAllocatorInit(DBCCheckpointAllocator* checkpoint) {
    PARAM_CHECK(checkpoint, return ERR_ILLEGAL_PARAMS; )

    memset(checkpoint, 0, sizeof(*checkpoint));

    checkpoint->base = (DBCAllocator){
        .traits = DBC_ALLOCATOR_ARENA_FREE | DBC_ALLOCATOR_INITIALIZED | DBC_ALLOCATOR_CHECKPOINT,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_chkDispatchVA,
    };

    checkpoint->chunkSize = 2;

    checkpoint->checkpointStack = dbc_pageAlloc(checkpoint->chunkSize);
    if (!checkpoint->checkpointStack) {
        return ERR_ALLOC_FAIL;
    }

    checkpoint->pageList = dbc_pageAlloc(checkpoint->chunkSize);
    if (!checkpoint->pageList) {
        dbc_pageFree(checkpoint->checkpointStack);
        return ERR_ALLOC_FAIL;
    }

    #if DBC_DEBUG
    memset(checkpoint->pageList, 'X', checkpoint->chunkSize * dbc_pageSize() - dbc_pageOverhead());
    #endif

    checkpoint->currentChkIndex = -1;


    return ERR_SUCCESS;
}

struct CountedPoolNode;
typedef struct CountedPoolNode CountedPoolNode;

struct BasePoolNode;
typedef struct BasePoolNode BasePoolNode;

struct CountedPoolNode {
    CountedPoolNode* next;
    size_t refct;
    void* self;
    uint8_t data[];
};

struct BasePoolNode {
    BasePoolNode* next;
    uint8_t data[];
};


static void __dbc_poolSplicePagesIn(DBCPoolAllocator* pool, void* page) {
    const size_t pageBytes = (pool->chunkSize *  dbc_pageSize()) - dbc_pageOverhead();
    const size_t fits = pageBytes / pool->nodeSize;

    uint8_t* arr = page;
    if (pool->refct) {
        for (size_t i = 0; i < fits; i++) {
            CountedPoolNode* node = (CountedPoolNode*)arr;
            node->refct = 0;
            node->next = i == fits - 1 ? pool->head : (CountedPoolNode*)(arr + pool->nodeSize);
            arr += pool->nodeSize;
        }
    }
    else {
        for (size_t i = 0; i < fits; i++) {
            BasePoolNode* node = (BasePoolNode*)arr;
            node->next = i == fits - 1 ? pool->head : (BasePoolNode*)(arr + pool->nodeSize);
            arr += pool->nodeSize;
        }
    }

    pool->head = page;
}

static void* __dbc_poolAlloc(void* a, size_t b) {
    DBCPoolAllocator* p = a;

    if (p->head) {
        if (p->refct) {
            CountedPoolNode* node = p->head;
            p->head = node->next;

            node->self = p;
            node->next = NULL;
            node->refct++;
            return node->data;
        }
        else {
            BasePoolNode* node = p->head;
            p->head = node->next;
            return node->data;
        }
    }

    void* newChunk = dbc_pageAlloc(p->chunkSize);
    if (!newChunk) {
        p->base.code = ERR_SYSCALL_FAIL;
        return NULL;
    }

    dbc_pageChain(newChunk, p->pageList);
    p->pageList = newChunk;

    __dbc_poolSplicePagesIn(p, newChunk);

    return __dbc_poolAlloc(a, b);
}

static void __dbc_poolFree(void* a, void* ptr) {
    DBCPoolAllocator* p = a;

    if (p->refct) {
        uint8_t* mem = ptr;
        mem -= sizeof(CountedPoolNode);
        CountedPoolNode* node = (CountedPoolNode*)mem;

        if (--node->refct == 0) {
            if (p->destructor) {
                p->destructor(ptr);
            }

            node->next = p->head;
            p->head = node;
        }
    }
    else {
        if (p->destructor) {
            p->destructor(ptr);
        }

        uint8_t* mem = ptr;
        mem -= sizeof(BasePoolNode);
        BasePoolNode* node = (BasePoolNode*)mem;

        node->next = p->head;
        p->head = node;
    }
}

static void __dbc_poolReset(void* a) {
    DBCPoolAllocator* p = a;
    void* cur = p->pageList;
    void* next = cur ? dbc_pageNext(cur) : NULL;

    p->head = NULL;

    while(cur) {
        __dbc_poolSplicePagesIn(p, cur);
        cur = next;
        next = cur ? dbc_pageNext(cur) : NULL;
    }
}

static void __dbc_poolDeinit(void* a) {
    DBCPoolAllocator* p = a;
    dbc_pageFree(p->pageList);
    memset(p, 0, sizeof(*p));
}

static size_t __dbc_poolBlocksize(void* a) {
    return ((DBCPoolAllocator*)a)->typeSize;
}

static ErrorCode __dbc_poolDispatchVA(void* a, uint32_t optype, va_list args) {
    DBCPoolAllocator* p = a;
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retptr = va_arg(args, void**);

            *retptr = __dbc_poolAlloc(p, bytes);
            break;
        }
        case DBC_ALLOC_OP_FREE: {
            void* ptr = va_arg(args, void*);
            __dbc_poolFree(p, ptr);
            break;
        }
        case DBC_ALLOC_OP_RESET: {
            __dbc_poolReset(p);
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            __dbc_poolDeinit(p);
            break;
        }
        case DBC_ALLOC_OP_BLOCKSIZE: {
            size_t* szOut = va_arg(args, size_t*);
            *szOut = __dbc_poolBlocksize(p);
            break;
        }
        case DBC_ALLOC_OP_INCREMENT: {
            if (p->refct) {
                void* ptr = va_arg(args, void*);
                uint8_t* mem = ptr;
                mem -= sizeof(CountedPoolNode);

                CountedPoolNode* node = (CountedPoolNode*)mem;
                node->refct++;
            }
            else {
                code = ERR_INVALID_STATE;
            }
            break;
        }
        default: {
            code = ERR_NOT_SUPPORTED;
            break;
        }
    }

    code = p->base.code;
    return code;
}

ErrorCode dbc_poolAllocator(DBCPoolAllocator* pool, size_t typeSize) {
    ErrorCode code;

    memset(pool, 0, sizeof(*pool));

    pool->refct = false; // Temporarily hardcoded to off while I decide if it's a good idea. TODO: review this?
    pool->typeSize = dbc_alignForward(typeSize, DBC_ALIGNMENT);
    pool->nodeSize = pool->typeSize +  (pool->refct ? sizeof(CountedPoolNode) : sizeof(BasePoolNode));

    const size_t tgt = 1000;
    const size_t required = tgt * pool->nodeSize;

    size_t bytes = 0;
    if ((code = dbc_safeMulus(&bytes, pool->chunkSize, dbc_pageSize()))) {
        return code;
    }

    bytes = dbc_satSubus(bytes, dbc_pageOverhead());

    while(bytes < required) {
        pool->chunkSize++;

        if ((code = dbc_safeMulus(&bytes, pool->chunkSize, dbc_pageSize()))) {
            return code;
        }

        bytes = dbc_satSubus(bytes, dbc_pageOverhead());
    }

    void* page;
    if (!((page = dbc_pageAlloc(pool->chunkSize)))) {
        return ERR_ALLOC_FAIL;
    }

    pool->pageList = page;
    __dbc_poolSplicePagesIn(pool, page);

    pool->base = (DBCAllocator){
        .traits =
            DBC_ALLOCATOR_INITIALIZED |
            DBC_ALLOCATOR_INDIVIDUAL_FREE |
            DBC_ALLOCATOR_FIXED_SIZE |
            DBC_ALLOCATOR_ARENA_FREE,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_poolDispatchVA,
    };

    if (pool->refct) {
        pool->base.traits |= DBC_ALLOCATOR_REFCOUNTED;
    }

    return ERR_SUCCESS;
}

typedef struct {
    void* ptr;
    size_t size;
    DBCBacktrace* backtrace;
    uint8_t padding[24 % DBC_ALIGNMENT];
} TrackedPointer;


static TrackedPointer* findTracked(DBCLeakTracker* wrapper, void* ptr, bool create) {
    void* lastPage = NULL;
    void* curPage = wrapper->trackArray;
    void* nextPage = curPage ? dbc_pageNext(curPage) : NULL;

    const size_t perPage = (dbc_pageSize() - dbc_pageOverhead()) / sizeof(TrackedPointer);

    while (curPage) {
        TrackedPointer* pointers = curPage;

        for(size_t i = 0; i < perPage; i++) {
            if (pointers[i].ptr == ptr) {
                return &pointers[i];
            }
        }

        lastPage = curPage;
        curPage = nextPage;
        nextPage = curPage ? dbc_pageNext(curPage) : NULL;
    }

    if (!create) {
        DBC_ASSERT(ptr == NULL, "You freed a pointer from a different allocator than it was created with");
        return NULL;
    }
    else {
        void* newPage = dbc_pageAlloc(1);
        dbc_pageChain(lastPage, newPage);

        return newPage;
    }
}

static ErrorCode __dbc_trackedAlloc(void* a, size_t bytes, void* ptr) {
    DBCLeakTracker* wrapper = a;

    TrackedPointer* next = findTracked(wrapper, NULL, true);
    if (!ptr) {
        DBC_WARN("Tracking layer failed to allocate a page");
        return ERR_SUCCESS;
    }

    next->ptr = ptr;
    next->size = bytes;
    next->backtrace = dbc_backtraceInit(&wrapper->mallocator);

    wrapper->ptrCount++;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_trackedFree(void* a, void* ptr) {
    DBCLeakTracker* wrapper = a;

    TrackedPointer* tptr = findTracked(wrapper, ptr, false);
    dbc_backtraceDeinit(tptr->backtrace);
    memset(tptr, 0, sizeof(*tptr));

    wrapper->ptrCount--;
    return ERR_SUCCESS;
}

static ErrorCode __dbc_trackedRealloc(void* a, void* ptr, size_t bytes, void* newPtr) {
    DBCLeakTracker* wrapper = a;

    TrackedPointer* tptr = findTracked(wrapper, ptr, false);

    dbc_backtraceDeinit(tptr->backtrace);
    tptr->backtrace = dbc_backtraceInit(&wrapper->mallocator);
    tptr->size = bytes;
    tptr->ptr = newPtr;

    return ERR_SUCCESS;
}

static ErrorCode __dbc_trackedReset(void* a) {
    DBCLeakTracker* wrapper = a;

    if (dbc_allocatorHasTrait(wrapper->realAllocator, DBC_ALLOCATOR_ARENA_FREE)) {
        void* page = wrapper->trackArray;
        wrapper->ptrCount = 0;

        while(page) {
            memset(page, 0, dbc_pageSize() - dbc_pageOverhead());
            page = dbc_pageNext(page);
        }

        return ERR_SUCCESS;
    }
    else {
        DBC_WARN("You tried to reset a non-resettable allocator");
        return ERR_NOT_SUPPORTED;
    }
}


static void __dbc_trackedDeinit(void* a) {
    DBCLeakTracker* wrapper = a;

    if (wrapper->ptrCount != 0) {
        DBC_WARN("The following {size_t} pointers leaked", wrapper->ptrCount);
        void* page = wrapper->trackArray;

        const size_t perPage = (dbc_pageSize() - dbc_pageOverhead()) / sizeof(TrackedPointer);

        while(page) {
            TrackedPointer* pointers = page;

            for(size_t i = 0; i < perPage; i++) {
                if (pointers[i].ptr != NULL) {
                    DBC_WARN("\nPointer - {void*}\nSize - {size_t}\nTrace{backtrace*}\n", pointers[i].ptr, pointers[i].size, pointers[i].backtrace);
                    dbc_free(wrapper->realAllocator, pointers[i].ptr);
                }
            }

            page = dbc_pageNext(page);
        }
    }

    dbc_pageFree(wrapper->trackArray);
}

static ErrorCode __dbc_trackedDispatchVA(void* a, uint32_t optype, va_list args) {
    DBCLeakTracker* wrapper = a;
    ErrorCode code = ERR_SUCCESS;

    va_list acpy;
    va_copy(acpy, args);

    // Do other stuff than deinit before us, and read the results back from the var args
    if (optype != DBC_ALLOC_OP_DEINIT) {
        if ((code = wrapper->realAllocator->dispatchVA(wrapper->realAllocator, optype, args))) {
            return code;
        }
    }

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(acpy, size_t);
            void** retpPtr = va_arg(acpy, void**);

            wrapper->base.code = __dbc_trackedAlloc(wrapper, bytes, *retpPtr);
            break;
        }
        case DBC_ALLOC_OP_REALLOC: {
            void* ptr = va_arg(acpy, void*);
            size_t bytes = va_arg(acpy, size_t);
            void** retptr = va_arg(acpy, void**);

            wrapper->base.code = __dbc_trackedRealloc(wrapper, ptr, bytes, *retptr);
            break;
        }
        case DBC_ALLOC_OP_FREE: {
            void* ptr = va_arg(acpy, void*);
            wrapper->base.code = __dbc_trackedFree(wrapper, ptr);
            break;
        }
        case DBC_ALLOC_OP_RESET: {
            wrapper->base.code = __dbc_trackedReset(wrapper);
            break;
        }
        case DBC_ALLOC_OP_DEINIT: {
            __dbc_trackedDeinit(wrapper);
            break;
        }
        default: {
            wrapper->base.code = ERR_NOT_SUPPORTED;
            break;
        }
    }

    // But if it's deinit, do it after us, so we have time to clean up
    if (optype == DBC_ALLOC_OP_DEINIT) {
        code = wrapper->realAllocator->dispatchVA(wrapper->realAllocator, optype, args);
        memset(wrapper, 0, sizeof(*wrapper));
    }

    va_end(acpy);
    return code;
}


ErrorCode dbc_leakTracker(DBCLeakTracker* wrapper, DBCAllocator* allocator) {
    static_assert(sizeof(TrackedPointer) % DBC_ALIGNMENT == 0, "TrackedPointer is not aligned");

    if (dbc_allocatorHasTrait(allocator, DBC_ALLOCATOR_CHECKPOINT)) {
        DBC_ERROR("Checkpoint allocators can't yet be tracked");
        return ERR_ALLOC_UNSUITABLE;
    }

    if (dbc_allocatorHasTrait(allocator, DBC_ALLOCATOR_REFCOUNTED)) {
        DBC_ERROR("Refcounted allocators can't yet be tracked");
        return ERR_ALLOC_UNSUITABLE;
    }

    ErrorCode code;
    memset(wrapper, 0, sizeof(*wrapper));

    if ((code = dbc_mallocatorInit(&wrapper->mallocator))) {
        return code;
    }

    // This wrapper makes us un-thread safe
    wrapper->base = (DBCAllocator){
        .traits = (allocator->traits) & ~DBC_ALLOCATOR_THREAD_SAFE,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_trackedDispatchVA,
    };

    wrapper->realAllocator = allocator;
    if (!((wrapper->trackArray = dbc_pageAlloc(1)))) {
        return ERR_ALLOC_FAIL;
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_threadenv_constructor_memory(void) {
    ErrorCode code;

    if ((code = dbc_checkpointAllocatorInit(&chk_scratch))) { return code; }
    chk_scratch.base.traits |= DBC_ALLOCATOR_THREAD_SAFE;
    dbc_scratchAllocatorSet(&chk_scratch.base);

    return ERR_SUCCESS;
}

ErrorCode __dbc_threadenv_destructor_memory(void) {
    dbc_allocatorDeinit(&chk_scratch.base);
    return ERR_SUCCESS;
}


ErrorCode __dbc_constructor_memory(void) {
    ErrorCode code;

    #if DBC_DEBUG
    if ((code = dbc_leakTracker(&globalWrapper, &globalMallocator))) {
        return code;
    }

    globalAlloc = (DBCAllocator*)&globalWrapper;
    #endif

    return __dbc_threadenv_constructor_memory();
}

ErrorCode __dbc_destructor_memory(void) {
    dbc_allocatorDeinit(globalAlloc);
    return __dbc_threadenv_destructor_memory();
}
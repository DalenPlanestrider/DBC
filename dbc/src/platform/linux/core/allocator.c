#include "dbc/system/os.h"
#include "dbc/platform/linux/system/os.h"
#include "dbc/core/log.h"




static size_t pageSize = 0;
extern ErrorCode __dbc_defaultDispatch(void* self, uint32_t optype, ...);

static ErrorCode __dbc_palDispatchVA(void* a, uint32_t optype, va_list args) {
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
        case DBC_ALLOC_OP_ALLOC: {
            size_t bytes = va_arg(args, size_t);
            void** retPtr = va_arg(args, void**);

            size_t requiredPages = bytes % pageSize == 0 ? bytes / pageSize : (bytes / pageSize) + 1;

            void* mem = dbc_mmap(NULL, pageSize * requiredPages, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
            if (mem == MAP_FAILED) {
                code = ERR_SYSCALL_FAIL;
                break;
            }

            DBCLinuxPageHeader* header = mem;
            header->count = requiredPages;
            header->next = NULL;

            *retPtr = header + 1;
            break;
        }
        case DBC_ALLOC_OP_FREE: {
            void* ptr = va_arg(args, void*);
            DBCLinuxPageHeader* header = ptr;
            header--;

            if (munmap(header, header->count * pageSize)) {
                DBC_WARN("munmap fail: {errno}", errno);
            }

            break;
        }
        case DBC_ALLOC_OP_BLOCKSIZE: {
            size_t* szOut = va_arg(args, size_t*);
            *szOut = pageSize - dbc_pageOverhead();
            break;
        }
        default: {
            code = ERR_NOT_SUPPORTED;
            break;
        }
    }

    return code;
}

ErrorCode dbc_pageAllocatorInit(DBCAllocator* pageAllocator) {
    if (!pageAllocator) { return ERR_ILLEGAL_PARAMS; }

    if (pageSize == 0) {
        long size = sysconf(_SC_PAGESIZE);
        if (size == -1) { return ERR_SYSCALL_FAIL; }
        pageSize = size;
    }

    *pageAllocator = (DBCAllocator){
        .traits = DBC_ALLOCATOR_INDIVIDUAL_FREE | DBC_ALLOCATOR_THREAD_SAFE,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_palDispatchVA,
    };

    return ERR_SUCCESS;
}


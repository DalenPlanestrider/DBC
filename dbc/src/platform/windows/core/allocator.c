#include "dbc/system/os.h"
#include "dbc/core/log.h"
#include "dbc/platform/windows/system/os.h"


static size_t pageSize = 0;
extern ErrorCode __dbc_defaultDispatch(void* self, uint32_t optype, ...);


static size_t dbc_pageOverhead() {
    return sizeof(DBCWindowsPageHeader);
}

static ErrorCode __dbc_palDispatchVA(void* a, uint32_t optype, va_list args) {
    ErrorCode code = ERR_SUCCESS;

    switch(optype) {
    case DBC_ALLOC_OP_ALLOC: {
        size_t bytes = va_arg(args, size_t);
        void** retPtr = va_arg(args, void**);

        size_t requiredPages = bytes % pageSize == 0 ? bytes / pageSize : (bytes / pageSize) + 1;

        void* mem = VirtualAlloc(NULL, pageSize * requiredPages, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (mem == NULL) {
            code = ERR_SYSCALL_FAIL;
            break;
        }

        DBCWindowsPageHeader* header = (DBCWindowsPageHeader*)mem;
        header->count = requiredPages;
        header->next = NULL;

        *retPtr = (void*)(header + 1);
        break;
    }
    case DBC_ALLOC_OP_FREE: {
        void* ptr = va_arg(args, void*);
        DBCWindowsPageHeader* header = (DBCWindowsPageHeader*)ptr;
        header--;

        if (!VirtualFree(header, 0, MEM_RELEASE)) {
            DWORD error = GetLastError();
            DBC_WARN("VirtualFree fail: {winerr}", error);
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
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        pageSize = sysInfo.dwPageSize;
    }

    *pageAllocator = (DBCAllocator){
        .traits = DBC_ALLOCATOR_INDIVIDUAL_FREE | DBC_ALLOCATOR_THREAD_SAFE | DBC_ALLOCATOR_INITIALIZED,
        .dispatch = __dbc_defaultDispatch,
        .dispatchVA = __dbc_palDispatchVA,
    };

    return ERR_SUCCESS;
}
#include "dbc/render/gles/glessystem.h"

#if DBC_LIBRARY_GLES_PRESENT

ErrorCode dbc_glesSystemSuported() {

}

DBCOptPointer dbc_glesSystemAllocate(DBCAllocator* a) {
    DBCGLESSystem* sys = dbc_alloc(a, sizeof(DBCGLESSystem));
    if (!sys) { return (DBCOptPointer){ .code = ERR_ALLOC_FAIL }; }

    sys->base.allocator = a;
    sys->base.api = DBC_RENDERAPI_GLES;
    sys->base.vtable = (DBCRenderSystemVtable){

    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = sys
    };
}

#else
ErrorCode dbc_glesSystemSuported() { return ERR_COMPILED_WITHOUT_SUPPORT; }
DBCOptPointer dbc_glesSystemAllocate(DBCAllocator* a) { return (DBCOptPointer){ .code = ERR_COMPILED_WITHOUT_SUPPORT }; }
#endif

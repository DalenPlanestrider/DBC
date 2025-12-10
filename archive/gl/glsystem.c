#include "dbc/render/gl/glsystem.h"

static ErrorCode dbc_glInit(DBCRenderSystem* s, DBCRenderBuilder* builder) {

}

DBCOptPointer dbc_glSystemAllocate(DBCAllocator* a) {
    DBCGLSystem* system = dbc_alloc(a, sizeof(DBCGLSystem));
    if (!system) {
        return (DBCOptPointer){ .code = ERR_ALLOC_FAIL };
    }

    system->base.allocator = a;
    system->base.api = DBC_RENDERAPI_OPGENGL;
    system->base.vtable = (DBCRenderSystemVtable){
        .init = dbc_glInit
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = system
    };
}


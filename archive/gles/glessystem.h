#ifndef DBC_GLESSYSTEM_H
#define DBC_GLESSYSTEM_H

#include "dbc/core/optionals.h"
#include "dbc/core/allocator.h"
#include "dbc/render/render.h"

#if DBC_LIBRARY_GLES_PRESENT

#include <GLES3/gl3.h>

struct DBCGLESSystem;
typedef struct DBCGLESSystem DBCGLESSystem;

struct DBCGLESSystem {
    DBCRenderSystem base;
};
#endif

ErrorCode dbc_glesSystemSuported();
DBCOptPointer dbc_glesSystemAllocate(DBCAllocator* a);

#endif //DBC_GLESSYSTEM_H

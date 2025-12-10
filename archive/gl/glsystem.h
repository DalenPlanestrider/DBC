#ifndef DBC_GLSYSTEM_H
#define DBC_GLSYSTEM_H

#include "dbc/core/optionals.h"
#include "dbc/core/allocator.h"
#include "dbc/render/render.h"

struct DBCGLSystem;
typedef struct DBCGLSystem DBCGLSystem;

struct DBCGLSystem {
    DBCRenderSystem base;
};

DBCOptPointer dbc_glSystemAllocate(DBCAllocator* a);

#endif //DBC_GLSYSTEM_H

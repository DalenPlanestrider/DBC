#ifndef DBC_OBJ_H
#define DBC_OBJ_H

//
#if 0

#include "dbc/render/render.h"
#include "dbc/system/file.h"

typedef struct DBCOBJContext {
    DBCAllocator* allocator;
    strview includePath;    // Used for finding mtl files
} DBCOBJContext;

ErrorCode dbc_objReadStream(DBCOptStream* stream, DBCOBJContext* nullable ctx, DBCMeshData* dataOut);
ErrorCode dbc_objReadFile(DBCOptFile* file, DBCOBJContext* nullable ctx, DBCMeshData* dataOut);
ErrorCode dbc_objReadPath(strview path, DBCOBJContext* nullable ctx, DBCMeshData* dataOut);

#endif

#endif //DBC_OBJ_H

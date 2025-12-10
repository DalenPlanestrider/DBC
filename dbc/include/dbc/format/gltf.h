#ifndef DBC_GLTF_H
#define DBC_GLTF_H

#include "dbc/core/allocator.h"
#include "dbc/core/macros.h"
#include "dbc/core/string.h"
#include "dbc/format/json.h"
#include "dbc/system/file.h"

typedef struct DBCGLTFMesh {

} DBCGLTFMesh;

typedef struct DBCGLTFBuffer {
    uint8_t* data;
    size_t len;
} DBCGLTFBuffer;

typedef struct DBCGLTFFile {
    DBCAllocator* allocator;
    DBCJsonValue* root;

    char version[16];

    DBCGLTFMesh* meshes;
    size_t meshCount;

    DBCGLTFBuffer* buffers;
    size_t bufferCount;
} DBCGLTFFile;

typedef ErrorCode (*DBCGLTFBufferLocator)(strview basePath, strview requestedPath, DBCGLTFBuffer* buffer);

typedef struct DBCGLTFContext {
    DBCAllocator* nullable allocator;
    DBCFileContext* nullable fileContext;
    DBCJsonContext* nullable jsonContext;

    DBCGLTFBufferLocator nullable bufferLocator; // Default: a filesystem path search
} DBCGLTFContext;

DBC_OPTDECL(GLTFFile,
    DBCGLTFFile* value;
);

DBCOptGLTFFile dbc_gltfFromPath(strview path, DBCGLTFContext* nullable context);
void dbc_gltfDeinit(DBCGLTFFile* file);

#endif //DBC_GLTF_H

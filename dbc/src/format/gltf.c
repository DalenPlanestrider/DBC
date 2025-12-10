#include "dbc/format/gltf.h"
#include "dbc/format/json.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

typedef struct DBCGLTFState {
    strview basePath;
    strbuf pathbuf;
    DBCJsonValue* root;
    DBCGLTFFile* file;

    DBCGLTFContext* ctx;
} DBCGLTFState;



static ErrorCode dbc_gltfDefaultBufferLoc(strview basePath, strview requestedPath, DBCGLTFBuffer* buffer) {
    ErrorCode code;
    DBC_SCRATCH_PUSH();

    strbuf pathbuf = dbc_strbufInit(dbc_scratchAllocator());

    try(dbc_strbufAppend(&pathbuf, basePath)) { return code; }

    while (!dbc_strbufEmpty(&pathbuf) && !dbc_strbufEndsWithChar(&pathbuf, '/')) {
        dbc_strbufRemove(&pathbuf, 1);
    }

    try(dbc_strbufAppend(&pathbuf, requestedPath)) { return code; }

    if (!dbc_fileExists(dbc_strviewFrom(&pathbuf))) {
        DBC_WARN("GLTF file {strview*} requested buffer {str*}, but it could not be located", &basePath, requestedPath);
        return ERR_FILE_NOT_FOUND;
    }


    DBCOptFile f;
    size_t offset = 0;
    size_t remain = buffer->len;
    defer(f = dbc_fileOpen(dbc_strviewFrom(&pathbuf), "r", NULL), dbc_fileClose(&f)) {
        DBCOptNumber onum;

        do {
            onum = dbc_fileRead(&f, buffer->data + offset, remain);

            if (onum.valid) {
                offset += onum.val.size;
                remain -= onum.val.size;
            }
        } while (dbc_streamValidRead(onum) && remain > 0);
    }

    if (remain != 0) {
        DBC_WARN("Failed to read entire buffer");
    }

    return ERR_SUCCESS;
}


ErrorCode dbc_gltfParseVersion(DBCGLTFState* state) {
    ErrorCode code = ERR_SUCCESS;

    if (state->file->root->type != DBC_JSON_OBJECT || !dbc_jobjectContains(state->file->root, "asset")) {
        code = ERR_PARSE_FAIL;
        goto end;
    }

    const DBCJsonValue* asset = dbc_jobjectValue(state->file->root, "asset");
    if (asset->type != DBC_JSON_OBJECT || !dbc_jobjectContains(asset, "version")) {
        code = ERR_PARSE_FAIL;
        goto end;
    }

    const DBCJsonValue* assetStr = dbc_jobjectValue(asset, "version");
    if (assetStr->type != DBC_JSON_STRING) {
        code = ERR_PARSE_FAIL;
        goto end;
    }

    dbc_strncpy(state->file->version, assetStr->value.string, sizeof(state->file->version));
end:
    return code;
}

ErrorCode dbc_gltfLoadBuffers(DBCGLTFState* state) {
    ErrorCode code;

    DBCJsonValue* bufferlist = dbc_jobjectValue(state->root, "buffers");

    if (!bufferlist) { return ERR_SUCCESS; }
    if (bufferlist->type != DBC_JSON_ARRAY) { return ERR_PARSE_FAIL; }
    if (bufferlist->value.array.count == 0) { return ERR_SUCCESS;}

    state->file->buffers = dbc_alloc(state->file->allocator, dbc_jarraySize(bufferlist) * sizeof(DBCGLTFBuffer));
    if (!state->file->buffers) {
        return ERR_ALLOC_FAIL;
    }

    memset(state->file->buffers, 0, dbc_jarraySize(bufferlist) * sizeof(*state->file->buffers));
    state->file->bufferCount = dbc_jarraySize(bufferlist);

    for (size_t i = 0; i < dbc_jarraySize(bufferlist); i++) {
        DBCJsonValue* buffer = dbc_jarrayAt(bufferlist, i);
        DBCGLTFBuffer* membuf = &state->file->buffers[i];

        if (buffer->type != DBC_JSON_OBJECT) {
            return ERR_PARSE_FAIL;
        }

        DBCJsonValue* byteLength = dbc_jobjectValue(buffer, "byteLength");
        DBCJsonValue* uri = dbc_jobjectValue(buffer, "uri");

        if (!byteLength || !uri || byteLength->type != DBC_JSON_INTEGER || uri->type != DBC_JSON_STRING) {
            return ERR_PARSE_FAIL;
        }

        membuf->data = dbc_alloc(state->file->allocator, byteLength->value.integer);
        if (!membuf->data) {
            return ERR_ALLOC_FAIL;
        }

        DBCGLTFBufferLocator locator =
            state->ctx && state->ctx->bufferLocator ?
                state->ctx->bufferLocator :
                dbc_gltfDefaultBufferLoc;


        try(locator(state->basePath, dbc_strviewFrom(uri->value.string), membuf)) {
            return code;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_gltfParseViews(DBCGLTFState* state) {
    return ERR_NOT_IMPLEMENTED;
}

DBCOptGLTFFile dbc_gltfFromPath(strview path, DBCGLTFContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;
    DBCAllocator* a = ctx ? ctx->allocator : dbc_globalAllocator();

    DBC_SCRATCH_PUSH();
    DBCGLTFState state = {
        .basePath = path,
        .pathbuf = dbc_strbufInit(dbc_scratchAllocator()),
    };

    DBCOptFile f = dbc_fileOpen(path, "r", ctx ? ctx->fileContext : NULL);
    if (!f.valid) {
        code = f.code;
        goto end;
    }

    DBCOptJson ojson = dbc_jsonDeserialize(&f, ctx ? ctx->jsonContext : NULL);
    if (!ojson.valid) {
        code = ojson.code;
        goto end;
    }

    dbc_fileClose(&f);

    state.root = ojson.value;
    memset(&ojson, 0, sizeof(ojson));

    state.file = dbc_alloc(a, sizeof(DBCGLTFFile));
    if (!state.file) {
        code = ERR_ALLOC_FAIL;
        goto end;
    }

    memset(state.file, 0, sizeof(*state.file));
    state.file->allocator = a;
    state.file->root = state.root;

    try(dbc_gltfParseVersion(&state)) { goto end; }
    try(dbc_gltfLoadBuffers(&state)) { goto end; }
    try(dbc_gltfParseViews(&state)) { goto end; }


end:
    DBC_SCRATCH_POP();

    if (dbc_streamIsOpen(&f)) {
        dbc_fileClose(&f);
    }

    if (code) {
        if (ojson.valid) {
            dbc_jsonDeinit(ojson.value);
        }

        if (state.file) {
            dbc_gltfDeinit(state.file);
        }
    }

    return (DBCOptGLTFFile){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .value = state.file
    };
}

void dbc_gltfDeinit(DBCGLTFFile* file) {
    if (!file || !file->allocator) { return; }


}

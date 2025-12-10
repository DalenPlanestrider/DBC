#if 0
#include "dbc/util/cache.h"
#include "dbc/system/file.h"
#include "dbc/format/png.h"
#include "dbc/util/path.h"

static ErrorCode __dbc_defaultResourceLocate(void* self, DBCResourceCache* cache, const DBCLocationRequest* request, DBCResourceContainer* containerOut) {
    ErrorCode code = ERR_SUCCESS;

    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

    if (!dbc_strviewEmpty(request->relativeTo)) {
        try(dbc_strbufAppend(&buf, &request->relativeTo)) {
            goto end;
        }
    }

    try(dbc_strbufAppend(&buf, &request->requested)) {
        goto end;
    }

    strview path = dbc_strviewFrom(&buf);

    if (dbc_fileExists(path)) {
        try(dbc_pathExtensionArray(path, containerOut->format, sizeof(containerOut->format))) {
            goto end;
        }

        containerOut->stream = dbc_fileOpen(path, "r", NULL);
        code = containerOut->stream.valid ? ERR_SUCCESS : containerOut->stream.code;
    }
    else {
        code = ERR_FILE_NOT_FOUND;
    }

end:
    DBC_SCRATCH_POP();
    return code;
}

static DBCResourceLocator __dbc_defaultLocator = {
    .locate = __dbc_defaultResourceLocate
};


static ErrorCode __dbc_defaultParseText(void* self, DBCResourceCache* cache, DBCResourceContainer* containerInOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

    DBCOptNumber onum;
    char chunk[512] = {0};

    do {
        onum = dbc_streamRead(&containerInOut->stream, chunk, sizeof(chunk) - 1);

        if (onum.valid) {
            chunk[onum.val.size - 1] = '\0';
            try(dbc_strbufAppend(&buf, chunk)) {
                goto end;
            }
        }
    } while (dbc_streamValidRead(onum));

    containerInOut->data.text.text = dbc_strdup(cache->allocator, &buf);
    if (!containerInOut->data.text.text) {
        code = ERR_ALLOC_FAIL;
    }
end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_defaultParseBinary(void* self, DBCResourceCache* cache, DBCResourceContainer* containerInOut) {
    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    size_t len = 0, cap = 512;
    uint8_t* data = dbc_alloc(dbc_scratchAllocator(), cap);
    if (!data) { code = ERR_ALLOC_FAIL; goto end; }

    DBCOptNumber onum;

    do {
        onum = dbc_streamRead(&containerInOut->stream, data + len, cap - len);

        if (onum.valid) {
            len += onum.val.size;

            if (cap - len == 0) {
                dbc_vecExpand(dbc_scratchAllocator(), data, cap) else {
                    code = ERR_ALLOC_FAIL;
                    goto end;
                }
            }
        }
    } while (dbc_streamValidRead(onum));

    void* final = dbc_alloc(cache->allocator, len);
    if (!final) { code = ERR_ALLOC_FAIL; goto end; }

    memcpy(final, data, len);

    containerInOut->data.binary.data = final;
    containerInOut->data.binary.len = len;
end:
    DBC_SCRATCH_POP();
    return code;
}

static ErrorCode __dbc_defaultParseJson(void* self, DBCResourceCache* cache, DBCResourceContainer* containerInOut) {
    DBC_SCRATCH_PUSH();

    DBCJsonContext jctx = {
        .treeAlloc = cache->allocator,
        .tempAlloc = dbc_scratchAllocator()
    };

    DBCOptJson ojson = dbc_jsonDeserialize(&containerInOut->stream, NULL);
    if (ojson.valid) {
        containerInOut->data.json.root = ojson.value;
    }

    DBC_SCRATCH_POP();
    return ojson.code;
}

static ErrorCode __dbc_defaultParsePNG(void* self, DBCResourceCache* cache, DBCResourceContainer* containerInOut) {
    DBCPNGData data = {
        .allocator = cache->allocator
    };

    ErrorCode code = ERR_SUCCESS;

    try(dbc_pngDecodeStream(&containerInOut->stream, &data)) {
        goto end;
    }

    containerInOut->data.image = (DBCImageData){
        .channels = data.channels,
        .dimension = data.height > 1 ? 1 : 2,
        .data = data.data,
        .width = data.width,
        .height = data.height,
    };

    // Png data always comes in a specific ordering, if channels present
    switch (data.channels) {
        case 1:
            containerInOut->data.image.layout.channels[0] = DBC_IMG_CHANNEL_RED;
            break;
        case 2:
            containerInOut->data.image.layout.channels[0] = DBC_IMG_CHANNEL_RED;
            containerInOut->data.image.layout.channels[1] = DBC_IMG_CHANNEL_GREEN;
            break;
        case 3:
            containerInOut->data.image.layout.channels[0] = DBC_IMG_CHANNEL_RED;
            containerInOut->data.image.layout.channels[1] = DBC_IMG_CHANNEL_GREEN;
            containerInOut->data.image.layout.channels[2] = DBC_IMG_CHANNEL_BLUE;
            break;
        case 4:
            containerInOut->data.image.layout.channels[0] = DBC_IMG_CHANNEL_RED;
            containerInOut->data.image.layout.channels[1] = DBC_IMG_CHANNEL_GREEN;
            containerInOut->data.image.layout.channels[2] = DBC_IMG_CHANNEL_BLUE;
            containerInOut->data.image.layout.channels[3] = DBC_IMG_CHANNEL_ALPHA;
            break;
        default:
            code = ERR_PARSE_FAIL;
            goto end;
    }

end:
    if (code) {
        dbc_pngDeinit(&data);
    }

    return code;
}

static const DBCResourceLoader __dbc_defaultLoaders[] = {
    {
        .format = "text",
        .parse = __dbc_defaultParseText
    },
    {
        .format = "txt",
        .parse = __dbc_defaultParseText
    },
    {
        .format = "binary",
        .parse = __dbc_defaultParseBinary
    },
    {
        .format = "bin",
        .parse = __dbc_defaultParseBinary
    },
    {
        .format = "json",
        .parse = __dbc_defaultParseJson
    },
    {
        .format = "png",
        .parse = __dbc_defaultParsePNG
    }
};




ErrorCode dbc_resourceCacheInit(DBCRenderSystem* system, DBCResourceCache* cache, DBCResourceContext* nullable ctx) {
    PARAM_CHECK(cache, return ERR_ILLEGAL_PARAMS; )
    ErrorCode code = ERR_SUCCESS;

    memset(cache, 0, sizeof(*cache));
    cache->allocator = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();
    cache->system = system;
    cache->locator = &__dbc_defaultLocator;

    cache->loaders = dbc_strmapInit(DBCResourceLoader);

    if (ctx && ctx->allocator) {
        cache->loaders.generalAlloc = ctx->allocator;
        cache->loaders.nodeAlloc = ctx->allocator;
    }

    for (size_t i = 0; i < arraylen(__dbc_defaultLoaders); i++) {
        const DBCResourceLoader* loader = &__dbc_defaultLoaders[i];

        try(dbc_strmapInsert(&cache->loaders, loader->format, loader)) {
            goto end;
        }
    }

end:
    return code;
}

void dbc_resourceCacheDeinit(DBCResourceCache* cache) {
    foreach (DBCResourceLoader*, loader, &cache->loaders) {
        if (loader->opt_deinit) {
            loader->opt_deinit(loader);
        }
    }
}

DBCResourceHandle dbc_resourceCachePoolCreate(DBCResourceCache* cache) {
    return DBC_INVALID_RESOURCE;
}

void dbc_resourceCachePoolDestroy(DBCResourceCache* cache, DBCResourceHandle pool) {
    return;
}

static ErrorCode dbc_resourceCacheUpload(DBCResourceCache* cache, DBCResourceContainer* container, const DBCResourceCreateContext* nullable ctx) {
    ErrorCode code = ERR_SUCCESS;

    DBCResourceInfo info = {0};

    switch (container->type) {
        // These types we manage directly here
        case DBC_RESOURCE_TYPE_TEXT:
        case DBC_RESOURCE_TYPE_JSON:
        case DBC_RESOURCE_TYPE_BINARY:
        case DBC_RESOURCE_TYPE_AUDIO:
            info.resourceHandle = dbc_resourceSetType(cache->nextHandle++, container->type);
            info.data = container->data;
            info.poolid = ctx && ctx->pool != DBC_INVALID_RESOURCE ? ctx->pool : DBC_INVALID_RESOURCE;
            break;
        case DBC_RESOURCE_TYPE_MESH: {
            DBCCmdMeshCreate cmd = {
                .type = DBC_CMD_MESH_CREATE,
                .data = container->data.mesh
            };

            try(dbc_renderSystemSubmit(cache->system, NULL, &cmd)) {
                goto end;
            }

            info.resourceHandle = cmd.handleOut;
            break;
        }
        case DBC_RESOURCE_TYPE_TEXTURE: {
            DBCCmdTextureCreate cmd = {
                .type = DBC_CMD_TEXTURE_CREATE,
                .data = container->data.image
            };

            try(dbc_renderSystemSubmit(cache->system, NULL, &cmd)) {
                goto end;
            }

            info.resourceHandle = cmd.handleOut;
            break;
        }
        case DBC_RESOURCE_TYPE_SHADER: {
            DBCCmdShaderCreate cmd = {
                .type = DBC_CMD_SHADER_CREATE,
                .data = container->data.shader
            };

            try(dbc_renderSystemSubmit(cache->system, NULL, &cmd)) {
                goto end;
            }

            info.resourceHandle = cmd.handleOut;
            break;
        }
        case DBC_RESOURCE_TYPE_MATERIAL:
        case DBC_RESOURCE_TYPE_MODEL:
        case DBC_RESOURCE_TYPE_FONT:
        case DBC_RESOURCE_TYPE_TEXT_BUFFER:
            code = ERR_NOT_IMPLEMENTED;
            goto end;
            // Handle gpu uploads and stuff, which would give me the handle.
            break;
        case DBC_RESOURCE_TYPE_NONE:
        case DBC_RESOURCE_TYPE_POOL:
            // Always illegal
            code = ERR_INVALID_STATE;
            goto end;
        default:
            code = ERR_UNHANDLED_CASE; // TODO: make extensible
            goto end;
    }

    try(dbc_uintMapInsert(&cache->resources, info.resourceHandle, &info)) {
        DBC_ERROR("Failed to insert into container: {code}", code);
        goto end;
    }

end:
    return code;
}

DBCResourceHandle dbc_resourceCacheCreate(DBCResourceCache* cache, strview path, const DBCResourceCreateContext* nullable context) {
    ErrorCode code = ERR_SUCCESS;
    DBCResourceHandle handle = 0;

    if (!cache->locator) {
        code = ERR_INVALID_STATE;
        DBC_ERROR("Resource cache has no locator: {code}", code);
        goto end;
    }

    DBCLocationRequest request = {
        .requested = path
    };

    DBCResourceContainer container = {0};
    try(cache->locator->locate(cache->locator, cache, &request, &container)) {
        DBC_ERROR("Resource locator failed to find/open {strview*}: {code}", &path, code);
        goto end;
    }

    DBCResourceLoader* loader = dbc_strmapAt(&cache->loaders, container.format);
    if (!loader) {
        DBC_ERROR("No loader for format {char*}", container.format);
        code = ERR_NOT_SUPPORTED;
        goto end;
    }

    try(dbc_resourceCacheUpload(cache, &container, context)) {
        goto end;
    }

end:
    /*
    if (loader && loader->opt_cleanup) {
        try(loader->opt_cleanup(loader, cache, &container)) {
            DBC_WARN("The loader for {char*} has a cleanup function, but it failed. Resources may be leaked", container.format);
        }
    }
    */

    dbc_streamClose(&container.stream);
    cache->code = code;
    return code ? DBC_INVALID_RESOURCE : handle;
}



const DBCResourceInfo* dbc_resourceCacheGetInfo(DBCResourceCache* cache, DBCResourceHandle handle) {
    return dbc_uintMapAt(&cache->resources, handle);
}

const DBCResourceInfo* dbc_resourceCacheFetchByID(DBCResourceCache* cache, strview id) {
    foreach(DBCResourceInfo*, info, &cache->resources) {
        if (dbc_strequal(id, info->path.identifier)) {
            return info;
        }
    }

    return NULL;
}

const DBCResourceInfo* dbc_resourceCacheFetchByNativeID(DBCResourceCache* cache, strview id) {
    foreach(DBCResourceInfo*, info, &cache->resources) {
        if (dbc_strequal(id, info->path.mapped)) {
            return info;
        }
    }

    return NULL;
}
#endif
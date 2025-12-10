#define DBC_INTERNAL 1
#include "dbc/render/render.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_VULKAN_PRESENT
#include "dbc/render/vulkan/vksystem.h"
#endif

#if DBC_LIBRARY_GLES_PRESENT
#include "dbc/render/gles/glessystem.h"
#endif

#if DBC_LIBRARY_GL_PRESENT
#include "dbc/render/gl/glsystem.h"
#endif

typedef ErrorCode (*BackendSupportedFunc)();
typedef DBCOptPointer (*BackendAllocFunc)(DBCAllocator* alloc);

static BackendSupportedFunc supports[] = {
    #if DBC_LIBRARY_VULKAN_PRESENT
    dbc_vkSystemSupported,
    #endif

    #if DBC_LIBRARY_GL_PRESENT
    dbc_glSystemSupported,
    #endif

    #if DBC_LIBRARY_GLES_PRESENT
    dbc_glesSystemSupported,
    #endif

    NULL
};

static BackendAllocFunc allocs[] = {
    #if DBC_LIBRARY_VULKAN_PRESENT
    dbc_vkSystemAllocate,
    #endif

    #if DBC_LIBRARY_GL_PRESENT
    dbc_glSystemAllocate,
    #endif

    #if DBC_LIBRARY_GLES_PRESENT
    dbc_glesSystemAllocate,
    #endif

    NULL
};

static DBCRenderAPI apis[] = {
    #if DBC_LIBRARY_VULKAN_PRESENT
    DBC_RENDERAPI_VULKAN,
    #endif

    #if DBC_LIBRARY_GL_PRESENT
    DBC_RENDERAPI_OPENGL,
    #endif

    #if DBC_LIBRARY_GLES_PRESENT
    DBC_RENDERAPI_GLES,
    #endif

    DBC_RENDERAPI_DONTCARE
};

static const char* names[] = {
    #if DBC_LIBRARY_VULKAN_PRESENT
    "Vulkan",
    #endif

    #if DBC_LIBRARY_GL_PRESENT
    "OpenGL",
    #endif

    #if DBC_LIBRARY_GLES_PRESENT
    "OpenGL ES",
    #endif

    NULL
};



const char* dbc_shaderStageTypeName(DBCShaderStageType stageType) {
    switch (stageType) {
        case DBC_SHADER_STAGE_NONE: return "DBC_SHADER_STAGE_NONE";
        case DBC_SHADER_STAGE_VERTEX: return "DBC_SHADER_STAGE_VERTEX";
        case DBC_SHADER_STAGE_FRAGMENT: return "DBC_SHADER_STAGE_FRAGMENT";
        case DBC_SHADER_STAGE_GEOMETRY: return "DBC_SHADER_STAGE_GEOMETRY";
        case DBC_SHADER_STAGE_TESSELLATION_CONTROL: return "DBC_SHADER_STAGE_TESSELLATION_CONTROL";
        case DBC_SHADER_STAGE_TESSELLATION_EVAL: return "DBC_SHADER_STAGE_TESSELLATION_EVAL";
        case DBC_SHADER_STAGE_COMPUTE: return "DBC_SHADER_STAGE_COMPUTE";
        default: return "DBC_SHADER_STAGE_INVALID";
    }
}


ErrorCode dbc_renderBuilderSetName(DBCRenderBuilder* builder, const char* name) {
    PARAM_CHECK(builder && name, return ERR_ILLEGAL_PARAMS; );

    size_t len = dbc_strlenC(name);
    if (len > sizeof(builder->appName) - 1) { return ERR_INSUFFICIENT_SPACE; }

    memcpy(builder->appName, name, len);
    builder->appName[len] = '\0';

    return ERR_SUCCESS;
}

ErrorCode dbc_renderBuilderSetAPI(DBCRenderBuilder* builder, DBCRenderAPI api) {
    PARAM_CHECK(builder && api <= DBC_RENDERAPI_METAL, return ERR_ILLEGAL_PARAMS; );

    builder->api = api;
    return ERR_SUCCESS;
}

ErrorCode dbc_renderBuilderSetAllocator(DBCRenderBuilder* builder, DBCAllocator* allocator) {
    PARAM_CHECK(builder && allocator, return ERR_ILLEGAL_PARAMS; );

    builder->allocator = allocator;
    return ERR_SUCCESS;
}

DBCOptPointer dbc_renderBuilderCreateRenderSource(DBCRenderBuilder* builder, DBCRenderSourceAttachments attachments) {
    PARAM_CHECK(builder && attachments != DBC_ATTACHMENT_NONE, return (DBCOptPointer){ .code = ERR_ILLEGAL_PARAMS}; );

    int32_t index = -1;
    for(int32_t i = 0; i < DBC_RENDERER_MAX_SOURCES; i++) {
        if (!builder->renderSources[i].active) {
            index = i;
            break;
        }
    }

    if (index < 0) { return (DBCOptPointer){ .code = ERR_INSUFFICIENT_SPACE }; }

    DBCRenderSourceData* data = &builder->renderSources[index];
    data->active = true;
    data->attachments = attachments;
    builder->renderSourceCount++;

    return (DBCOptPointer){
        .valid = true,
        .pointer = data
    };
}

DBCOptPointer dbc_renderBuilderCreateTargetFromWindow(DBCRenderBuilder* builder, DBCWindow* window) {
    PARAM_CHECK(builder && window, return (DBCOptPointer){ .code = ERR_ILLEGAL_PARAMS}; );

    int32_t index = -1;
    for(int32_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (!builder->renderTargets[i].active) {
            index = i;
            break;
        }
    }

    if (index < 0) { return (DBCOptPointer){ .code = ERR_INSUFFICIENT_SPACE }; }

    DBCRenderTargetData* data = &builder->renderTargets[index];
    data->active = true;
    data->type = DBC_RENDERTARGET_TYPE_WINDOW;
    data->as.window = window;
    builder->renderTargetCount++;

    return (DBCOptPointer){
        .valid = true,
        .pointer = data
    };
}

DBCOptPointer dbc_renderBuilderCreateTargetFromMemory(DBCRenderBuilder* builder, void* buffer, size_t width, size_t height, uint32_t bytesPerPixel) {
    PARAM_CHECK(builder && buffer && width > 0 && height > 0 && bytesPerPixel > 0, return (DBCOptPointer){ .code = ERR_ILLEGAL_PARAMS}; );

    int32_t index = -1;
    for(int32_t i = 0; i < DBC_RENDERER_MAX_TARGETS; i++) {
        if (builder->renderTargets[i].type != DBC_RENDERTARGET_TYPE_NONE) {
            index = i;
            break;
        }
    }

    if (index < 0) { return (DBCOptPointer){ .code = ERR_INSUFFICIENT_SPACE }; }

    DBCRenderTargetData* data = &builder->renderTargets[index];
    data->active = true;
    data->type = DBC_RENDERTARGET_TYPE_MEMBUF;
    data->as.membuf.data = buffer;
    data->as.membuf.width = width;
    data->as.membuf.height = height;
    data->as.membuf.bpp = bytesPerPixel;

    return (DBCOptPointer){
        .valid = true,
        .pointer = data
    };
}

ErrorCode dbc_renderBuilderBindTargetToFramebuffer(DBCRenderBuilder* builder, void* framebuffer, void* renderTarget) {
    PARAM_CHECK(builder && framebuffer && renderTarget, return ERR_ILLEGAL_PARAMS; );

    DBCRenderSourceData* fb = framebuffer;
    DBCRenderTargetData* rt = renderTarget;


    int32_t fbid = -1;
    for(int32_t i = 0; i < DBC_RENDERER_MAX_SOURCES; i++) {
        if (fb == &builder->renderSources[i]) {
            fbid = i;
            break;
        }
    }

    if (fbid < 0) { return ERR_NOT_HANDLED; }

    if (rt->type == DBC_RENDERTARGET_TYPE_WINDOW) {
        fb->dynamicSize = true;
        fb->width = rt->as.window->width;
        fb->height = rt->as.window->height;
    }

    rt->sourceID = fbid;

    return ERR_SUCCESS;
}


DBCOptRenderSystem dbc_renderBuilderBuild(DBCRenderBuilder* builder) {
    DBCRenderAPI targetapi = builder->api;
    DBCAllocator* a = builder->allocator ? builder->allocator : dbc_globalAllocator();

    ErrorCode code;

    if (targetapi == DBC_RENDERAPI_DONTCARE) {
        for(size_t i = 0; i < (sizeof(apis) / sizeof(apis[0])) - 1; i++) {
            if ((code = supports[i]())) { continue; }

            DBCOptPointer opointer = allocs[i](a);
            if (!opointer.valid) { continue; }

            DBCRenderSystem* sys = opointer.pointer;
            DBC_ASSERT(sys, "System is null on success");
            DBC_ASSERT(sys->vtable.init, "System has no init function");

            if ((code = sys->vtable.init(sys, builder))) {
                dbc_free(a, sys);
                DBC_VERBOSE("{char*} backend failed with code {code}", names[i], code);
                continue;
            }

            return (DBCOptRenderSystem){
                .valid = true,
                .system = sys
            };
        }

        DBC_ERROR("No graphics backend loaded");
        return (DBCOptRenderSystem){ .code = ERR_NO_BACKEND };
    }
    else {
        for(size_t i = 0; i < (sizeof(apis) / sizeof(apis[0])) - 1; i++) {
            if (apis[i] == targetapi) {
                if ((code = supports[i]())) { return (DBCOptRenderSystem){ .code = code }; }

                DBCOptPointer opointer = allocs[i](a);

                if (!opointer.valid) {
                    return (DBCOptRenderSystem){ .code = opointer.code };
                }

                DBCRenderSystem* sys = opointer.pointer;

                if ((code = sys->vtable.init(sys, builder))) {
                    dbc_free(a, sys);
                    DBC_ERROR("{char*} render system init failed: {code}", names[i], code);
                    return (DBCOptRenderSystem){ .code = code};
                }

                return (DBCOptRenderSystem){
                    .valid = true,
                    .system = sys
                };
            }
        }

        DBC_ERROR("DBC compiled without support for the requested graphics backend");
        return (DBCOptRenderSystem){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
    }
}


void dbc_renderBuilderSetVulkaRequireDiscreteGPU(DBCRenderBuilder* builder, bool required) {
    builder->vulkan.requireDiscrete = required;
}

void dbc_renderBuilderSetVulkanDeviceID(DBCRenderBuilder* builder, strview name) {
    builder->vulkan.deviceName = name;
}

void dbc_renderBuilderSetVulkanDeviceAuto(DBCRenderBuilder* builder) {
    builder->vulkan.deviceName = (strview){0};
}

void dbc_renderSystemDestroy(DBCRenderSystem* system) {
    PARAM_CHECK(system,
        DBC_ERROR("Invalid render system to destroy"); return;
    );

    DBCAllocator* a = system->allocator;
    system->vtable.deinit(system);
    dbc_free(a, system);
}


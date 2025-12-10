
#include "dbc/render/gles/glessystem.h"
#include "dbc/system/file.h"
#include "dbc/render/render.h"
#include "dbc/container/stablearray.h"

#include "dbc/lib/egl.h"
#include "dbc/lib/gles.h"

#if DBC_LIBRARY_WAYLAND_PRESENT
#include "dbc/platform/linux/window/wayland.h"
#include "dbc/platform/linux/lib/waylandegl.h"
#endif

typedef struct {
    int32_t program;
} DBCGLESShader;

typedef struct {
    DBCRenderSystem base;
    DBCWindow* window;
    EGLDisplay display;
    EGLConfig config;
    EGLContext context;
    EGLSurface surface;

    DBCRenderSource src;
    DBCStableArray shaders;
    uint32_t nextShader;
    
    #if DBC_LIBRARY_WAYLAND_PRESENT
    struct wl_egl_window* wlegl;
    #endif
} DBCGLESSystem;

void dbc_glesDeinit(DBCRenderSystem* s);
ErrorCode dbc_glesWinResize(DBCRenderSystem* s, DBCWindow* window);

static ErrorCode dbc_glesLoadWrapper(DBCLibrary lib, const char* name, void** symbolOut) {
    void* sym = eglGetProcAddress(name);
    if (!sym) { return ERR_NO_SUCH_SYMBOL; }
    *symbolOut = sym;
    return ERR_SUCCESS;
}

static ErrorCode dbc_glesResizeWrapper(DBCWindow* window) {
    DBCGLESSystem* self = window->renderData;
    return dbc_glesWinResize((DBCRenderSystem*)self, window);
}

static ErrorCode dbc_eglLoadWrapper(DBCLibrary lib, const char* name, void** symbolOut) {
    if (dbc_strequal(name, "eglGetProcAddress")) {
        return dbc_librarySymbol(lib, name, symbolOut);
    }
    else {
        *symbolOut = eglGetProcAddress(name);
        return *symbolOut ? ERR_SUCCESS : ERR_NO_SUCH_SYMBOL;
    }
}

ErrorCode dbc_glesInit(DBCRenderSystem* s, DBCRenderBuilder* builder) {
    ErrorCode code = ERR_SUCCESS;
    DBCGLESSystem* self = (DBCGLESSystem*)s;

    try(dbc_libLoadEGL(dbc_eglLoadWrapper)) {
        goto end;
    }

    try(dbc_libLoadGLES(dbc_glesLoadWrapper)) {
        goto end;
    }

    if (builder->renderSourceCount != 1) {
        DBC_ERROR("GLES only supports exactly one render source");
        return ERR_INVALID_CONFIGURATION;
    }

    if (builder->renderTargetCount != 1) {
        DBC_ERROR("GLES only supports exactly one window render target");
        return ERR_INVALID_CONFIGURATION;
    }

    if (builder->renderTargets[0].type != DBC_RENDERTARGET_TYPE_WINDOW) {
        DBC_ERROR("GLES only supports exactly one window render target");
        return ERR_INVALID_CONFIGURATION;
    }

    self->window = builder->renderTargets[0].as.window;
    self->window->renderData = self;
    self->window->vtable.renderResize = dbc_glesResizeWrapper;

    DBCWindowSystem* system = self->window->parent;
    DBCWindowAPI winapi = self->window->parent->api;

    switch(winapi) {
        case DBC_WINDOWAPI_X11:
        case DBC_WINDOWAPI_XCB:
        case DBC_WINDOWAPI_LINUXFB:
        case DBC_WINDOWAPI_WINDOWS:
            return ERR_NOT_HANDLED;

        #if DBC_LIBRARY_WAYLAND_PRESENT
        case DBC_WINDOWAPI_WAYLAND: {
            if (!dbc_libIsLoadedWaylandEGL()) {
                try(dbc_libLoadWaylandEGL()) {
                    DBC_ERROR("Failed to load wayland egl");
                    goto end;
                }
            }

            DBCWaylandWindowSystem* wlsys = (DBCWaylandWindowSystem*)system;
            self->display = eglGetDisplay((EGLNativeDisplayType)wlsys->dpy);
        }
        #else
        case DBC_WINDOWAPI_WAYLAND: return ERR_COMPILED_WITHOUT_SUPPORT;
        #endif
    }

    if (self->display == EGL_NO_DISPLAY) {
        DBC_ERROR("Failed to get EGL display");
        return ERR_SYSCALL_FAIL;
    }

    EGLint major, minor;
    if (!eglInitialize(self->display, &major, &minor)) {
        DBC_ERROR("Failed to init EGL: {int32_t:x}");
        return ERR_SYSCALL_FAIL;
    }

    EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_NONE
    };

    EGLint num_configs;
    if (!eglChooseConfig(self->display, config_attribs, &self->config, 1, &num_configs) || num_configs == 0) {
        DBC_ERROR("Failed to choose EGL config: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    EGLint context_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    self->context = eglCreateContext(self->display, self->config, EGL_NO_CONTEXT, context_attribs);
    if (self->context == EGL_NO_CONTEXT) {
        DBC_ERROR("Failed to create EGL context: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    switch(winapi) {
        case DBC_WINDOWAPI_X11:
        case DBC_WINDOWAPI_XCB:
        case DBC_WINDOWAPI_LINUXFB:
        case DBC_WINDOWAPI_WINDOWS:
            return ERR_NOT_HANDLED;

        #if DBC_LIBRARY_WAYLAND_PRESENT
        case DBC_WINDOWAPI_WAYLAND: {
            DBCWaylandWindowSystem* wlsys = (DBCWaylandWindowSystem*)system;
            DBCWaylandWindow* wlwin = (DBCWaylandWindow*)self->window;

            self->display = eglGetDisplay((EGLNativeDisplayType)wlsys->dpy);

            self->wlegl = wl_egl_window_create(wlwin->surf, wlwin->base.width, wlwin->base.height);
            if (!self->wlegl) {
                DBC_ERROR("Failed to create wl_egl surface");
                return ERR_SYSCALL_FAIL;
            }

            self->surface = eglCreateWindowSurface(self->display, self->config, (EGLNativeWindowType)self->wlegl, NULL);
            if (self->surface == EGL_NO_SURFACE) {
                DBC_ERROR("Failed to create Wayland EGL surface: {int32_t:x}", eglGetError());
                return ERR_SYSCALL_FAIL;
            }
        }
        #else
        case DBC_WINDOWAPI_WAYLAND: return ERR_COMPILED_WITHOUT_SUPPORT;
        #endif
    }

    if (!eglMakeCurrent(self->display, self->surface, self->surface, self->context)) {
        DBC_ERROR("Failed to make EGL context current");
        return ERR_SYSCALL_FAIL;
    }

    eglSwapInterval(self->display, 1);

    DBC_INFO("EGL Version: {char*}", eglQueryString(self->display, EGL_VERSION));
    DBC_INFO("OpenGL ES Version: {char*}", glGetString(GL_VERSION));
    DBC_INFO("OpenGL ES Renderer: {char*}", glGetString(GL_RENDERER));

    self->src.parent = s;
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
end:
    if (code) { dbc_glesDeinit(s); }
    return code;
}

void dbc_glesDeinit(DBCRenderSystem* s) {
    DBCGLESSystem* self = (DBCGLESSystem*)s;

    dbc_libUnloadEGL();
    dbc_libUnloadGLES();
    dbc_libUnloadWaylandEGL();
}

ErrorCode dbc_glesCmdFetchWindowRenderSource(DBCGLESSystem* self, DBCCmdFetchWindowRenderSource* cmd) {
    cmd->renderSource = &self->src;
    return ERR_SUCCESS;
}

ErrorCode dbc_glesCmdFrameBegin(DBCGLESSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    glClear(GL_COLOR_BUFFER_BIT);
    return ERR_SUCCESS;
}

ErrorCode dbc_glesCmdFrameEnd(DBCGLESSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    glFlush();
    if (eglSwapBuffers(self->display, self->surface) != EGL_TRUE) {
        DBC_ERROR("Failed to swap buffers: {int32_t:x}", eglGetError());
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glesCmdRenderPassBegin(DBCGLESSystem* self, DBCRenderSource* src, DBCCmdRenderPassBegin* cmd) {
    return ERR_SUCCESS;
}

ErrorCode dbc_glesCmdRenderPassEnd(DBCGLESSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    return ERR_SUCCESS;
}

ErrorCode dbc_glesCmdShaderCreate(DBCGLESSystem* self, DBCCmdShaderCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    uint32_t program = 0;

    uint32_t stages[DBC_MAX_SHADER_STAGES] = {0};
    char errbuf[4096];

    size_t stageidx = 0;
    for (;stageidx < arraylen(cmd->data.stages); stageidx++) {
        const DBCShaderStage* stage_data = &cmd->data.stages[stageidx];

        switch(stage_data->type) {
            case DBC_SHADER_STAGE_VERTEX: stages[stageidx] = glCreateShader(GL_VERTEX_SHADER); break;
            case DBC_SHADER_STAGE_FRAGMENT: stages[stageidx] = glCreateShader(GL_FRAGMENT_SHADER); break;
            default: code = ERR_UNSUPPORTED_SHADER_STAGE; goto end;
        }

        switch(stage_data->language) {
            case DBC_SHADER_LANG_GLSL: {
                const GLchar* const* text = (const GLchar* const*)&stage_data->as.text.data;
                GLint len = (GLint)stage_data->as.text.len;
                glShaderSource(stages[stageidx], 1, text, &len);
            } break;
            default: code = ERR_UNSUPPORTED_SHADER_LANG; goto end;
        }

        glCompileShader(stages[stageidx]);

        int32_t success;
        glGetShaderiv(stages[stageidx], GL_COMPILE_STATUS, &success);

        if (!success) {
            glGetShaderInfoLog(stages[stageidx], arraylen(errbuf), NULL, errbuf);
            DBC_ERROR("Shader compilation failed: {char*}", errbuf);
            code = ERR_COMPILATION_FAILED;
            goto end;
        }
    }

    program = glCreateProgram();

    for(size_t i = 0; i < stageidx; i++) {
        glAttachShader(program, stages[i]);
    }

    glLinkProgram(program);

    int32_t success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        glGetProgramInfoLog(program, arraylen(errbuf), NULL, errbuf);
        DBC_ERROR("Shader linking failed: {char*}", errbuf);
        code = ERR_COMPILATION_FAILED;
        goto end;
    }

    DBCResource rsrc = {
        .type = DBC_RESOURCE_TYPE_SHADER,
        .id = self->nextShader++,
        .generation = 0,
    };

    DBCGLESShader shader = {
        .program = program
    };

    try(dbc_stableArrayInsert(&self->shaders, rsrc.id, &shader)) {
        goto end;
    }

    cmd->handleOut = rsrc;

end:
    if (code && program != 0) { glDeleteProgram(program); } 

    for(size_t i = 0; i < stageidx; i++) { glDeleteShader(stages[i]); }

    return code;
}

ErrorCode dbc_glesCmdQuerySupported(DBCGLESSystem* self, DBCCmdQuerySupported* cmd) {
    switch(cmd->typeToCheck) {
        case DBC_CMD_QUERY_SUPPORTED:
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE:
        case DBC_CMD_FRAME_BEGIN:
        case DBC_CMD_FRAME_END:
        case DBC_CMD_RENDER_PASS_BEGIN:
        case DBC_CMD_RENDER_PASS_END:
        case DBC_CMD_SHADER_CREATE:
            cmd->supportedOut = true;
        default:
            cmd->supportedOut = false;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glesSubmit(DBCRenderSystem* s, DBCRenderSource* src, DBCRenderCommand* command) {
    DBCGLESSystem* self = (DBCGLESSystem*)s;

    switch(command->type) {
        case DBC_CMD_QUERY_SUPPORTED: return dbc_glesCmdQuerySupported(self, (DBCCmdQuerySupported*)command);
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE: return dbc_glesCmdFetchWindowRenderSource(self, (DBCCmdFetchWindowRenderSource*)command);
        case DBC_CMD_FRAME_BEGIN: return dbc_glesCmdFrameBegin(self, src, command);
        case DBC_CMD_FRAME_END: return dbc_glesCmdFrameEnd(self, src, command);
        case DBC_CMD_RENDER_PASS_BEGIN: return dbc_glesCmdRenderPassBegin(self, src, (DBCCmdRenderPassBegin*)command); 
        case DBC_CMD_RENDER_PASS_END: return dbc_glesCmdRenderPassEnd(self, src, command);
        case DBC_CMD_SHADER_CREATE: return dbc_glesCmdShaderCreate(self, (DBCCmdShaderCreate*)command);
        default:
            return ERR_COMMAND_UNKNOWN;
    }
}

ErrorCode dbc_glesWinResize(DBCRenderSystem* s, DBCWindow* window) {
    DBCGLESSystem* self = (DBCGLESSystem*)s;

    #if DBC_LIBRARY_WAYLAND_PRESENT
    if (self->window->parent->api == DBC_WINDOWAPI_WAYLAND) {
        DBCWaylandWindow* wlwin = (DBCWaylandWindow*)window;
        if (self->wlegl) {
            wl_egl_window_resize(self->wlegl, window->width, window->height, 0, 0);
        }
    }
    #endif
    
    glViewport(0, 0, window->width, window->height);
    
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        DBC_ERROR("OpenGL error in resize: 0x%x", error);
        return ERR_SYSCALL_FAIL;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glesSystemSupported() {
    return dbc_libIsAvailableGLES() && dbc_libIsAvailableEGL() ? ERR_SUCCESS : ERR_BAD_ENVIRON;
}

DBCOptPointer dbc_glesSystemAllocate(DBCAllocator* alloc) {
    DBCGLESSystem* system = dbc_alloc(alloc, sizeof(DBCGLESSystem));
    if (!system) {
        return (DBCOptPointer){
            .code = ERR_ALLOC_FAIL
        };
    } 

    memset(system, 0, sizeof(*system));

    system->base = (DBCRenderSystem){
        .api = DBC_RENDERAPI_GLES,
        .allocator = alloc,
        .vtable = {
            .init = dbc_glesInit,
            .deinit = dbc_glesDeinit,
            .submit = dbc_glesSubmit,
            .winResize = dbc_glesWinResize
        }
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = system
    };
}
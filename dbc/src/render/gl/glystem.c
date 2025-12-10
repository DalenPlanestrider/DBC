#include "dbc/render/gl/glsystem.h"
#include "dbc/system/file.h"
#include "dbc/render/render.h"
#include "dbc/container/stablearray.h"

#include "dbc/lib/egl.h"
#include "dbc/lib/gl.h"
#include "dbc/format/glsl.h"

#if DBC_LIBRARY_WAYLAND_PRESENT
#include "dbc/platform/linux/window/wayland.h"
#include "dbc/platform/linux/lib/waylandegl.h"
#endif

#if DBC_LIBRARY_XCB_PRESENT
#include "dbc/platform/linux/window/xcb.h"
#endif

typedef struct {
    DBCResource handle;
    int32_t program;
    uint32_t refct;
} DBCGLShader;

typedef struct {
    DBCResource handle;
    uint32_t texture;
    uint32_t refct;
} DBCGLTexture;

typedef struct {
    DBCResource handle;
    DBCResource shader;
    DBCResource textures[DBC_MAX_MATERIAL_TEXTURES];
} DBCGLMaterial;

typedef struct {
    DBCResource handle;
    uint32_t vao, vbo, ebo;
    size_t vertCount, indexCount;
} DBCGLMesh;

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
    DBCResource currentShader;
    uint32_t shaderVAO;

    DBCStableArray materials;
    uint32_t nextMaterial;
    DBCResource currentMaterial;

    DBCStableArray textures;
    uint32_t nextTexture;

    DBCStableArray meshes;
    uint32_t nextMesh;
    DBCResource currentMesh;

    uint32_t currentVAO;

    mat4 view;
    mat4 projection;
    mat4 vp;
    
    #if DBC_LIBRARY_WAYLAND_PRESENT
    struct wl_egl_window* wlegl;
    #endif
} DBCGLSystem;

void dbc_glDeinit(DBCRenderSystem* s);
ErrorCode dbc_glWinResize(DBCRenderSystem* s, DBCWindow* window);

static ErrorCode dbc_glLoadWrapper(DBCLibrary lib, const char* name, void** symbolOut) {
    *symbolOut = eglGetProcAddress(name);
    return *symbolOut ? ERR_SUCCESS : ERR_NO_SUCH_SYMBOL;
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

static ErrorCode dbc_glResizeWrapper(DBCWindow* window) {
    DBCGLSystem* self = window->renderData;
    return dbc_glWinResize((DBCRenderSystem*)self, window);
}

ErrorCode dbc_glInit(DBCRenderSystem* s, DBCRenderBuilder* builder) {
    ErrorCode code = ERR_SUCCESS;
    DBCGLSystem* self = (DBCGLSystem*)s;

    try(dbc_libLoadEGL(dbc_eglLoadWrapper)) {
        goto end;
    }

    if (builder->renderSourceCount != 1) {
        DBC_ERROR("GL only supports exactly one render source");
        return ERR_INVALID_CONFIGURATION;
    }

    if (builder->renderTargetCount != 1) {
        DBC_ERROR("GL only supports exactly one window render target");
        return ERR_INVALID_CONFIGURATION;
    }

    if (builder->renderTargets[0].type != DBC_RENDERTARGET_TYPE_WINDOW) {
        DBC_ERROR("GL only supports exactly one window render target");
        return ERR_INVALID_CONFIGURATION;
    }

    self->window = builder->renderTargets[0].as.window;
    self->window->renderData = self;
    self->window->vtable.renderResize = dbc_glResizeWrapper;

    DBCWindowSystem* system = self->window->parent;
    DBCWindowAPI winapi = self->window->parent->api;

    switch(winapi) {
        case DBC_WINDOWAPI_X11:
        case DBC_WINDOWAPI_LINUXFB:
        case DBC_WINDOWAPI_WINDOWS:
            return ERR_WINDOW_NOT_SUPPORTED;

        #if DBC_LIBRARY_XCB_PRESENT
        case DBC_WINDOWAPI_XCB: {
            const char* extensions = eglQueryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
            strview v = dbc_strviewFrom(extensions);
            
            if (!dbc_strviewContains(&v, "EGL_EXT_platform_xcb")) {
                return ERR_MISSING_EGL_EXTENSION;
            }

            DBCXCBSystem* xcbsys = (DBCXCBSystem*)system;
            self->display = eglGetPlatformDisplayEXT(EGL_PLATFORM_XCB_EXT, xcbsys->conn, NULL);
        } break;
        #else
        case DBC_WINDOWAPI_XCB: return ERR_COMPILED_WITHOUT_SUPPORT;
        #endif


        #if DBC_LIBRARY_WAYLAND_PRESENT
        case DBC_WINDOWAPI_WAYLAND: {
            try(dbc_libLoadWaylandEGL()) {
                DBC_ERROR("Failed to load wayland egl");
                goto end;
            }

            DBCWaylandWindowSystem* wlsys = (DBCWaylandWindowSystem*)system;
            self->display = eglGetDisplay((EGLNativeDisplayType)wlsys->dpy);
        } break;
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
        DBC_ERROR("Failed to init EGL: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_NONE
    };

    EGLint num_configs;
    if (!eglChooseConfig(self->display, config_attribs, &self->config, 1, &num_configs) || num_configs == 0) {
        DBC_ERROR("Failed to choose EGL config: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    if (!eglBindAPI(EGL_OPENGL_API)) {
        DBC_ERROR("Failed to bind EGL opengl api: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    EGLint context_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 4,
        EGL_CONTEXT_MINOR_VERSION, 6,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };

    self->context = eglCreateContext(self->display, self->config, EGL_NO_CONTEXT, context_attribs);
    if (self->context == EGL_NO_CONTEXT) {
        DBC_ERROR("Failed to create EGL context: {int32_t:x}", eglGetError());
        return ERR_SYSCALL_FAIL;
    }

    switch(winapi) {
        case DBC_WINDOWAPI_X11:
        case DBC_WINDOWAPI_LINUXFB:
        case DBC_WINDOWAPI_WINDOWS:
            return ERR_NOT_HANDLED;

        #if DBC_LIBRARY_XCB_PRESENT
        case DBC_WINDOWAPI_XCB: {
            DBCXCBSystem* xcbsys = (DBCXCBSystem*)system;
            DBCXCBWindow* xcbwin = (DBCXCBWindow*)self->window;

            self->surface = eglCreatePlatformWindowSurfaceEXT(self->display, self->config, &xcbwin->window, NULL);
            if (self->surface == EGL_NO_SURFACE) {
                DBC_ERROR("Failed to create XCB EGL surface: {int32_t:x}", eglGetError());
                return ERR_SYSCALL_FAIL;
            }
        } break;
        #else
        case DBC_WINDOWAPI_XCB: return ERR_COMPILED_WITHOUT_SUPPORT;
        #endif

        #if DBC_LIBRARY_WAYLAND_PRESENT
        case DBC_WINDOWAPI_WAYLAND: {
            DBCWaylandWindowSystem* wlsys = (DBCWaylandWindowSystem*)system;
            DBCWaylandWindow* wlwin = (DBCWaylandWindow*)self->window;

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

    try(dbc_libLoadGL(dbc_glLoadWrapper)) {
        goto end;
    }

    eglSwapInterval(self->display, 0);

    DBC_INFO("EGL Version: {char*}", eglQueryString(self->display, EGL_VERSION));
    DBC_INFO("OpenGL Version: {char*}", glGetString(GL_VERSION));
    DBC_INFO("OpenGL Renderer: {char*}", glGetString(GL_RENDERER));

    self->src.parent = s;
    self->nextMaterial = 1;
    self->nextShader = 1;

    self->shaders = dbc_stableArrayInit(DBCGLShader, self->base.allocator);
    self->materials = dbc_stableArrayInit(DBCGLMaterial, self->base.allocator);
    self->textures = dbc_stableArrayInit(DBCGLTexture, self->base.allocator);
    self->meshes = dbc_stableArrayInit(DBCGLMesh, self->base.allocator);

    dbc_mat4Identity(self->view);
    dbc_mat4Identity(self->projection);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glViewport(0, 0, self->window->width, self->window->height);
    glGenVertexArrays(1, &self->shaderVAO);
end:
    if (code) { dbc_glDeinit(s); }
    return code;
}

void dbc_glDeinit(DBCRenderSystem* s) {
    DBCGLSystem* self = (DBCGLSystem*)s;

    foreach(DBCGLMesh*, mesh, &self->meshes) {
        glDeleteBuffers(1, &mesh->vbo);
        glDeleteBuffers(1, &mesh->ebo);
        glDeleteVertexArrays(1, &mesh->vao);
    }

    foreach(DBCGLTexture*, texture, &self->textures) {
        glDeleteTextures(1, &texture->texture);
    }

    foreach(DBCGLShader*, shader, &self->shaders) {
        glDeleteProgram(shader->program);
    }

    dbc_stableArrayDeinit(&self->meshes);
    dbc_stableArrayDeinit(&self->materials);
    dbc_stableArrayDeinit(&self->textures);
    dbc_stableArrayDeinit(&self->shaders);

    dbc_libUnloadEGL();
    dbc_libUnloadGL();
    dbc_libUnloadWaylandEGL();
}





ErrorCode dbc_glBindMaterial(DBCGLSystem* self, DBCResource material) {
    if (!dbc_resourceEqual(material, self->currentMaterial)) {
        DBCGLMaterial* mat = dbc_stableArrayAt(&self->materials, material.id);
        if (!mat) { return ERR_NO_MATERIAL; }

        self->currentMaterial = material;

        if (!dbc_resourceEqual(mat->shader, self->currentShader)) {
            DBCGLShader* shader = dbc_stableArrayAt(&self->shaders, mat->shader.id);
            if (!shader) { return ERR_NO_SHADER; }

            self->currentShader = mat->shader;
        
            glUseProgram(shader->program);
        }

        static_assert(arraylen(mat->textures) <= 32, "GL only supports up to 32 textures");

        for (size_t i = 0; i < arraylen(mat->textures); i++) {
            glActiveTexture(GL_TEXTURE0 + i);

            if (!dbc_resourceIsValid(mat->textures[i])) {
                glBindTexture(GL_TEXTURE_2D, 0);
            }
            else {
                DBCGLTexture* tex = dbc_stableArrayAt(&self->textures, mat->textures[i].id);
                if (!tex) { return ERR_NO_TEXTURE; }

                glBindTexture(GL_TEXTURE_2D, tex->texture);
            }
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glAnalyzeShader(DBCGLSystem* self, DBCGLShader* shader, const DBCShaderStage* stage) {
    ErrorCode code = ERR_SUCCESS;

    if (stage->type == DBC_SHADER_STAGE_VERTEX) {
        if (stage->language == DBC_SHADER_LANG_GLSL) {

        }
    }

    return ERR_SUCCESS;
}





ErrorCode dbc_glCmdFetchWindowRenderSource(DBCGLSystem* self, DBCCmdFetchWindowRenderSource* cmd) {
    cmd->renderSource = &self->src;
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdFrameBegin(DBCGLSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    glClear(GL_COLOR_BUFFER_BIT);
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdFrameEnd(DBCGLSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    glFlush();
    if (eglSwapBuffers(self->display, self->surface) != EGL_TRUE) {
        DBC_ERROR("Failed to swap buffers: {int32_t:x}", eglGetError());
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdRenderPassBegin(DBCGLSystem* self, DBCRenderSource* src, DBCCmdRenderPassBegin* cmd) {
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdRenderPassEnd(DBCGLSystem* self, DBCRenderSource* src, DBCRenderCommand* cmd) {
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdShaderCreate(DBCGLSystem* self, DBCCmdShaderCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    uint32_t program = 0;

    uint32_t stages[DBC_MAX_SHADER_STAGES] = {0};
    char errbuf[4096];

    DBCGLShader shader = {0};

    size_t stageidx = 0;
    for (;stageidx < arraylen(cmd->data.stages); stageidx++) {
        const DBCShaderStage* stage_data = &cmd->data.stages[stageidx];

        bool done = false;

        switch(stage_data->type) {
            case DBC_SHADER_STAGE_VERTEX: stages[stageidx] = glCreateShader(GL_VERTEX_SHADER); break;
            case DBC_SHADER_STAGE_FRAGMENT: stages[stageidx] = glCreateShader(GL_FRAGMENT_SHADER); break;
            case DBC_SHADER_STAGE_NONE: done = true; break;
            default: code = ERR_UNSUPPORTED_SHADER_STAGE; goto end;
        }

        if (done) { break; }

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

        try(dbc_glAnalyzeShader(self, &shader, stage_data)) {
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

    shader.handle = rsrc;
    shader.program = program;

    try(dbc_stableArrayInsert(&self->shaders, rsrc.id, &shader)) {
        goto end;
    }

    cmd->handleOut = rsrc;

end:
    if (code && program != 0) { glDeleteProgram(program); } 

    for(size_t i = 0; i < stageidx; i++) { glDeleteShader(stages[i]); }

    return code;
}

ErrorCode dbc_glCmdMaterialCreate(DBCGLSystem* self, DBCCmdMaterialCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    if (cmd->shader.type != DBC_RESOURCE_TYPE_SHADER) {
        return ERR_ILLEGAL_PARAMS;
    }

    DBCGLShader* shad = dbc_stableArrayAt(&self->shaders, cmd->shader.id);
    if (shad == NULL) {
        return ERR_NO_SHADER;
    }

    for (size_t i = 0; i < cmd->textureCount; i++) {
        DBCGLTexture* tex = dbc_stableArrayAt(&self->textures, cmd->textures[i].id);
        if (!tex) { return ERR_NO_TEXTURE; }

        tex->refct++;
    }

    DBCResource rsrc = {
        .type = DBC_RESOURCE_TYPE_MATERIAL,
        .id = self->nextMaterial++,
        .generation = 0,
    };

    DBCGLMaterial mat = {
        .handle = rsrc,
        .shader = shad->handle
    };

    try(dbc_stableArrayInsert(&self->materials, rsrc.id, &mat)) {
        return code;
    }

    memcpy(mat.textures, cmd->textures, cmd->textureCount * sizeof(*cmd->textures));


    shad->refct++;

    cmd->handleOut = rsrc;

    return code;
}


ErrorCode dbc_glCmdShaderDraw(DBCGLSystem* self, DBCCmdShaderDraw* cmd) {
    ErrorCode code = ERR_SUCCESS;

    if (cmd->material.type != DBC_RESOURCE_TYPE_MATERIAL) { return ERR_ILLEGAL_PARAMS; }

    try(dbc_glBindMaterial(self, cmd->material)) {
        return code;
    }

    if (self->currentVAO != self->shaderVAO) {
        glBindVertexArray(self->shaderVAO);
        self->currentVAO = self->shaderVAO;
    }

    glDrawArrays(GL_TRIANGLES, 0, cmd->vertexCount);
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdMeshCreate(DBCGLSystem* self, DBCCmdMeshCreate* cmd) {
    ErrorCode code = ERR_SUCCESS;

    uint32_t backupVao = self->currentVAO;

    uint32_t vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

    const DBCMeshLayout* layout = &cmd->data.layout;

    size_t stride = dbc_vertexStride(layout);

    glBufferData(GL_ARRAY_BUFFER, stride * cmd->data.vertexCount, cmd->data.vertexData, GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, cmd->data.indexCount * sizeof(*cmd->data.indexData), cmd->data.indexData, GL_STATIC_DRAW);

    size_t offset = 0;
    size_t attrib = 0;
    for (size_t i = 0; i < arraylen(layout->fields); i++) {
        bool done = false;

        switch(layout->fields[i]) {
            case DBC_VERTEX_NONE: done = true; break;
            case DBC_VERTEX_POS_VEC2:       
            case DBC_VERTEX_UV_VEC2:
            case DBC_VERTEX_GENERIC_VEC2:
                glVertexAttribPointer(attrib, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (const void*)offset); offset += 2 * sizeof(float);
                break;
            
            case DBC_VERTEX_POS_VEC3:       
            case DBC_VERTEX_UV_VEC3:
            case DBC_VERTEX_COLOR_VEC3:
            case DBC_VERTEX_NORMAL_VEC3:
            case DBC_VERTEX_TANGENT_VEC3:
            case DBC_VERTEX_BITANGENT_VEC3:
            case DBC_VERTEX_GENERIC_VEC3:
                glVertexAttribPointer(attrib, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (const void*)offset); offset += 3 * sizeof(float);
                break;
            case DBC_VERTEX_UV_VEC4:
            case DBC_VERTEX_COLOR_VEC4:
            case DBC_VERTEX_GENERIC_VEC4:
                glVertexAttribPointer(attrib, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)offset); offset += 4 * sizeof(float);
                break;
            case DBC_VERTEX_GENERIC_FLOAT:  glVertexAttribPointer(attrib, 1, GL_FLOAT, GL_FALSE, 1 * sizeof(float), (const void*)offset); offset += 1 * sizeof(float); break;
            case DBC_VERTEX_GENERIC_INT:    glVertexAttribPointer(attrib, 1, GL_INT, GL_FALSE, 1 * sizeof(int), (const void*)offset); offset += 1 * sizeof(int); break;
            case DBC_VERTEX_GENERIC_IVEC2:  glVertexAttribPointer(attrib, 2, GL_INT, GL_FALSE, 2 * sizeof(int), (const void*)offset); offset += 2 * sizeof(int); break;
            case DBC_VERTEX_GENERIC_IVEC3:  glVertexAttribPointer(attrib, 3, GL_INT, GL_FALSE, 3 * sizeof(int), (const void*)offset); offset += 3 * sizeof(int); break;
            case DBC_VERTEX_GENERIC_IVEC4:  glVertexAttribPointer(attrib, 4, GL_INT, GL_FALSE, 4 * sizeof(int), (const void*)offset); offset += 4 * sizeof(int); break;
            case DBC_VERTEX_GENERIC_UINT:   glVertexAttribPointer(attrib, 1, GL_UNSIGNED_INT, GL_FALSE, 1 * sizeof(uint32_t), (const void*)offset); offset += 1 * sizeof(uint32_t); break;
            case DBC_VERTEX_GENERIC_UVEC2:  glVertexAttribPointer(attrib, 2, GL_UNSIGNED_INT, GL_FALSE, 2 * sizeof(uint32_t), (const void*)offset); offset += 2 * sizeof(uint32_t); break;
            case DBC_VERTEX_GENERIC_UVEC3:  glVertexAttribPointer(attrib, 3, GL_UNSIGNED_INT, GL_FALSE, 3 * sizeof(uint32_t), (const void*)offset); offset += 3 * sizeof(uint32_t); break;
            case DBC_VERTEX_GENERIC_UVEC4:  glVertexAttribPointer(attrib, 4, GL_UNSIGNED_INT, GL_FALSE, 4 * sizeof(uint32_t), (const void*)offset); offset += 4 * sizeof(uint32_t); break;
            default:
                code = ERR_UNSUPPORTED_MESH_LAYOUT;
                goto end;
        }

        if (done) { break; }

        glEnableVertexAttribArray(attrib++);
    }

    DBCResource rsrc = {
        .type = DBC_RESOURCE_TYPE_MESH,
        .id = self->nextMesh++
    };

    DBCGLMesh mesh = {
        .handle = rsrc,
        .vao = vao,
        .vbo = vbo,
        .ebo = ebo,
        .vertCount = cmd->data.vertexCount,
        .indexCount = cmd->data.indexCount
    };

    try(dbc_stableArrayInsert(&self->meshes, rsrc.id, &mesh)) {
        goto end;
    }

    cmd->handleOut = rsrc;

end:
    if (code) {
        glDeleteBuffers(1, &ebo);
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }

    glBindVertexArray(backupVao);
    return code;
}

ErrorCode dbc_glCmdMeshDraw(DBCGLSystem* self, DBCRenderSource* src, DBCCmdMeshDraw* cmd) {
    ErrorCode code = ERR_SUCCESS;

    try(dbc_glBindMaterial(self, cmd->material)) {
        return code;
    }

    DBCGLMesh* m = dbc_stableArrayAt(&self->meshes, cmd->mesh.id);
    if (!m) { return ERR_NO_MESH; }

    if (!dbc_resourceEqual(self->currentMesh, m->handle)) {
        glBindVertexArray(m->vao);
        self->currentMesh = m->handle;
    }

    glDrawElements(GL_TRIANGLES, m->indexCount, GL_UNSIGNED_INT, 0);
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdMeshDrawTransform(DBCGLSystem* self, DBCRenderSource* src, DBCCmdMeshDrawTransform* cmd) {
    mat4 mvp;
    dbc_mat4Mul(mvp, cmd->transform, self->vp);
}

ErrorCode dbc_glCmdViewSet(DBCGLSystem* self, DBCCmdSetView* cmd) {
    dbc_mat4Dup(self->view, cmd->transform);
    dbc_mat4Mul(self->vp, self->view, self->projection);
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdProjectionSet(DBCGLSystem* self, DBCCmdSetProjection* cmd) {
    dbc_mat4Dup(self->projection, cmd->transform);
    dbc_mat4Mul(self->vp, self->view, self->projection);
    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdResourceDestroy(DBCGLSystem* self, DBCCmdResourceDestroy* cmd) {
    DBCResource rsrc = cmd->resource;

    switch(rsrc.type) {
        case DBC_RESOURCE_TYPE_SHADER: {
            DBCGLShader* shader = dbc_stableArrayAt(&self->shaders, rsrc.id);
            if (!shader) { return ERR_NO_SHADER; }
            if (shader->refct > 0) { return ERR_IN_USE; }

            glDeleteProgram(shader->program);
            dbc_stableArrayRemove(&self->shaders, rsrc.id);
        } break;
        case DBC_RESOURCE_TYPE_TEXTURE: {
            DBCGLTexture* texture = dbc_stableArrayAt(&self->textures, rsrc.id);
            if (!texture) { return ERR_NO_TEXTURE; }
            if (texture->refct > 0) { return ERR_IN_USE; }

            glDeleteTextures(1, &texture->texture);
            dbc_stableArrayRemove(&self->textures, rsrc.id);
        } break;
        case DBC_RESOURCE_TYPE_MATERIAL: {
            DBCGLMaterial* mat = dbc_stableArrayAt(&self->materials, rsrc.id);
            if (!mat) { return ERR_NO_MATERIAL; }

            DBCGLShader* shad = dbc_stableArrayAt(&self->shaders, mat->handle.id);
            if (shad && shad->refct > 0) { shad->refct--; }

            for(size_t i = 0; i < arraylen(mat->textures); i++) {
                DBCGLTexture* tex = dbc_stableArrayAt(&self->textures, mat->textures[i].id);
                if (tex && tex->refct > 0) { tex->refct--; }
            }

            dbc_stableArrayRemove(&self->materials, rsrc.id);
        } break;
        case DBC_RESOURCE_TYPE_MESH: {
            DBCGLMesh* mesh = dbc_stableArrayAt(&self->meshes, rsrc.id);
            if (!mesh) { return ERR_NO_MESH; }

            glDeleteBuffers(1, &mesh->vbo);
            glDeleteBuffers(1, &mesh->ebo);
            glDeleteVertexArrays(1, &mesh->vao);

            dbc_stableArrayRemove(&self->meshes, rsrc.id);
        } break;
        default:
            return ERR_UNKNOWN_RESOURCE_TYPE;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glCmdQuerySupported(DBCGLSystem* self, DBCCmdQuerySupported* cmd) {
    switch(cmd->typeToCheck) {
        case DBC_CMD_QUERY_SUPPORTED:
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE:
        case DBC_CMD_FRAME_BEGIN:
        case DBC_CMD_FRAME_END:
        case DBC_CMD_RENDER_PASS_BEGIN:
        case DBC_CMD_RENDER_PASS_END:
        case DBC_CMD_SHADER_CREATE:
        case DBC_CMD_SHADER_DRAW:
        case DBC_CMD_MATERIAL_CREATE:
        case DBC_CMD_MESH_CREATE:
        case DBC_CMD_MESH_DRAW:
        case DBC_CMD_MESH_DRAW_TRANSFORM:
        case DBC_CMD_VIEW_SET:
        case DBC_CMD_PROJECTION_SET:
        case DBC_CMD_RESOURCE_DESTROY:
            cmd->supportedOut = true;
        default:
            cmd->supportedOut = false;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_glSubmit(DBCRenderSystem* s, DBCRenderSource* src, DBCRenderCommand* command) {
    DBCGLSystem* self = (DBCGLSystem*)s;

    switch(command->type) {
        case DBC_CMD_QUERY_SUPPORTED: return dbc_glCmdQuerySupported(self, (DBCCmdQuerySupported*)command);
        case DBC_CMD_FETCH_WINDOW_RENDERSOURCE: return dbc_glCmdFetchWindowRenderSource(self, (DBCCmdFetchWindowRenderSource*)command);
        case DBC_CMD_FRAME_BEGIN: return dbc_glCmdFrameBegin(self, src, command);
        case DBC_CMD_FRAME_END: return dbc_glCmdFrameEnd(self, src, command);
        case DBC_CMD_RENDER_PASS_BEGIN: return dbc_glCmdRenderPassBegin(self, src, (DBCCmdRenderPassBegin*)command); 
        case DBC_CMD_RENDER_PASS_END: return dbc_glCmdRenderPassEnd(self, src, command);
        case DBC_CMD_SHADER_CREATE: return dbc_glCmdShaderCreate(self, (DBCCmdShaderCreate*)command);
        case DBC_CMD_MATERIAL_CREATE: return dbc_glCmdMaterialCreate(self, (DBCCmdMaterialCreate*)command);
        case DBC_CMD_SHADER_DRAW: return dbc_glCmdShaderDraw(self, (DBCCmdShaderDraw*)command);
        case DBC_CMD_MESH_CREATE: return dbc_glCmdMeshCreate(self, (DBCCmdMeshCreate*)command);
        case DBC_CMD_MESH_DRAW: return dbc_glCmdMeshDraw(self, src, (DBCCmdMeshDraw*)command);
        case DBC_CMD_MESH_DRAW_TRANSFORM: return dbc_glCmdMeshDrawTransform(self, src, (DBCCmdMeshDrawTransform*)command);
        case DBC_CMD_VIEW_SET: return dbc_glCmdViewSet(self, (DBCCmdSetView*)command);
        case DBC_CMD_PROJECTION_SET: return dbc_glCmdProjectionSet(self, (DBCCmdSetProjection*)command);
        case DBC_CMD_RESOURCE_DESTROY: return dbc_glCmdResourceDestroy(self, (DBCCmdResourceDestroy*)command);
        default:
            return ERR_COMMAND_UNKNOWN;
    }
}

ErrorCode dbc_glWinResize(DBCRenderSystem* s, DBCWindow* window) {
    DBCGLSystem* self = (DBCGLSystem*)s;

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

ErrorCode dbc_glSystemSupported() {
    return dbc_libIsAvailableGL() && dbc_libIsAvailableEGL() ? ERR_SUCCESS : ERR_BAD_ENVIRON;
}

DBCOptPointer dbc_glSystemAllocate(DBCAllocator* alloc) {
    DBCGLSystem* system = dbc_alloc(alloc, sizeof(DBCGLSystem));
    if (!system) {
        return (DBCOptPointer){
            .code = ERR_ALLOC_FAIL
        };
    } 

    memset(system, 0, sizeof(*system));

    system->base = (DBCRenderSystem){
        .api = DBC_RENDERAPI_OPENGL,
        .allocator = alloc,
        .vtable = {
            .init = dbc_glInit,
            .deinit = dbc_glDeinit,
            .submit = dbc_glSubmit,
            .winResize = dbc_glWinResize
        }
    };

    return (DBCOptPointer){
        .valid = true,
        .pointer = system
    };
}
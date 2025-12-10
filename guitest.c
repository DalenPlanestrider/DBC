#include <dbc/util/entrypoint.h>
#include <dbc/window/window.h>
#include <dbc/render/render.h>
#include <dbc/render/wrapper.h>
#include <dbc/system/time.h>
#include <dbc/system/file.h>
#include <dbc/input/window.h>
#include <dbc/input/mouse.h>
#include <dbc/container/array.h>


#if 1

DBCRenderSystem* render = NULL;
DBCWindowSystem* windows = NULL;
DBCWindow* window = NULL;
DBCRenderSource* src = NULL;

bool running = true;

ErrorCode dbc_main(int argc, const char* const* argv) {
    ErrorCode code = ERR_SUCCESS;

    DBCOptWindowSystem owsys = {0};
    DBCOptWindow owin = {0};
    DBCRenderBuilder builder = {0};
    DBCOptPointer osrcptr = {0};
    DBCOptPointer otgtptr = {0};

    DBCWindowSystemContext wctx = {
        .api = DBC_WINDOWAPI_WAYLAND
    };

    // Set up window/renderer
    owsys = dbc_windowSystemCreate(dbc_globalAllocator(), &wctx);
    if (!owsys.valid) { code = owsys.code; goto error; }

    windows = owsys.system;

    owin = dbc_windowCreate(windows, NULL);
    if (!owin.valid) { code = owin.code; goto error; }

    window = owin.window;

    dbc_renderBuilderSetAPI(&builder, DBC_RENDERAPI_VULKAN);

    osrcptr = dbc_renderBuilderCreateRenderSource(&builder, DBC_ATTACHMENT_COLOR);
    otgtptr = dbc_renderBuilderCreateTargetFromWindow(&builder, window);

    if (!osrcptr.valid) { code = osrcptr.code; goto error; }
    if (!otgtptr.valid) { code = otgtptr.code; goto error; }

    try(dbc_renderBuilderBindTargetToFramebuffer(&builder, osrcptr.pointer, otgtptr.pointer)) {
        goto error;
    }

    DBCOptRenderSystem orend = dbc_renderBuilderBuild(&builder);
    render = orend.system;

    try(dbc_cmdFetchWindowRenderSource(render, window, &src)) { goto error; }

    float vertices[] = {
        0.5f,  0.5f, 0.0f,  // top right
        0.5f, -0.5f, 0.0f,  // bottom right
        -0.5f, -0.5f, 0.0f,  // bottom left
        -0.5f,  0.5f, 0.0f   // top left 
    };

    unsigned int indices[] = {
        0, 1, 3,   // first triangle
        1, 2, 3    // second triangle
    };

    DBCCmdMeshCreate meshCreate = {
        .type = DBC_CMD_MESH_CREATE,
        .data = {
            .indexCount = arraylen(indices),
            .vertexCount = arraylen(vertices),
            .vertexData = vertices,
            .indexData = indices,
            .layout = {
                DBC_VERTEX_POS_VEC3
            }
        }
    };

    try(dbc_renderSystemSubmit(render, src, &meshCreate)) {
        goto error;
    }

    const char* v = 
"#version 450 core\n"
"//@dbc draw_type mesh\n"
"layout (location = 0) in vec3 aPos;\n"
"\n"
"layout (location = 0) uniform struct Mesh {\n"
"   mat4 mvp;"
"} mesh;\n"
"\n"
"void main()\n"
"{\n"
"   gl_Position = mesh.mvp * vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"}\0";

    const char* f = 
"#version 450 core\n"
"out vec4 FragColor;\n"
"void main() {\n"
"    FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);\n"
"}";


    DBCCmdShaderCreate shaderCreate = {
        .type = DBC_CMD_SHADER_CREATE,
        .data = {
            .stages = {
                {
                    .type = DBC_SHADER_STAGE_VERTEX,
                    .language = DBC_SHADER_LANG_GLSL,
                    .as.text = dbc_strviewFrom(v),
                },
                {
                    .type = DBC_SHADER_STAGE_FRAGMENT,
                    .language = DBC_SHADER_LANG_GLSL,
                    .as.text = dbc_strviewFrom(f),
                }
            }
        }
    };

    try(dbc_renderSystemSubmit(render, src, &shaderCreate)) {
        goto error;
    }

    DBCCmdMaterialCreate mat = {
        .type = DBC_CMD_MATERIAL_CREATE,
        .shader = shaderCreate.handleOut
    };

    try (dbc_renderSystemSubmit(render, src, &mat)) {
        goto error;
    }

    // Game loop
    Timestamp frameStart;
    Timestamp frameEnd;
    Duration targetFrameTime = 6940000; // 6.94 ms ~= 144hz

    while (running) {
        frameStart = dbc_timestamp();
        dbc_windowPoll(window);

        // Handle events
        while (dbc_windowEventsQueued(window)) {
            DBCEventHeader* header = dbc_windowEventsPeek(window);

            switch (header->type) {
                case DBC_EVENT_WINDOW_CLOSE:
                    running = false;
                    break;
                default:
                    break;
            }

            dbc_windowEventsConsume(window);
        }

        // Draw frame
        dbc_cmdFrameBegin(src);
            dbc_cmdRenderPassBegin(src, DBC_ATTACHMENT_COLOR, DBC_ATTACHMENT_COLOR);
            dbc_cmdMeshDraw(src, meshCreate.handleOut, mat.handleOut);
            dbc_cmdRenderPassEnd(src);
        dbc_cmdFrameEnd(src);

        frameEnd = dbc_timestamp();

        // Slow down if we're going too fast
        Duration frameTime = frameEnd - frameStart;
        if (frameTime < targetFrameTime) {
            dbc_sleep(targetFrameTime - frameTime);
        }
    }

error:
    dbc_renderSystemDestroy(render);
    dbc_windowDestroy(window);
    dbc_windowSystemDestroy(windows);

    return code;
}
#else

bool running = true;

DBCWindowSystem* windows = NULL;
DBCWindow* window = NULL;

DBCRenderSystem* render = NULL;
DBCRenderSource* src = NULL;

DBCResource font = DBC_INVALID_RESOURCE;

DBCResource textRingBuffer[4] = {0};
DBCArray textLines;
ssize_t textIndex = 0;

float scrollOffset = 0.0f;
float drawOffset = 0.0f;

const float scrollSpeed = 10.0f;

ErrorCode slideBuffers(int32_t amount) {
    ErrorCode code;

    if (amount < 0 && textIndex == 0) { return ERR_SUCCESS; }
    if (amount > 0 && textIndex == textLines.size - 1) { return ERR_SUCCESS; }


    textIndex += amount;

    size_t farthest = textIndex + arraylen(textRingBuffer);

    for (size_t i = textIndex; i < farthest; i++) {
        size_t ringIndex = i - textIndex;

        str** line = dbc_arrayAt(&textLines, i);

        strview view = {0};
        if (line) {
            view = dbc_strviewFrom(*line);
        }

        try(dbc_cmdSetText(src, textRingBuffer[ringIndex], view)) {
            return code;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_main(int argc, const char* const* argv) {
    ErrorCode code = ERR_SUCCESS;

    DBCOptWindowSystem owsys = {0};
    DBCOptWindow owin = {0};
    DBCRenderBuilder builder = {0};
    DBCOptPointer osrcptr = {0};
    DBCOptPointer otgtptr = {0};
    DBCOptFile f = {0};

    textLines = dbc_arrayInit(str*, NULL);

    // Set up window/renderer
    owsys = dbc_windowSystemCreate(dbc_globalAllocator(), NULL);
    if (!owsys.valid) { code = owsys.code; goto error; }

    windows = owsys.system;

    owin = dbc_windowCreate(windows, NULL);
    if (!owin.valid) { code = owin.code; goto error; }

    window = owin.window;

    dbc_renderBuilderSetAPI(&builder, DBC_RENDERAPI_VULKAN);

    osrcptr = dbc_renderBuilderCreateRenderSource(&builder, DBC_ATTACHMENT_COLOR);
    otgtptr = dbc_renderBuilderCreateTargetFromWindow(&builder, window);

    if (!osrcptr.valid) { code = osrcptr.code; goto error; }
    if (!otgtptr.valid) { code = otgtptr.code; goto error; }

    try(dbc_renderBuilderBindTargetToFramebuffer(&builder, osrcptr.pointer, otgtptr.pointer)) {
        goto error;
    }

    DBCOptRenderSystem orend = dbc_renderBuilderBuild(&builder);
    render = orend.system;

    try(dbc_cmdFetchWindowRenderSource(render, window, &src)) { goto error; }


    // Choose and create a font
    strview fonts[] = {
        dbc_static_sv("/usr/share/fonts/TTF/JetBrainsMono-Regular.ttf"),
        dbc_static_sv("/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf")
    };

    strview chosenFont = {0};

    for (size_t i = 0; i < arraylen(fonts); i++) {
        if (dbc_fileExists(fonts[i])) {
            chosenFont = fonts[i];
            break;
        }
    }

    if (dbc_strviewEmpty(chosenFont)) {
        code = ERR_NO_FONT;
        goto error;
    }

    try(dbc_cmdFontCreate(src, chosenFont, &font)) {
        goto error;
    }


    f = dbc_fileOpen(dbc_sv("data.txt"), "r", NULL);
    if (!f.valid) {
        code = f.code;
        goto error;
    }

    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());
    DBCOptNumber onum = dbc_fileReadIntoStrbuf(&f, &buf);

    if (!onum.valid) {
        code = onum.code;
        goto error;
    }

    strtoken tok = dbc_strtok(&buf, "\n");

    while (tok.data) {
        strview view = dbc_strtokToView(tok);
        str* line = dbc_strdup(dbc_globalAllocator(), view);
        try(dbc_arrayPush(&textLines, &line)) { goto error; }

        tok = dbc_strtokNext("\n", &tok);
    }

    DBC_SCRATCH_POP();
    dbc_fileClose(&f);


    // Create the gpu text buffers
    for (size_t i = 0; i < arraylen(textRingBuffer); i++) {
        try(dbc_cmdCreateText(src, &textRingBuffer[i])) {
            goto error;
        }
    }

    // Initial buffer charge
    try(slideBuffers(0)) {
        goto error;
    }


    // Game loop
    Timestamp frameStart;
    Timestamp frameEnd;
    Duration targetFrameTime = 6940000; // 6.94 ms ~= 144hz

    while (running) {
        frameStart = dbc_timestamp();
        dbc_windowPoll(window);

        // Handle events
        while (dbc_windowEventsQueued(window)) {
            DBCEventHeader* header = dbc_windowEventsPeek(window);

            switch (header->type) {
                case DBC_EVENT_WINDOW_CLOSE:
                    running = false;
                    break;
                case DBC_EVENT_MOUSE_SCROLL: {
                    DBCEventMouseScroll* scroll = (DBCEventMouseScroll*)header;
                    scrollOffset += scroll->axis.value * scrollSpeed;

                    if (scrollOffset > 50.0f) {
                        slideBuffers(-1);
                        scrollOffset -= 50.0f;
                    }
                    else if (scrollOffset < -50.0f) {
                        slideBuffers(1);
                        scrollOffset += 50.0f;
                    }
                    break;
                }

                default:
                    break;
            }

            dbc_windowEventsConsume(window);
        }

        // Draw frame
        dbc_cmdFrameBegin(src);
        dbc_cmdRenderPassBegin(src, DBC_ATTACHMENT_COLOR, DBC_ATTACHMENT_COLOR);

        drawOffset = 0.0f;

        for (size_t i = 0; i < arraylen(textRingBuffer); i++) {
            if (textRingBuffer[i].type == 0) { break; }

            DBCRenderExtLayoutMetrics metrics = {
                .type = DBC_RENDEXT_LAYOUT_METRICS,
            };

            DBCCmdDrawText cmd = {
                .type = DBC_CMD_DRAW_TEXT,
                .extension = &metrics,
                .text = textRingBuffer[i],
                .font = font,
                .pos = { 0.0f, scrollOffset + drawOffset },
                .scale = 0.5f,
                .color = DBC_COLOR_FROM_RGBA(255, 255, 255, 255)
            };

            try(dbc_renderSystemSubmit(render, src, &cmd)) {
                goto error;
            }

            drawOffset += metrics.blockHeight * cmd.scale;
        }

        dbc_cmdRenderPassEnd(src);
        dbc_cmdFrameEnd(src);
        frameEnd = dbc_timestamp();

        // Slow down if we're going too fast
        Duration frameTime = frameEnd - frameStart;
        if (frameTime < targetFrameTime) {
            dbc_sleep(targetFrameTime - frameTime);
        }
    }

error:
    // cleanup
    dbc_fileClose(&f);

    foreach(str**, linePtr, &textLines) {
        str* line = *linePtr;
        dbc_free(line->allocator, line);
    }

    dbc_arrayDeinit(&textLines);

    dbc_renderSystemDestroy(render);
    dbc_windowDestroy(window);
    dbc_windowSystemDestroy(windows);

    return code;
}
#endif
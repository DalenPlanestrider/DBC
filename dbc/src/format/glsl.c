#include "dbc/format/glsl.h"
#include "dbc/core/core.h"
#include "dbc/core/string.h"
#include "dbc/core/log.h"
#include "dbc/system/file.h"
#include "dbc/system/os.h"
#include "dbc/math/math.h"

#include "dbc/platform/linux/lib/shaderc.h"
#include "dbc/platform/linux/lib/glslang.h"


bool dbc_glslToSPIRVCompilerAvailable() {
    #if DBC_LIBRARY_SHADERC_STATIC
    return true; // statically linked in
    #endif

    #if DBC_DBC_LIBRARY_GLSLANG_STATIC
    return true;
    #endif

    static bool checked = false;
    static bool present = false;

    if (checked) { return present; }

    strbuf path = dbc_strbufStack(4096);

    #if DBC_LIBRARY_SHADERC_PRESENT
    if (dbc_libIsAvailableShaderc()) {
        checked = true;
        present = true;
        return true;        
    }
    #endif

    #if DBC_LIBRARY_GLSLANG_PRESENT
    if (dbc_libIsAvailableGLSLang()) {
        checked = true;
        present = true;
        return true;
    }
    #endif

    if (dbc_executableLocate("glslangValidator", &path) == ERR_SUCCESS) {
        checked = true;
        present = true;
        return true;
    }

    checked = true;
    present = false;
    return false;
}

static DBCOptSPIRVResult __dbc_glslangCompileCLI(strview source, GLSLStageType stageType, GLSLContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    const char* stage = NULL;

    switch(stageType) {
        case DBC_GLSL_STAGE_VERTEX: stage = "vert"; break;
        case DBC_GLSL_STAGE_FRAGMENT: stage = "frag"; break;
        case DBC_GLSL_STAGE_COMPUTE: stage = "comp"; break;
        case DBC_GLSL_STAGE_GEOMETRY: stage = "geom"; break;
        case DBC_GLSL_STAGE_TESS_CONTROL: stage = "tesc"; break;
        case DBC_GLSL_STAGE_TESS_EVAL: stage = "tese"; break;
        default:
            return (DBCOptSPIRVResult){
                .code = ERR_ILLEGAL_PARAMS
            };
    }

    ErrorCode code;
    strbuf glslpath = dbc_strbufStack(2048);
    strbuf spirvpath = dbc_strbufStack(2048);

    if ((code = dbc_specialfileTempFile(&glslpath))) {
        DBC_ERROR("Failed to generate temp file path to store the GLSL");
        return (DBCOptSPIRVResult){
            .code = code
        };
    }

    if ((code = dbc_strbufAppendChar(&glslpath, '.'))) {
        return (DBCOptSPIRVResult){
            .code = code
        };
    }

    if ((code = dbc_strbufAppendCstr(&glslpath, stage))) {
        return (DBCOptSPIRVResult){
            .code = code
        };
    }

    if ((code = dbc_specialfileTempFile(&spirvpath))) {
        DBC_ERROR("Failed to generate temp file path to store the SPIRV");
        return (DBCOptSPIRVResult){
            .code = code
        };
    }

    DBCOptFile f;
    defer(f = dbc_fileOpen(dbc_strviewFrom(&glslpath), "wc", NULL), dbc_fileClose(&f)) {
        DBCOptNumber osize;

        if (!(osize = dbc_fileWrite(&f, source.data, source.len)).valid) {
            DBC_ERROR("Failed to write glsl: {code}", osize.code);
        }
    }

    const char* argv[] = { "-e", "main", "-V", "-o", spirvpath.data, glslpath.data, NULL};

    DBCOptProc proc = dbc_processSpawn("glslangValidator", argv, NULL);

    if (!proc.valid) {
        return (DBCOptSPIRVResult){
            .code = proc.code
        };
    }

    int retcode = 0;
    if ((retcode = dbc_processReturnCode(&proc))) {
        DBC_ERROR("Failed to execute glslang with code: {int}", retcode);
        DBC_ERROR("|- glslangValidator {char*} {char*} {char*} {char*} {char*} {char*}", argv[0], argv[1], argv[2], argv[3], argv[4], argv[5]);

        strbuf errbuf = dbc_strbufInit(NULL);
        if (errbuf.allocator) {
            DBCOptNumber read;
            char chunk[512];

            do {
                read = dbc_streamRead(&proc, chunk, sizeof(chunk) - 1);
                if (read.valid) {
                    chunk[read.val.size] = '\0';

                    if (dbc_strbufAppendCstr(&errbuf, chunk)) {
                        break;
                    }
                }
            } while(dbc_streamValidRead(read));
        }

        DBC_ERROR("Error log: \n\n{strbuf*}", &errbuf);

        dbc_strbufDeinit(&errbuf);
        dbc_processClose(&proc);
        return (DBCOptSPIRVResult){
            .code = ERR_LIBRARY_CALL_FAIL
        };
    }

    dbc_processClose(&proc);

    if (!dbc_fileExists(dbc_strviewFrom(&spirvpath))) {
        return (DBCOptSPIRVResult){
            .code = ERR_FILE_NOT_FOUND
        };
    }

    size_t bytes = dbc_fileSize(dbc_strviewFrom(&spirvpath));

    DBCOptSPIRVResult res = {0};
    res.valid = true;
    res.value.allocator = a;
    res.value.spirvLen = bytes;

    if (!(res.value.spirv = dbc_alloc(a, bytes))) {
        return (DBCOptSPIRVResult){
            .code = ERR_ALLOC_FAIL
        };
    }

    defer(f = dbc_fileOpen(dbc_strviewFrom(&spirvpath), "r", NULL), dbc_fileClose(&f)) {
        dbc_fileRead(&f, res.value.spirv, bytes);
    }

    return res;
}

#if DBC_LIBRARY_GLSLANG_PRESENT
#include <glslang/Include/glslang_c_interface.h>

static DBCOptSPIRVResult __dbc_glslangCompile(strview source, GLSLStageType stageType, GLSLContext* nullable ctx) {
    ErrorCode code;

    if (!dbc_libIsLoadedGLSLang()) {
        if ((code = dbc_libLoadGLSLang())) {
            return __dbc_glslangCompileCLI(source, stageType, ctx);
        }
    }


    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    glslang_stage_t stage;

    switch(stageType) {
        case DBC_GLSL_STAGE_VERTEX: stage = GLSLANG_STAGE_VERTEX; break;
        case DBC_GLSL_STAGE_FRAGMENT: stage = GLSLANG_STAGE_FRAGMENT; break;
        case DBC_GLSL_STAGE_COMPUTE: stage = GLSLANG_STAGE_COMPUTE; break;
        case DBC_GLSL_STAGE_GEOMETRY: stage = GLSLANG_STAGE_GEOMETRY; break;
        case DBC_GLSL_STAGE_TESS_CONTROL: stage = GLSLANG_STAGE_TESSCONTROL; break;
        case DBC_GLSL_STAGE_TESS_EVAL: stage = GLSLANG_STAGE_TESSEVALUATION; break;
        default:
            return (DBCOptSPIRVResult){
                .code = ERR_ILLEGAL_PARAMS
            };
    }


    const glslang_input_t input = {
        .language = GLSLANG_SOURCE_GLSL,
        .stage = stage,
        .client = GLSLANG_CLIENT_VULKAN,
        .client_version = GLSLANG_TARGET_VULKAN_1_3,
        .target_language = GLSLANG_TARGET_SPV,
        .target_language_version = GLSLANG_TARGET_SPV_1_5,
        .code = source.data,
        .default_version = 100,
        .default_profile = GLSLANG_NO_PROFILE,
        .force_default_version_and_profile = false,
        .forward_compatible = false,
        .messages = GLSLANG_MSG_DEFAULT_BIT,
        //.resource = glslang_default_resouce()
    };

    glslang_shader_t* shader = glslang_shader_create(&input);

    if (!glslang_shader_preprocess(shader, &input)) {
        DBC_ERROR("Failed to compile shader stage");
        DBC_ERROR("{char*}", glslang_shader_get_info_log(shader));
        glslang_shader_delete(shader);
        return (DBCOptSPIRVResult){ .code = ERR_PARSE_FAIL };
    }

    if (!glslang_shader_parse(shader, &input)) {
        DBC_ERROR("Failed to compile shader stage");
        DBC_ERROR("{char*}", glslang_shader_get_info_log(shader));
        glslang_shader_delete(shader);
        return (DBCOptSPIRVResult){ .code = ERR_PARSE_FAIL };
    }

    glslang_program_t* program = glslang_program_create();
    glslang_program_add_shader(program, shader);


    if (!glslang_program_link(program, GLSLANG_MSG_SPV_RULES_BIT | GLSLANG_MSG_VULKAN_RULES_BIT)) {
        DBC_ERROR("Failed to compile shader stage");
        DBC_ERROR("{char*}", glslang_shader_get_info_log(shader));
        glslang_program_delete(program);
        glslang_shader_delete(shader);
        return (DBCOptSPIRVResult){ .code = ERR_PARSE_FAIL };
    }

    glslang_program_SPIRV_generate(program, stage);

    size_t spirvLen = glslang_program_SPIRV_get_size(program) * sizeof(uint32_t);

    uint8_t* data = dbc_alloc(a, spirvLen);
    if (!data) {
        glslang_program_delete(program);
        glslang_shader_delete(shader);
        return (DBCOptSPIRVResult){ .code = ERR_ALLOC_FAIL };
    }

    glslang_program_SPIRV_get(program, (uint32_t*)data);


    glslang_program_delete(program);
    glslang_shader_delete(shader);

    return (DBCOptSPIRVResult){
        .valid = true,
        .value = {
            .allocator = a,
            .spirvLen = spirvLen
        }
    };
}

#endif



#if DBC_LIBRARY_SHADERC_PRESENT

DBCOptSPIRVResult dbc_shadercCompile(strview source, GLSLStageType stageType, GLSLContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    ErrorCode code = ERR_SUCCESS;
    uint32_t* spirv = NULL;
    size_t spirvLen = 0;

    if (!dbc_libIsLoadedShaderc()) {
        if ((code = dbc_libLoadShaderc())) {
            return (DBCOptSPIRVResult){ .code = code };
        }
    }

    shaderc_shader_kind shaderkind;

    switch(stageType) {
        case DBC_GLSL_STAGE_VERTEX: shaderkind = shaderc_vertex_shader; break;
        case DBC_GLSL_STAGE_FRAGMENT: shaderkind = shaderc_fragment_shader; break;
        case DBC_GLSL_STAGE_COMPUTE: shaderkind = shaderc_compute_shader; break;
        case DBC_GLSL_STAGE_GEOMETRY: shaderkind = shaderc_geometry_shader; break;
        case DBC_GLSL_STAGE_TESS_CONTROL: shaderkind = shaderc_tess_control_shader; break;
        case DBC_GLSL_STAGE_TESS_EVAL: shaderkind = shaderc_tess_evaluation_shader; break;
        default:
            return (DBCOptSPIRVResult){ .code = ERR_ILLEGAL_PARAMS };
            
    }

    shaderc_compiler_t compiler = shaderc_compiler_initialize();
    shaderc_compile_options_t options = shaderc_compile_options_initialize();

    //shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);

    strview name = ctx && ctx->fileName.len > 0 ? ctx->fileName : dbc_strviewFromC("shader.glsl");

    if (ctx) {
        for(size_t i = 0; i < ctx->defineCount; i++) {
            GLSLDefine* def = &ctx->defines[i];
            shaderc_compile_options_add_macro_definition(options, def->name.data, def->name.len, def->body.data, def->body.len);
        }
    }

    shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler, 
        source.data, 
        source.len, 
        shaderkind, 
        name.data, 
        "main",
        options
    );

    if (shaderc_result_get_compilation_status(result) == shaderc_compilation_status_success) {
        const char* temp = shaderc_result_get_bytes(result);
        spirvLen = shaderc_result_get_length(result);

        spirv = dbc_alloc(a, spirvLen);
        if (!spirv) {
            code = ERR_ALLOC_FAIL;
        }
        else {
            memcpy(spirv, temp, spirvLen);
        }
    }
    else {
        const char* error = shaderc_result_get_error_message(result);
        DBC_ERROR("Failed to compile shader: \n\n{char*}", error);
        code = ERR_COMPILATION_FAILED;
    }
    
    shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);

    return (DBCOptSPIRVResult){
        .valid = code == ERR_SUCCESS,
        .code = code,
        .value = {
            .allocator = spirv ? a : NULL,
            .spirv = spirv,
            .spirvLen = spirv ? spirvLen : 0 
        }
    };
}

#endif


DBCOptSPIRVResult dbc_glslCompileToSPIRV(strview source, GLSLStageType stageType, GLSLContext* nullable ctx) {
    #if DBC_LIBRARY_SHADERC_PRESENT
    return dbc_shadercCompile(source, stageType, ctx);
    #endif

    #if DBC_LIBRARY_GLSLANG_PRESENT
    return __dbc_glslangCompile(source, stageType, ctx);
    #endif

    return (DBCOptSPIRVResult){ .code = ERR_COMPILED_WITHOUT_SUPPORT };
}

void dbc_spirvResultDeinit(SPIRVResult* spirvResult) {
    if (!spirvResult) { return; }

    if (spirvResult->allocator) {
        dbc_free(spirvResult->allocator, spirvResult->spirv);
    }
    
    memset(spirvResult, 0, sizeof(*spirvResult));
}





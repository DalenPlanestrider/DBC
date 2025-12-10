#ifndef DBC_LIB_GLSLANG_H
#define DBC_LIB_GLSLANG_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_GLSLANG_PRESENT
//block 0
#include <glslang/Include/glslang_c_interface.h>

#if !DBC_LIBRARY_GLSLANG_STATIC
typedef glslang_shader_t* (*PFN_glslang_shader_create)(const glslang_input_t* input);
typedef int (*PFN_glslang_shader_preprocess)(glslang_shader_t* shader, const glslang_input_t* input);
typedef const char* (*PFN_glslang_shader_get_info_log)(glslang_shader_t* shader);
typedef void (*PFN_glslang_shader_delete)(glslang_shader_t* shader);
typedef glslang_program_t* (*PFN_glslang_program_create)();
typedef void (*PFN_glslang_program_add_shader)(glslang_program_t* program, glslang_shader_t* shader);
typedef int (*PFN_glslang_program_link)(glslang_program_t* program, int messages);
typedef void (*PFN_glslang_program_delete)(glslang_program_t* program);
typedef void (*PFN_glslang_program_SPIRV_generate)(glslang_program_t* program, glslang_stage_t stage);
typedef size_t (*PFN_glslang_program_SPIRV_get_size)(glslang_program_t* program);
typedef void (*PFN_glslang_program_SPIRV_get)(glslang_program_t* program, unsigned int* dataOut);
typedef int (*PFN_glslang_shader_parse)(glslang_shader_t* shader, const glslang_input_t* input);

extern PFN_glslang_shader_create __dbc_glslang_shader_create;
extern PFN_glslang_shader_preprocess __dbc_glslang_shader_preprocess;
extern PFN_glslang_shader_get_info_log __dbc_glslang_shader_get_info_log;
extern PFN_glslang_shader_delete __dbc_glslang_shader_delete;
extern PFN_glslang_program_create __dbc_glslang_program_create;
extern PFN_glslang_program_add_shader __dbc_glslang_program_add_shader;
extern PFN_glslang_program_link __dbc_glslang_program_link;
extern PFN_glslang_program_delete __dbc_glslang_program_delete;
extern PFN_glslang_program_SPIRV_generate __dbc_glslang_program_SPIRV_generate;
extern PFN_glslang_program_SPIRV_get_size __dbc_glslang_program_SPIRV_get_size;
extern PFN_glslang_program_SPIRV_get __dbc_glslang_program_SPIRV_get;
extern PFN_glslang_shader_parse __dbc_glslang_shader_parse;

#define glslang_shader_create(input) __dbc_glslang_shader_create(input)
#define glslang_shader_preprocess(shader, input) __dbc_glslang_shader_preprocess(shader, input)
#define glslang_shader_get_info_log(shader) __dbc_glslang_shader_get_info_log(shader)
#define glslang_shader_delete(shader) __dbc_glslang_shader_delete(shader)
#define glslang_program_create() __dbc_glslang_program_create()
#define glslang_program_add_shader(program, shader) __dbc_glslang_program_add_shader(program, shader)
#define glslang_program_link(program, messages) __dbc_glslang_program_link(program, messages)
#define glslang_program_delete(program) __dbc_glslang_program_delete(program)
#define glslang_program_SPIRV_generate(program, stage) __dbc_glslang_program_SPIRV_generate(program, stage)
#define glslang_program_SPIRV_get_size(program) __dbc_glslang_program_SPIRV_get_size(program)
#define glslang_program_SPIRV_get(program, dataOut) __dbc_glslang_program_SPIRV_get(program, dataOut)
#define glslang_shader_parse(shader, input) __dbc_glslang_shader_parse(shader, input)

#endif //DBC_LIBRARY_GLSLANG_STATIC
//end block 0

#endif //DBC_LIBRARY_GLSLANG_PRESENT

ErrorCode dbc_libLoadGLSLang(void);
void dbc_libUnloadGLSLang(void);
bool dbc_libIsLoadedGLSLang(void);
bool dbc_libIsAvailableGLSLang(void);
DBCLibrary* dbc_libGetRawGLSLang(void);

#endif //DBC_LIBRARY_GLSLANG_H
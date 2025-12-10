#ifndef DBC_LIB_SHADERC_H
#define DBC_LIB_SHADERC_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_SHADERC_PRESENT
//block 0
#include <shaderc/shaderc.h>

#if !DBC_LIBRARY_SHADERC_STATIC
typedef shaderc_compiler_t (*PFN_shaderc_compiler_initialize)();
typedef shaderc_compile_options_t (*PFN_shaderc_compile_options_initialize)();
typedef void (*PFN_shaderc_compile_options_add_macro_definition)(shaderc_compile_options_t options, const char* name, size_t name_length, const char* value, size_t value_length);
typedef shaderc_compilation_result_t (*PFN_shaderc_compile_into_spv)(const shaderc_compiler_t compiler, const char* source_text, size_t source_text_size, shaderc_shader_kind shader_kind, const char* input_file_name, const char* entry_point_name, const shaderc_compile_options_t additional_options);
typedef shaderc_compilation_status (*PFN_shaderc_result_get_compilation_status)(const shaderc_compilation_result_t result);
typedef const char* (*PFN_shaderc_result_get_bytes)(const shaderc_compilation_result_t result);
typedef size_t (*PFN_shaderc_result_get_length)(const shaderc_compilation_result_t result);
typedef void (*PFN_shaderc_result_release)(shaderc_compilation_result_t result);
typedef void (*PFN_shaderc_compile_options_release)(shaderc_compile_options_t options);
typedef void (*PFN_shaderc_compiler_release)(shaderc_compiler_t compiler);
typedef const char* (*PFN_shaderc_result_get_error_message)(const shaderc_compilation_result_t result);

extern PFN_shaderc_compiler_initialize __dbc_shaderc_compiler_initialize;
extern PFN_shaderc_compile_options_initialize __dbc_shaderc_compile_options_initialize;
extern PFN_shaderc_compile_options_add_macro_definition __dbc_shaderc_compile_options_add_macro_definition;
extern PFN_shaderc_compile_into_spv __dbc_shaderc_compile_into_spv;
extern PFN_shaderc_result_get_compilation_status __dbc_shaderc_result_get_compilation_status;
extern PFN_shaderc_result_get_bytes __dbc_shaderc_result_get_bytes;
extern PFN_shaderc_result_get_length __dbc_shaderc_result_get_length;
extern PFN_shaderc_result_release __dbc_shaderc_result_release;
extern PFN_shaderc_compile_options_release __dbc_shaderc_compile_options_release;
extern PFN_shaderc_compiler_release __dbc_shaderc_compiler_release;
extern PFN_shaderc_result_get_error_message __dbc_shaderc_result_get_error_message;

#define shaderc_compiler_initialize() __dbc_shaderc_compiler_initialize()
#define shaderc_compile_options_initialize() __dbc_shaderc_compile_options_initialize()
#define shaderc_compile_options_add_macro_definition(options, name, name_length, value, value_length) __dbc_shaderc_compile_options_add_macro_definition(options, name, name_length, value, value_length)
#define shaderc_compile_into_spv(compiler, source_text, source_text_size, shader_kind, input_file_name, entry_point_name, additional_options) __dbc_shaderc_compile_into_spv(compiler, source_text, source_text_size, shader_kind, input_file_name, entry_point_name, additional_options)
#define shaderc_result_get_compilation_status(result) __dbc_shaderc_result_get_compilation_status(result)
#define shaderc_result_get_bytes(result) __dbc_shaderc_result_get_bytes(result)
#define shaderc_result_get_length(result) __dbc_shaderc_result_get_length(result)
#define shaderc_result_release(result) __dbc_shaderc_result_release(result)
#define shaderc_compile_options_release(options) __dbc_shaderc_compile_options_release(options)
#define shaderc_compiler_release(compiler) __dbc_shaderc_compiler_release(compiler)
#define shaderc_result_get_error_message(result) __dbc_shaderc_result_get_error_message(result)

#endif //DBC_LIBRARY_SHADERC_STATIC
//end block 0

#endif //DBC_LIBRARY_SHADERC_PRESENT

ErrorCode dbc_libLoadShaderc(void);
void dbc_libUnloadShaderc(void);
bool dbc_libIsLoadedShaderc(void);
bool dbc_libIsAvailableShaderc(void);
DBCLibrary* dbc_libGetRawShaderc(void);

#endif //DBC_LIBRARY_SHADERC_H
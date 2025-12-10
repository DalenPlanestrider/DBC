#ifndef DBC_VKLOG_H
#define DBC_VKLOG_H

#include "dbc/render/vulkan/vkcore.h"
#include "dbc/core/log.h"


ErrorCode dbc_vkErrToDBCErr(VkResult result);
void dbc_vkErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod);

#ifdef DBC_LIBRARY_SPIRV_REFLECT_PRESENT
#include <spirv_reflect.h>

ErrorCode dbc_spvErrToDBCErr(SpvReflectResult result);
void dbc_spvErrPrint(DBCPrintBuffer* buffer, va_list* args, const char* mod);
#endif

#endif //DBC_VKLOG_H

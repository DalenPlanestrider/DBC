#ifndef DBC_GLSL_H
#define DBC_GLSL_H

#include "dbc/core/core.h"
#include "dbc/core/allocator.h"
#include "dbc/core/string.h"

CPPGUARD

bool dbc_glslToSPIRVCompilerAvailable();

typedef struct GLSLDefine {
    strview name;
    strview body;
} GLSLDefine;

typedef struct GLSLContext {
    DBCAllocator* allocator;
    strview fileName;       // Optional, for error info. defaults to shader.glsl
    GLSLDefine* defines;
    size_t defineCount;
} GLSLContext;

typedef struct SPIRVResult {
    DBCAllocator* allocator;
    uint32_t* spirv;
    size_t spirvLen;
} SPIRVResult;

typedef struct DBCOptSPIRVResult {
    bool valid;
    ErrorCode code;
    size_t errLoc;
    SPIRVResult value;
} DBCOptSPIRVResult;

typedef enum GLSLStageType {
    DBC_GLSL_STAGE_NONE,
    DBC_GLSL_STAGE_VERTEX,
    DBC_GLSL_STAGE_FRAGMENT,
    DBC_GLSL_STAGE_GEOMETRY,
    DBC_GLSL_STAGE_TESS_CONTROL,
    DBC_GLSL_STAGE_TESS_EVAL,
    DBC_GLSL_STAGE_COMPUTE,
} GLSLStageType;

DBCOptSPIRVResult dbc_glslCompileToSPIRV(strview source, GLSLStageType stageType, GLSLContext* nullable ctx);
void dbc_spirvResultDeinit(SPIRVResult* spirvResult);

CPPEND

#endif //DBC_GLSL_H
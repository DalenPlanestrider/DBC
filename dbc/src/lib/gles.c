#include "dbc/lib/gles.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_GLES_STATIC

ErrorCode dbc_libLoadGLES(DBCLoaderFunc nullable loadfunc) { return ERR_SUCCESS; }
void dbc_libUnloadGLES(void) { /* NO OP */ }
bool dbc_libIsLoadedGLES(void) { return true; }
bool dbc_libIsAvailableGLES(void) { return true; }

#elif DBC_LIBRARY_GLES_PRESENT

static DBCLibrary libGLES;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libGLES, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_glVertexAttribI4uiv __dbc_gles_glVertexAttribI4uiv = NULL;
PFN_glIsEnabled __dbc_gles_glIsEnabled = NULL;
PFN_glPrimitiveBoundingBox __dbc_gles_glPrimitiveBoundingBox = NULL;
PFN_glProgramUniform4uiv __dbc_gles_glProgramUniform4uiv = NULL;
PFN_glTexParameterIuiv __dbc_gles_glTexParameterIuiv = NULL;
PFN_glSampleMaski __dbc_gles_glSampleMaski = NULL;
PFN_glDrawElementsBaseVertex __dbc_gles_glDrawElementsBaseVertex = NULL;
PFN_glCreateShader __dbc_gles_glCreateShader = NULL;
PFN_glUniform4iv __dbc_gles_glUniform4iv = NULL;
PFN_glStencilOp __dbc_gles_glStencilOp = NULL;
PFN_glRenderbufferStorage __dbc_gles_glRenderbufferStorage = NULL;
PFN_glTexStorage2DMultisample __dbc_gles_glTexStorage2DMultisample = NULL;
PFN_glGetMultisamplefv __dbc_gles_glGetMultisamplefv = NULL;
PFN_glDeleteProgram __dbc_gles_glDeleteProgram = NULL;
PFN_glBindVertexBuffer __dbc_gles_glBindVertexBuffer = NULL;
PFN_glColorMask __dbc_gles_glColorMask = NULL;
PFN_glGenRenderbuffers __dbc_gles_glGenRenderbuffers = NULL;
PFN_glMapBufferRange __dbc_gles_glMapBufferRange = NULL;
PFN_glUniformMatrix4x3fv __dbc_gles_glUniformMatrix4x3fv = NULL;
PFN_glGetActiveAttrib __dbc_gles_glGetActiveAttrib = NULL;
PFN_glStencilOpSeparate __dbc_gles_glStencilOpSeparate = NULL;
PFN_glIsEnabledi __dbc_gles_glIsEnabledi = NULL;
PFN_glGenBuffers __dbc_gles_glGenBuffers = NULL;
PFN_glDeleteProgramPipelines __dbc_gles_glDeleteProgramPipelines = NULL;
PFN_glSamplerParameterIiv __dbc_gles_glSamplerParameterIiv = NULL;
PFN_glPolygonOffset __dbc_gles_glPolygonOffset = NULL;
PFN_glCreateShaderProgramv __dbc_gles_glCreateShaderProgramv = NULL;
PFN_glGetIntegeri_v __dbc_gles_glGetIntegeri_v = NULL;
PFN_glUniform4ui __dbc_gles_glUniform4ui = NULL;
PFN_glGetActiveUniformsiv __dbc_gles_glGetActiveUniformsiv = NULL;
PFN_glGetRenderbufferParameteriv __dbc_gles_glGetRenderbufferParameteriv = NULL;
PFN_glEndQuery __dbc_gles_glEndQuery = NULL;
PFN_glTexStorage3D __dbc_gles_glTexStorage3D = NULL;
PFN_glGetVertexAttribPointerv __dbc_gles_glGetVertexAttribPointerv = NULL;
PFN_glVertexAttribIFormat __dbc_gles_glVertexAttribIFormat = NULL;
PFN_glTexParameterf __dbc_gles_glTexParameterf = NULL;
PFN_glBlendBarrier __dbc_gles_glBlendBarrier = NULL;
PFN_glGetFramebufferAttachmentParameteriv __dbc_gles_glGetFramebufferAttachmentParameteriv = NULL;
PFN_glRenderbufferStorageMultisample __dbc_gles_glRenderbufferStorageMultisample = NULL;
PFN_glEnable __dbc_gles_glEnable = NULL;
PFN_glGenSamplers __dbc_gles_glGenSamplers = NULL;
PFN_glProgramUniform2iv __dbc_gles_glProgramUniform2iv = NULL;
PFN_glGetnUniformiv __dbc_gles_glGetnUniformiv = NULL;
PFN_glUniform4f __dbc_gles_glUniform4f = NULL;
PFN_glTexParameterfv __dbc_gles_glTexParameterfv = NULL;
PFN_glBlendColor __dbc_gles_glBlendColor = NULL;
PFN_glUniformMatrix2fv __dbc_gles_glUniformMatrix2fv = NULL;
PFN_glColorMaski __dbc_gles_glColorMaski = NULL;
PFN_glInvalidateFramebuffer __dbc_gles_glInvalidateFramebuffer = NULL;
PFN_glProgramUniform4iv __dbc_gles_glProgramUniform4iv = NULL;
PFN_glClearStencil __dbc_gles_glClearStencil = NULL;
PFN_glFenceSync __dbc_gles_glFenceSync = NULL;
PFN_glDrawElementsIndirect __dbc_gles_glDrawElementsIndirect = NULL;
PFN_glDeleteQueries __dbc_gles_glDeleteQueries = NULL;
PFN_glProgramUniformMatrix3x2fv __dbc_gles_glProgramUniformMatrix3x2fv = NULL;
PFN_glSamplerParameterIuiv __dbc_gles_glSamplerParameterIuiv = NULL;
PFN_glTexParameteri __dbc_gles_glTexParameteri = NULL;
PFN_glVertexAttribIPointer __dbc_gles_glVertexAttribIPointer = NULL;
PFN_glDebugMessageInsert __dbc_gles_glDebugMessageInsert = NULL;
PFN_glGenFramebuffers __dbc_gles_glGenFramebuffers = NULL;
PFN_glEndTransformFeedback __dbc_gles_glEndTransformFeedback = NULL;
PFN_glDrawElementsInstanced __dbc_gles_glDrawElementsInstanced = NULL;
PFN_glGetUniformBlockIndex __dbc_gles_glGetUniformBlockIndex = NULL;
PFN_glGetIntegerv __dbc_gles_glGetIntegerv = NULL;
PFN_glIsFramebuffer __dbc_gles_glIsFramebuffer = NULL;
PFN_glTexStorage3DMultisample __dbc_gles_glTexStorage3DMultisample = NULL;
PFN_glTexParameteriv __dbc_gles_glTexParameteriv = NULL;
PFN_glProgramUniform2ui __dbc_gles_glProgramUniform2ui = NULL;
PFN_glGetSamplerParameterIiv __dbc_gles_glGetSamplerParameterIiv = NULL;
PFN_glGenTextures __dbc_gles_glGenTextures = NULL;
PFN_glCopyBufferSubData __dbc_gles_glCopyBufferSubData = NULL;
PFN_glFramebufferParameteri __dbc_gles_glFramebufferParameteri = NULL;
PFN_glVertexAttribBinding __dbc_gles_glVertexAttribBinding = NULL;
PFN_glCopyImageSubData __dbc_gles_glCopyImageSubData = NULL;
PFN_glUnmapBuffer __dbc_gles_glUnmapBuffer = NULL;
PFN_glProgramUniform4ui __dbc_gles_glProgramUniform4ui = NULL;
PFN_glUniform4fv __dbc_gles_glUniform4fv = NULL;
PFN_glVertexAttribDivisor __dbc_gles_glVertexAttribDivisor = NULL;
PFN_glBindFramebuffer __dbc_gles_glBindFramebuffer = NULL;
PFN_glReadBuffer __dbc_gles_glReadBuffer = NULL;
PFN_glGetUniformIndices __dbc_gles_glGetUniformIndices = NULL;
PFN_glFinish __dbc_gles_glFinish = NULL;
PFN_glUniformMatrix2x3fv __dbc_gles_glUniformMatrix2x3fv = NULL;
PFN_glBlendEquation __dbc_gles_glBlendEquation = NULL;
PFN_glGenTransformFeedbacks __dbc_gles_glGenTransformFeedbacks = NULL;
PFN_glDeleteRenderbuffers __dbc_gles_glDeleteRenderbuffers = NULL;
PFN_glVertexAttrib3f __dbc_gles_glVertexAttrib3f = NULL;
PFN_glSamplerParameterf __dbc_gles_glSamplerParameterf = NULL;
PFN_glGetProgramPipelineInfoLog __dbc_gles_glGetProgramPipelineInfoLog = NULL;
PFN_glInvalidateSubFramebuffer __dbc_gles_glInvalidateSubFramebuffer = NULL;
PFN_glPopDebugGroup __dbc_gles_glPopDebugGroup = NULL;
PFN_glObjectLabel __dbc_gles_glObjectLabel = NULL;
PFN_glCullFace __dbc_gles_glCullFace = NULL;
PFN_glGetUniformLocation __dbc_gles_glGetUniformLocation = NULL;
PFN_glUniform4i __dbc_gles_glUniform4i = NULL;
PFN_glFramebufferRenderbuffer __dbc_gles_glFramebufferRenderbuffer = NULL;
PFN_glGetAttachedShaders __dbc_gles_glGetAttachedShaders = NULL;
PFN_glSamplerParameterfv __dbc_gles_glSamplerParameterfv = NULL;
PFN_glCopyTexImage2D __dbc_gles_glCopyTexImage2D = NULL;
PFN_glGetVertexAttribfv __dbc_gles_glGetVertexAttribfv = NULL;
PFN_glGetFloatv __dbc_gles_glGetFloatv = NULL;
PFN_glGetFramebufferParameteriv __dbc_gles_glGetFramebufferParameteriv = NULL;
PFN_glValidateProgram __dbc_gles_glValidateProgram = NULL;
PFN_glGenVertexArrays __dbc_gles_glGenVertexArrays = NULL;
PFN_glGetSamplerParameterIuiv __dbc_gles_glGetSamplerParameterIuiv = NULL;
PFN_glReadPixels __dbc_gles_glReadPixels = NULL;
PFN_glGetVertexAttribIiv __dbc_gles_glGetVertexAttribIiv = NULL;
PFN_glBindImageTexture __dbc_gles_glBindImageTexture = NULL;
PFN_glGetInternalformativ __dbc_gles_glGetInternalformativ = NULL;
PFN_glGetnUniformuiv __dbc_gles_glGetnUniformuiv = NULL;
PFN_glUniform4uiv __dbc_gles_glUniform4uiv = NULL;
PFN_glSamplerParameteri __dbc_gles_glSamplerParameteri = NULL;
PFN_glGetAttribLocation __dbc_gles_glGetAttribLocation = NULL;
PFN_glGetActiveUniform __dbc_gles_glGetActiveUniform = NULL;
PFN_glBlendEquationSeparate __dbc_gles_glBlendEquationSeparate = NULL;
PFN_glFlush __dbc_gles_glFlush = NULL;
PFN_glDeleteSamplers __dbc_gles_glDeleteSamplers = NULL;
PFN_glValidateProgramPipeline __dbc_gles_glValidateProgramPipeline = NULL;
PFN_glGetProgramPipelineiv __dbc_gles_glGetProgramPipelineiv = NULL;
PFN_glFlushMappedBufferRange __dbc_gles_glFlushMappedBufferRange = NULL;
PFN_glObjectPtrLabel __dbc_gles_glObjectPtrLabel = NULL;
PFN_glSamplerParameteriv __dbc_gles_glSamplerParameteriv = NULL;
PFN_glCreateProgram __dbc_gles_glCreateProgram = NULL;
PFN_glProgramUniformMatrix3x4fv __dbc_gles_glProgramUniformMatrix3x4fv = NULL;
PFN_glEnableVertexAttribArray __dbc_gles_glEnableVertexAttribArray = NULL;
PFN_glGenProgramPipelines __dbc_gles_glGenProgramPipelines = NULL;
PFN_glVertexAttribFormat __dbc_gles_glVertexAttribFormat = NULL;
PFN_glPatchParameteri __dbc_gles_glPatchParameteri = NULL;
PFN_glUniformMatrix2x4fv __dbc_gles_glUniformMatrix2x4fv = NULL;
PFN_glVertexAttrib4f __dbc_gles_glVertexAttrib4f = NULL;
PFN_glGetVertexAttribIuiv __dbc_gles_glGetVertexAttribIuiv = NULL;
PFN_glDebugMessageCallback __dbc_gles_glDebugMessageCallback = NULL;
PFN_glReadnPixels __dbc_gles_glReadnPixels = NULL;
PFN_glUniformBlockBinding __dbc_gles_glUniformBlockBinding = NULL;
PFN_glDeleteShader __dbc_gles_glDeleteShader = NULL;
PFN_glVertexAttrib3fv __dbc_gles_glVertexAttrib3fv = NULL;
PFN_glFramebufferTextureLayer __dbc_gles_glFramebufferTextureLayer = NULL;
PFN_glGetGraphicsResetStatus __dbc_gles_glGetGraphicsResetStatus = NULL;
PFN_glGetFragDataLocation __dbc_gles_glGetFragDataLocation = NULL;
PFN_glGetQueryObjectuiv __dbc_gles_glGetQueryObjectuiv = NULL;
PFN_glGenerateMipmap __dbc_gles_glGenerateMipmap = NULL;
PFN_glEnablei __dbc_gles_glEnablei = NULL;
PFN_glGetVertexAttribiv __dbc_gles_glGetVertexAttribiv = NULL;
PFN_glProgramUniformMatrix2fv __dbc_gles_glProgramUniformMatrix2fv = NULL;
PFN_glUseProgram __dbc_gles_glUseProgram = NULL;
PFN_glGetProgramResourceIndex __dbc_gles_glGetProgramResourceIndex = NULL;
PFN_glGetSamplerParameterfv __dbc_gles_glGetSamplerParameterfv = NULL;
PFN_glProgramUniform1f __dbc_gles_glProgramUniform1f = NULL;
PFN_glGetBooleani_v __dbc_gles_glGetBooleani_v = NULL;
PFN_glTexParameterIiv __dbc_gles_glTexParameterIiv = NULL;
PFN_glViewport __dbc_gles_glViewport = NULL;
PFN_glGetUniformfv __dbc_gles_glGetUniformfv = NULL;
PFN_glDeleteSync __dbc_gles_glDeleteSync = NULL;
PFN_glDrawElementsInstancedBaseVertex __dbc_gles_glDrawElementsInstancedBaseVertex = NULL;
PFN_glProgramBinary __dbc_gles_glProgramBinary = NULL;
PFN_glProgramUniform2uiv __dbc_gles_glProgramUniform2uiv = NULL;
PFN_glCompressedTexImage2D __dbc_gles_glCompressedTexImage2D = NULL;
PFN_glIsBuffer __dbc_gles_glIsBuffer = NULL;
PFN_glUseProgramStages __dbc_gles_glUseProgramStages = NULL;
PFN_glGetProgramResourceLocation __dbc_gles_glGetProgramResourceLocation = NULL;
PFN_glGetBooleanv __dbc_gles_glGetBooleanv = NULL;
PFN_glGetSamplerParameteriv __dbc_gles_glGetSamplerParameteriv = NULL;
PFN_glTexSubImage2D __dbc_gles_glTexSubImage2D = NULL;
PFN_glGetInteger64i_v __dbc_gles_glGetInteger64i_v = NULL;
PFN_glTexStorage2D __dbc_gles_glTexStorage2D = NULL;
PFN_glGetActiveUniformBlockName __dbc_gles_glGetActiveUniformBlockName = NULL;
PFN_glBlendEquationSeparatei __dbc_gles_glBlendEquationSeparatei = NULL;
PFN_glDeleteTextures __dbc_gles_glDeleteTextures = NULL;
PFN_glGenQueries __dbc_gles_glGenQueries = NULL;
PFN_glBufferData __dbc_gles_glBufferData = NULL;
PFN_glDebugMessageControl __dbc_gles_glDebugMessageControl = NULL;
PFN_glGetBufferParameteri64v __dbc_gles_glGetBufferParameteri64v = NULL;
PFN_glProgramUniform1fv __dbc_gles_glProgramUniform1fv = NULL;
PFN_glGetInteger64v __dbc_gles_glGetInteger64v = NULL;
PFN_glUniformMatrix3fv __dbc_gles_glUniformMatrix3fv = NULL;
PFN_glGetDebugMessageLog __dbc_gles_glGetDebugMessageLog = NULL;
PFN_glProgramParameteri __dbc_gles_glProgramParameteri = NULL;
PFN_glGetQueryiv __dbc_gles_glGetQueryiv = NULL;
PFN_glGetBufferParameteriv __dbc_gles_glGetBufferParameteriv = NULL;
PFN_glGetActiveUniformBlockiv __dbc_gles_glGetActiveUniformBlockiv = NULL;
PFN_glScissor __dbc_gles_glScissor = NULL;
PFN_glDeleteTransformFeedbacks __dbc_gles_glDeleteTransformFeedbacks = NULL;
PFN_glDrawRangeElements __dbc_gles_glDrawRangeElements = NULL;
PFN_glTexImage2D __dbc_gles_glTexImage2D = NULL;
PFN_glUniform2iv __dbc_gles_glUniform2iv = NULL;
PFN_glGetObjectLabel __dbc_gles_glGetObjectLabel = NULL;
PFN_glDepthRangef __dbc_gles_glDepthRangef = NULL;
PFN_glVertexAttrib4fv __dbc_gles_glVertexAttrib4fv = NULL;
PFN_glUniform3i __dbc_gles_glUniform3i = NULL;
PFN_glTexBuffer __dbc_gles_glTexBuffer = NULL;
PFN_glIsProgram __dbc_gles_glIsProgram = NULL;
PFN_glClientWaitSync __dbc_gles_glClientWaitSync = NULL;
PFN_glProgramUniform1uiv __dbc_gles_glProgramUniform1uiv = NULL;
PFN_glPixelStorei __dbc_gles_glPixelStorei = NULL;
PFN_glGetProgramResourceName __dbc_gles_glGetProgramResourceName = NULL;
PFN_glCopyTexSubImage2D __dbc_gles_glCopyTexSubImage2D = NULL;
PFN_glProgramUniformMatrix4fv __dbc_gles_glProgramUniformMatrix4fv = NULL;
PFN_glProgramUniform1i __dbc_gles_glProgramUniform1i = NULL;
PFN_glGetUniformiv __dbc_gles_glGetUniformiv = NULL;
PFN_glHint __dbc_gles_glHint = NULL;
PFN_glDrawRangeElementsBaseVertex __dbc_gles_glDrawRangeElementsBaseVertex = NULL;
PFN_glDeleteVertexArrays __dbc_gles_glDeleteVertexArrays = NULL;
PFN_glGetSynciv __dbc_gles_glGetSynciv = NULL;
PFN_glBindAttribLocation __dbc_gles_glBindAttribLocation = NULL;
PFN_glCompressedTexImage3D __dbc_gles_glCompressedTexImage3D = NULL;
PFN_glUniform2ui __dbc_gles_glUniform2ui = NULL;
PFN_glShaderSource __dbc_gles_glShaderSource = NULL;
PFN_glIsProgramPipeline __dbc_gles_glIsProgramPipeline = NULL;
PFN_glGetTexLevelParameterfv __dbc_gles_glGetTexLevelParameterfv = NULL;
PFN_glProgramUniform3iv __dbc_gles_glProgramUniform3iv = NULL;
PFN_glUniform1uiv __dbc_gles_glUniform1uiv = NULL;
PFN_glDispatchCompute __dbc_gles_glDispatchCompute = NULL;
PFN_glProgramUniformMatrix2x3fv __dbc_gles_glProgramUniformMatrix2x3fv = NULL;
PFN_glBlendEquationi __dbc_gles_glBlendEquationi = NULL;
PFN_glGetBufferPointerv __dbc_gles_glGetBufferPointerv = NULL;
PFN_glDrawBuffers __dbc_gles_glDrawBuffers = NULL;
PFN_glUniformMatrix3x2fv __dbc_gles_glUniformMatrix3x2fv = NULL;
PFN_glGetPointerv __dbc_gles_glGetPointerv = NULL;
PFN_glFramebufferTexture __dbc_gles_glFramebufferTexture = NULL;
PFN_glCompressedTexSubImage3D __dbc_gles_glCompressedTexSubImage3D = NULL;
PFN_glVertexAttrib1f __dbc_gles_glVertexAttrib1f = NULL;
PFN_glTexSubImage3D __dbc_gles_glTexSubImage3D = NULL;
PFN_glBindProgramPipeline __dbc_gles_glBindProgramPipeline = NULL;
PFN_glClear __dbc_gles_glClear = NULL;
PFN_glIsQuery __dbc_gles_glIsQuery = NULL;
PFN_glUniform1f __dbc_gles_glUniform1f = NULL;
PFN_glGetTexLevelParameteriv __dbc_gles_glGetTexLevelParameteriv = NULL;
PFN_glBindBuffer __dbc_gles_glBindBuffer = NULL;
PFN_glDetachShader __dbc_gles_glDetachShader = NULL;
PFN_glBlendFunci __dbc_gles_glBlendFunci = NULL;
PFN_glResumeTransformFeedback __dbc_gles_glResumeTransformFeedback = NULL;
PFN_glActiveShaderProgram __dbc_gles_glActiveShaderProgram = NULL;
PFN_glBindRenderbuffer __dbc_gles_glBindRenderbuffer = NULL;
PFN_glDeleteBuffers __dbc_gles_glDeleteBuffers = NULL;
PFN_glGetShaderInfoLog __dbc_gles_glGetShaderInfoLog = NULL;
PFN_glVertexAttrib2f __dbc_gles_glVertexAttrib2f = NULL;
PFN_glTexBufferRange __dbc_gles_glTexBufferRange = NULL;
PFN_glGetProgramResourceiv __dbc_gles_glGetProgramResourceiv = NULL;
PFN_glClearDepthf __dbc_gles_glClearDepthf = NULL;
PFN_glProgramUniform3ui __dbc_gles_glProgramUniform3ui = NULL;
PFN_glProgramUniform3f __dbc_gles_glProgramUniform3f = NULL;
PFN_glUniform1fv __dbc_gles_glUniform1fv = NULL;
PFN_glVertexAttribI4i __dbc_gles_glVertexAttribI4i = NULL;
PFN_glIsRenderbuffer __dbc_gles_glIsRenderbuffer = NULL;
PFN_glDispatchComputeIndirect __dbc_gles_glDispatchComputeIndirect = NULL;
PFN_glProgramUniform4f __dbc_gles_glProgramUniform4f = NULL;
PFN_glBindBufferBase __dbc_gles_glBindBufferBase = NULL;
PFN_glGetProgramBinary __dbc_gles_glGetProgramBinary = NULL;
PFN_glVertexAttrib1fv __dbc_gles_glVertexAttrib1fv = NULL;
PFN_glGetUniformuiv __dbc_gles_glGetUniformuiv = NULL;
PFN_glMemoryBarrier __dbc_gles_glMemoryBarrier = NULL;
PFN_glGetShaderPrecisionFormat __dbc_gles_glGetShaderPrecisionFormat = NULL;
PFN_glCopyTexSubImage3D __dbc_gles_glCopyTexSubImage3D = NULL;
PFN_glDisable __dbc_gles_glDisable = NULL;
PFN_glBlendFunc __dbc_gles_glBlendFunc = NULL;
PFN_glDrawArrays __dbc_gles_glDrawArrays = NULL;
PFN_glVertexAttribPointer __dbc_gles_glVertexAttribPointer = NULL;
PFN_glDepthFunc __dbc_gles_glDepthFunc = NULL;
PFN_glPushDebugGroup __dbc_gles_glPushDebugGroup = NULL;
PFN_glMemoryBarrierByRegion __dbc_gles_glMemoryBarrierByRegion = NULL;
PFN_glActiveTexture __dbc_gles_glActiveTexture = NULL;
PFN_glTexImage3D __dbc_gles_glTexImage3D = NULL;
PFN_glGetTexParameterIiv __dbc_gles_glGetTexParameterIiv = NULL;
PFN_glUniformMatrix3x4fv __dbc_gles_glUniformMatrix3x4fv = NULL;
PFN_glUniform2f __dbc_gles_glUniform2f = NULL;
PFN_glDepthMask __dbc_gles_glDepthMask = NULL;
PFN_glBindSampler __dbc_gles_glBindSampler = NULL;
PFN_glAttachShader __dbc_gles_glAttachShader = NULL;
PFN_glGetShaderSource __dbc_gles_glGetShaderSource = NULL;
PFN_glUniform3iv __dbc_gles_glUniform3iv = NULL;
PFN_glFramebufferTexture2D __dbc_gles_glFramebufferTexture2D = NULL;
PFN_glUniform1i __dbc_gles_glUniform1i = NULL;
PFN_glProgramUniformMatrix4x2fv __dbc_gles_glProgramUniformMatrix4x2fv = NULL;
PFN_glBlendFuncSeparate __dbc_gles_glBlendFuncSeparate = NULL;
PFN_glVertexAttrib2fv __dbc_gles_glVertexAttrib2fv = NULL;
PFN_glProgramUniform2f __dbc_gles_glProgramUniform2f = NULL;
PFN_glProgramUniform1iv __dbc_gles_glProgramUniform1iv = NULL;
PFN_glIsSampler __dbc_gles_glIsSampler = NULL;
PFN_glGetObjectPtrLabel __dbc_gles_glGetObjectPtrLabel = NULL;
PFN_glUniform2uiv __dbc_gles_glUniform2uiv = NULL;
PFN_glDrawArraysIndirect __dbc_gles_glDrawArraysIndirect = NULL;
PFN_glProgramUniform3fv __dbc_gles_glProgramUniform3fv = NULL;
PFN_glMinSampleShading __dbc_gles_glMinSampleShading = NULL;
PFN_glFrontFace __dbc_gles_glFrontFace = NULL;
PFN_glIsShader __dbc_gles_glIsShader = NULL;
PFN_glLineWidth __dbc_gles_glLineWidth = NULL;
PFN_glVertexAttribI4iv __dbc_gles_glVertexAttribI4iv = NULL;
PFN_glCompileShader __dbc_gles_glCompileShader = NULL;
PFN_glUniform2fv __dbc_gles_glUniform2fv = NULL;
PFN_glDeleteFramebuffers __dbc_gles_glDeleteFramebuffers = NULL;
PFN_glTransformFeedbackVaryings __dbc_gles_glTransformFeedbackVaryings = NULL;
PFN_glDrawArraysInstanced __dbc_gles_glDrawArraysInstanced = NULL;
PFN_glBlitFramebuffer __dbc_gles_glBlitFramebuffer = NULL;
PFN_glProgramUniform4fv __dbc_gles_glProgramUniform4fv = NULL;
PFN_glProgramUniformMatrix2x4fv __dbc_gles_glProgramUniformMatrix2x4fv = NULL;
PFN_glUniform3ui __dbc_gles_glUniform3ui = NULL;
PFN_glGetShaderiv __dbc_gles_glGetShaderiv = NULL;
PFN_glGetTexParameterIuiv __dbc_gles_glGetTexParameterIuiv = NULL;
PFN_glClearBufferfi __dbc_gles_glClearBufferfi = NULL;
PFN_glIsSync __dbc_gles_glIsSync = NULL;
PFN_glBufferSubData __dbc_gles_glBufferSubData = NULL;
PFN_glLinkProgram __dbc_gles_glLinkProgram = NULL;
PFN_glSampleCoverage __dbc_gles_glSampleCoverage = NULL;
PFN_glBindTexture __dbc_gles_glBindTexture = NULL;
PFN_glProgramUniform1ui __dbc_gles_glProgramUniform1ui = NULL;
PFN_glProgramUniform2fv __dbc_gles_glProgramUniform2fv = NULL;
PFN_glUniformMatrix4fv __dbc_gles_glUniformMatrix4fv = NULL;
PFN_glPauseTransformFeedback __dbc_gles_glPauseTransformFeedback = NULL;
PFN_glUniform2i __dbc_gles_glUniform2i = NULL;
PFN_glProgramUniform3i __dbc_gles_glProgramUniform3i = NULL;
PFN_glIsTexture __dbc_gles_glIsTexture = NULL;
PFN_glClearBufferfv __dbc_gles_glClearBufferfv = NULL;
PFN_glBindBufferRange __dbc_gles_glBindBufferRange = NULL;
PFN_glGetProgramiv __dbc_gles_glGetProgramiv = NULL;
PFN_glProgramUniform4i __dbc_gles_glProgramUniform4i = NULL;
PFN_glStencilFunc __dbc_gles_glStencilFunc = NULL;
PFN_glClearBufferiv __dbc_gles_glClearBufferiv = NULL;
PFN_glGetTransformFeedbackVarying __dbc_gles_glGetTransformFeedbackVarying = NULL;
PFN_glUniform1iv __dbc_gles_glUniform1iv = NULL;
PFN_glUniform3f __dbc_gles_glUniform3f = NULL;
PFN_glVertexBindingDivisor __dbc_gles_glVertexBindingDivisor = NULL;
PFN_glBeginQuery __dbc_gles_glBeginQuery = NULL;
PFN_glGetProgramInfoLog __dbc_gles_glGetProgramInfoLog = NULL;
PFN_glProgramUniform2i __dbc_gles_glProgramUniform2i = NULL;
PFN_glStencilFuncSeparate __dbc_gles_glStencilFuncSeparate = NULL;
PFN_glVertexAttribI4ui __dbc_gles_glVertexAttribI4ui = NULL;
PFN_glClearBufferuiv __dbc_gles_glClearBufferuiv = NULL;
PFN_glIsTransformFeedback __dbc_gles_glIsTransformFeedback = NULL;
PFN_glDisableVertexAttribArray __dbc_gles_glDisableVertexAttribArray = NULL;
PFN_glProgramUniform3uiv __dbc_gles_glProgramUniform3uiv = NULL;
PFN_glShaderBinary __dbc_gles_glShaderBinary = NULL;
PFN_glProgramUniformMatrix4x3fv __dbc_gles_glProgramUniformMatrix4x3fv = NULL;
PFN_glGetTexParameterfv __dbc_gles_glGetTexParameterfv = NULL;
PFN_glWaitSync __dbc_gles_glWaitSync = NULL;
PFN_glGetProgramInterfaceiv __dbc_gles_glGetProgramInterfaceiv = NULL;
PFN_glCompressedTexSubImage2D __dbc_gles_glCompressedTexSubImage2D = NULL;
PFN_glUniformMatrix4x2fv __dbc_gles_glUniformMatrix4x2fv = NULL;
PFN_glGetnUniformfv __dbc_gles_glGetnUniformfv = NULL;
PFN_glClearColor __dbc_gles_glClearColor = NULL;
PFN_glCheckFramebufferStatus __dbc_gles_glCheckFramebufferStatus = NULL;
PFN_glUniform1ui __dbc_gles_glUniform1ui = NULL;
PFN_glGetString __dbc_gles_glGetString = NULL;
PFN_glBindTransformFeedback __dbc_gles_glBindTransformFeedback = NULL;
PFN_glBlendFuncSeparatei __dbc_gles_glBlendFuncSeparatei = NULL;
PFN_glUniform3fv __dbc_gles_glUniform3fv = NULL;
PFN_glGetTexParameteriv __dbc_gles_glGetTexParameteriv = NULL;
PFN_glGetStringi __dbc_gles_glGetStringi = NULL;
PFN_glDisablei __dbc_gles_glDisablei = NULL;
PFN_glGetError __dbc_gles_glGetError = NULL;
PFN_glProgramUniformMatrix3fv __dbc_gles_glProgramUniformMatrix3fv = NULL;
PFN_glDrawElements __dbc_gles_glDrawElements = NULL;
PFN_glIsVertexArray __dbc_gles_glIsVertexArray = NULL;
PFN_glStencilMask __dbc_gles_glStencilMask = NULL;
PFN_glBeginTransformFeedback __dbc_gles_glBeginTransformFeedback = NULL;
PFN_glReleaseShaderCompiler __dbc_gles_glReleaseShaderCompiler = NULL;
PFN_glUniform3uiv __dbc_gles_glUniform3uiv = NULL;
PFN_glBindVertexArray __dbc_gles_glBindVertexArray = NULL;
PFN_glStencilMaskSeparate __dbc_gles_glStencilMaskSeparate = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(gles_glVertexAttribI4uiv, "glVertexAttribI4uiv")
    load(gles_glIsEnabled, "glIsEnabled")
    load(gles_glPrimitiveBoundingBox, "glPrimitiveBoundingBox")
    load(gles_glProgramUniform4uiv, "glProgramUniform4uiv")
    load(gles_glTexParameterIuiv, "glTexParameterIuiv")
    load(gles_glSampleMaski, "glSampleMaski")
    load(gles_glDrawElementsBaseVertex, "glDrawElementsBaseVertex")
    load(gles_glCreateShader, "glCreateShader")
    load(gles_glUniform4iv, "glUniform4iv")
    load(gles_glStencilOp, "glStencilOp")
    load(gles_glRenderbufferStorage, "glRenderbufferStorage")
    load(gles_glTexStorage2DMultisample, "glTexStorage2DMultisample")
    load(gles_glGetMultisamplefv, "glGetMultisamplefv")
    load(gles_glDeleteProgram, "glDeleteProgram")
    load(gles_glBindVertexBuffer, "glBindVertexBuffer")
    load(gles_glColorMask, "glColorMask")
    load(gles_glGenRenderbuffers, "glGenRenderbuffers")
    load(gles_glMapBufferRange, "glMapBufferRange")
    load(gles_glUniformMatrix4x3fv, "glUniformMatrix4x3fv")
    load(gles_glGetActiveAttrib, "glGetActiveAttrib")
    load(gles_glStencilOpSeparate, "glStencilOpSeparate")
    load(gles_glIsEnabledi, "glIsEnabledi")
    load(gles_glGenBuffers, "glGenBuffers")
    load(gles_glDeleteProgramPipelines, "glDeleteProgramPipelines")
    load(gles_glSamplerParameterIiv, "glSamplerParameterIiv")
    load(gles_glPolygonOffset, "glPolygonOffset")
    load(gles_glCreateShaderProgramv, "glCreateShaderProgramv")
    load(gles_glGetIntegeri_v, "glGetIntegeri_v")
    load(gles_glUniform4ui, "glUniform4ui")
    load(gles_glGetActiveUniformsiv, "glGetActiveUniformsiv")
    load(gles_glGetRenderbufferParameteriv, "glGetRenderbufferParameteriv")
    load(gles_glEndQuery, "glEndQuery")
    load(gles_glTexStorage3D, "glTexStorage3D")
    load(gles_glGetVertexAttribPointerv, "glGetVertexAttribPointerv")
    load(gles_glVertexAttribIFormat, "glVertexAttribIFormat")
    load(gles_glTexParameterf, "glTexParameterf")
    load(gles_glBlendBarrier, "glBlendBarrier")
    load(gles_glGetFramebufferAttachmentParameteriv, "glGetFramebufferAttachmentParameteriv")
    load(gles_glRenderbufferStorageMultisample, "glRenderbufferStorageMultisample")
    load(gles_glEnable, "glEnable")
    load(gles_glGenSamplers, "glGenSamplers")
    load(gles_glProgramUniform2iv, "glProgramUniform2iv")
    load(gles_glGetnUniformiv, "glGetnUniformiv")
    load(gles_glUniform4f, "glUniform4f")
    load(gles_glTexParameterfv, "glTexParameterfv")
    load(gles_glBlendColor, "glBlendColor")
    load(gles_glUniformMatrix2fv, "glUniformMatrix2fv")
    load(gles_glColorMaski, "glColorMaski")
    load(gles_glInvalidateFramebuffer, "glInvalidateFramebuffer")
    load(gles_glProgramUniform4iv, "glProgramUniform4iv")
    load(gles_glClearStencil, "glClearStencil")
    load(gles_glFenceSync, "glFenceSync")
    load(gles_glDrawElementsIndirect, "glDrawElementsIndirect")
    load(gles_glDeleteQueries, "glDeleteQueries")
    load(gles_glProgramUniformMatrix3x2fv, "glProgramUniformMatrix3x2fv")
    load(gles_glSamplerParameterIuiv, "glSamplerParameterIuiv")
    load(gles_glTexParameteri, "glTexParameteri")
    load(gles_glVertexAttribIPointer, "glVertexAttribIPointer")
    load(gles_glDebugMessageInsert, "glDebugMessageInsert")
    load(gles_glGenFramebuffers, "glGenFramebuffers")
    load(gles_glEndTransformFeedback, "glEndTransformFeedback")
    load(gles_glDrawElementsInstanced, "glDrawElementsInstanced")
    load(gles_glGetUniformBlockIndex, "glGetUniformBlockIndex")
    load(gles_glGetIntegerv, "glGetIntegerv")
    load(gles_glIsFramebuffer, "glIsFramebuffer")
    load(gles_glTexStorage3DMultisample, "glTexStorage3DMultisample")
    load(gles_glTexParameteriv, "glTexParameteriv")
    load(gles_glProgramUniform2ui, "glProgramUniform2ui")
    load(gles_glGetSamplerParameterIiv, "glGetSamplerParameterIiv")
    load(gles_glGenTextures, "glGenTextures")
    load(gles_glCopyBufferSubData, "glCopyBufferSubData")
    load(gles_glFramebufferParameteri, "glFramebufferParameteri")
    load(gles_glVertexAttribBinding, "glVertexAttribBinding")
    load(gles_glCopyImageSubData, "glCopyImageSubData")
    load(gles_glUnmapBuffer, "glUnmapBuffer")
    load(gles_glProgramUniform4ui, "glProgramUniform4ui")
    load(gles_glUniform4fv, "glUniform4fv")
    load(gles_glVertexAttribDivisor, "glVertexAttribDivisor")
    load(gles_glBindFramebuffer, "glBindFramebuffer")
    load(gles_glReadBuffer, "glReadBuffer")
    load(gles_glGetUniformIndices, "glGetUniformIndices")
    load(gles_glFinish, "glFinish")
    load(gles_glUniformMatrix2x3fv, "glUniformMatrix2x3fv")
    load(gles_glBlendEquation, "glBlendEquation")
    load(gles_glGenTransformFeedbacks, "glGenTransformFeedbacks")
    load(gles_glDeleteRenderbuffers, "glDeleteRenderbuffers")
    load(gles_glVertexAttrib3f, "glVertexAttrib3f")
    load(gles_glSamplerParameterf, "glSamplerParameterf")
    load(gles_glGetProgramPipelineInfoLog, "glGetProgramPipelineInfoLog")
    load(gles_glInvalidateSubFramebuffer, "glInvalidateSubFramebuffer")
    load(gles_glPopDebugGroup, "glPopDebugGroup")
    load(gles_glObjectLabel, "glObjectLabel")
    load(gles_glCullFace, "glCullFace")
    load(gles_glGetUniformLocation, "glGetUniformLocation")
    load(gles_glUniform4i, "glUniform4i")
    load(gles_glFramebufferRenderbuffer, "glFramebufferRenderbuffer")
    load(gles_glGetAttachedShaders, "glGetAttachedShaders")
    load(gles_glSamplerParameterfv, "glSamplerParameterfv")
    load(gles_glCopyTexImage2D, "glCopyTexImage2D")
    load(gles_glGetVertexAttribfv, "glGetVertexAttribfv")
    load(gles_glGetFloatv, "glGetFloatv")
    load(gles_glGetFramebufferParameteriv, "glGetFramebufferParameteriv")
    load(gles_glValidateProgram, "glValidateProgram")
    load(gles_glGenVertexArrays, "glGenVertexArrays")
    load(gles_glGetSamplerParameterIuiv, "glGetSamplerParameterIuiv")
    load(gles_glReadPixels, "glReadPixels")
    load(gles_glGetVertexAttribIiv, "glGetVertexAttribIiv")
    load(gles_glBindImageTexture, "glBindImageTexture")
    load(gles_glGetInternalformativ, "glGetInternalformativ")
    load(gles_glGetnUniformuiv, "glGetnUniformuiv")
    load(gles_glUniform4uiv, "glUniform4uiv")
    load(gles_glSamplerParameteri, "glSamplerParameteri")
    load(gles_glGetAttribLocation, "glGetAttribLocation")
    load(gles_glGetActiveUniform, "glGetActiveUniform")
    load(gles_glBlendEquationSeparate, "glBlendEquationSeparate")
    load(gles_glFlush, "glFlush")
    load(gles_glDeleteSamplers, "glDeleteSamplers")
    load(gles_glValidateProgramPipeline, "glValidateProgramPipeline")
    load(gles_glGetProgramPipelineiv, "glGetProgramPipelineiv")
    load(gles_glFlushMappedBufferRange, "glFlushMappedBufferRange")
    load(gles_glObjectPtrLabel, "glObjectPtrLabel")
    load(gles_glSamplerParameteriv, "glSamplerParameteriv")
    load(gles_glCreateProgram, "glCreateProgram")
    load(gles_glProgramUniformMatrix3x4fv, "glProgramUniformMatrix3x4fv")
    load(gles_glEnableVertexAttribArray, "glEnableVertexAttribArray")
    load(gles_glGenProgramPipelines, "glGenProgramPipelines")
    load(gles_glVertexAttribFormat, "glVertexAttribFormat")
    load(gles_glPatchParameteri, "glPatchParameteri")
    load(gles_glUniformMatrix2x4fv, "glUniformMatrix2x4fv")
    load(gles_glVertexAttrib4f, "glVertexAttrib4f")
    load(gles_glGetVertexAttribIuiv, "glGetVertexAttribIuiv")
    load(gles_glDebugMessageCallback, "glDebugMessageCallback")
    load(gles_glReadnPixels, "glReadnPixels")
    load(gles_glUniformBlockBinding, "glUniformBlockBinding")
    load(gles_glDeleteShader, "glDeleteShader")
    load(gles_glVertexAttrib3fv, "glVertexAttrib3fv")
    load(gles_glFramebufferTextureLayer, "glFramebufferTextureLayer")
    load(gles_glGetGraphicsResetStatus, "glGetGraphicsResetStatus")
    load(gles_glGetFragDataLocation, "glGetFragDataLocation")
    load(gles_glGetQueryObjectuiv, "glGetQueryObjectuiv")
    load(gles_glGenerateMipmap, "glGenerateMipmap")
    load(gles_glEnablei, "glEnablei")
    load(gles_glGetVertexAttribiv, "glGetVertexAttribiv")
    load(gles_glProgramUniformMatrix2fv, "glProgramUniformMatrix2fv")
    load(gles_glUseProgram, "glUseProgram")
    load(gles_glGetProgramResourceIndex, "glGetProgramResourceIndex")
    load(gles_glGetSamplerParameterfv, "glGetSamplerParameterfv")
    load(gles_glProgramUniform1f, "glProgramUniform1f")
    load(gles_glGetBooleani_v, "glGetBooleani_v")
    load(gles_glTexParameterIiv, "glTexParameterIiv")
    load(gles_glViewport, "glViewport")
    load(gles_glGetUniformfv, "glGetUniformfv")
    load(gles_glDeleteSync, "glDeleteSync")
    load(gles_glDrawElementsInstancedBaseVertex, "glDrawElementsInstancedBaseVertex")
    load(gles_glProgramBinary, "glProgramBinary")
    load(gles_glProgramUniform2uiv, "glProgramUniform2uiv")
    load(gles_glCompressedTexImage2D, "glCompressedTexImage2D")
    load(gles_glIsBuffer, "glIsBuffer")
    load(gles_glUseProgramStages, "glUseProgramStages")
    load(gles_glGetProgramResourceLocation, "glGetProgramResourceLocation")
    load(gles_glGetBooleanv, "glGetBooleanv")
    load(gles_glGetSamplerParameteriv, "glGetSamplerParameteriv")
    load(gles_glTexSubImage2D, "glTexSubImage2D")
    load(gles_glGetInteger64i_v, "glGetInteger64i_v")
    load(gles_glTexStorage2D, "glTexStorage2D")
    load(gles_glGetActiveUniformBlockName, "glGetActiveUniformBlockName")
    load(gles_glBlendEquationSeparatei, "glBlendEquationSeparatei")
    load(gles_glDeleteTextures, "glDeleteTextures")
    load(gles_glGenQueries, "glGenQueries")
    load(gles_glBufferData, "glBufferData")
    load(gles_glDebugMessageControl, "glDebugMessageControl")
    load(gles_glGetBufferParameteri64v, "glGetBufferParameteri64v")
    load(gles_glProgramUniform1fv, "glProgramUniform1fv")
    load(gles_glGetInteger64v, "glGetInteger64v")
    load(gles_glUniformMatrix3fv, "glUniformMatrix3fv")
    load(gles_glGetDebugMessageLog, "glGetDebugMessageLog")
    load(gles_glProgramParameteri, "glProgramParameteri")
    load(gles_glGetQueryiv, "glGetQueryiv")
    load(gles_glGetBufferParameteriv, "glGetBufferParameteriv")
    load(gles_glGetActiveUniformBlockiv, "glGetActiveUniformBlockiv")
    load(gles_glScissor, "glScissor")
    load(gles_glDeleteTransformFeedbacks, "glDeleteTransformFeedbacks")
    load(gles_glDrawRangeElements, "glDrawRangeElements")
    load(gles_glTexImage2D, "glTexImage2D")
    load(gles_glUniform2iv, "glUniform2iv")
    load(gles_glGetObjectLabel, "glGetObjectLabel")
    load(gles_glDepthRangef, "glDepthRangef")
    load(gles_glVertexAttrib4fv, "glVertexAttrib4fv")
    load(gles_glUniform3i, "glUniform3i")
    load(gles_glTexBuffer, "glTexBuffer")
    load(gles_glIsProgram, "glIsProgram")
    load(gles_glClientWaitSync, "glClientWaitSync")
    load(gles_glProgramUniform1uiv, "glProgramUniform1uiv")
    load(gles_glPixelStorei, "glPixelStorei")
    load(gles_glGetProgramResourceName, "glGetProgramResourceName")
    load(gles_glCopyTexSubImage2D, "glCopyTexSubImage2D")
    load(gles_glProgramUniformMatrix4fv, "glProgramUniformMatrix4fv")
    load(gles_glProgramUniform1i, "glProgramUniform1i")
    load(gles_glGetUniformiv, "glGetUniformiv")
    load(gles_glHint, "glHint")
    load(gles_glDrawRangeElementsBaseVertex, "glDrawRangeElementsBaseVertex")
    load(gles_glDeleteVertexArrays, "glDeleteVertexArrays")
    load(gles_glGetSynciv, "glGetSynciv")
    load(gles_glBindAttribLocation, "glBindAttribLocation")
    load(gles_glCompressedTexImage3D, "glCompressedTexImage3D")
    load(gles_glUniform2ui, "glUniform2ui")
    load(gles_glShaderSource, "glShaderSource")
    load(gles_glIsProgramPipeline, "glIsProgramPipeline")
    load(gles_glGetTexLevelParameterfv, "glGetTexLevelParameterfv")
    load(gles_glProgramUniform3iv, "glProgramUniform3iv")
    load(gles_glUniform1uiv, "glUniform1uiv")
    load(gles_glDispatchCompute, "glDispatchCompute")
    load(gles_glProgramUniformMatrix2x3fv, "glProgramUniformMatrix2x3fv")
    load(gles_glBlendEquationi, "glBlendEquationi")
    load(gles_glGetBufferPointerv, "glGetBufferPointerv")
    load(gles_glDrawBuffers, "glDrawBuffers")
    load(gles_glUniformMatrix3x2fv, "glUniformMatrix3x2fv")
    load(gles_glGetPointerv, "glGetPointerv")
    load(gles_glFramebufferTexture, "glFramebufferTexture")
    load(gles_glCompressedTexSubImage3D, "glCompressedTexSubImage3D")
    load(gles_glVertexAttrib1f, "glVertexAttrib1f")
    load(gles_glTexSubImage3D, "glTexSubImage3D")
    load(gles_glBindProgramPipeline, "glBindProgramPipeline")
    load(gles_glClear, "glClear")
    load(gles_glIsQuery, "glIsQuery")
    load(gles_glUniform1f, "glUniform1f")
    load(gles_glGetTexLevelParameteriv, "glGetTexLevelParameteriv")
    load(gles_glBindBuffer, "glBindBuffer")
    load(gles_glDetachShader, "glDetachShader")
    load(gles_glBlendFunci, "glBlendFunci")
    load(gles_glResumeTransformFeedback, "glResumeTransformFeedback")
    load(gles_glActiveShaderProgram, "glActiveShaderProgram")
    load(gles_glBindRenderbuffer, "glBindRenderbuffer")
    load(gles_glDeleteBuffers, "glDeleteBuffers")
    load(gles_glGetShaderInfoLog, "glGetShaderInfoLog")
    load(gles_glVertexAttrib2f, "glVertexAttrib2f")
    load(gles_glTexBufferRange, "glTexBufferRange")
    load(gles_glGetProgramResourceiv, "glGetProgramResourceiv")
    load(gles_glClearDepthf, "glClearDepthf")
    load(gles_glProgramUniform3ui, "glProgramUniform3ui")
    load(gles_glProgramUniform3f, "glProgramUniform3f")
    load(gles_glUniform1fv, "glUniform1fv")
    load(gles_glVertexAttribI4i, "glVertexAttribI4i")
    load(gles_glIsRenderbuffer, "glIsRenderbuffer")
    load(gles_glDispatchComputeIndirect, "glDispatchComputeIndirect")
    load(gles_glProgramUniform4f, "glProgramUniform4f")
    load(gles_glBindBufferBase, "glBindBufferBase")
    load(gles_glGetProgramBinary, "glGetProgramBinary")
    load(gles_glVertexAttrib1fv, "glVertexAttrib1fv")
    load(gles_glGetUniformuiv, "glGetUniformuiv")
    load(gles_glMemoryBarrier, "glMemoryBarrier")
    load(gles_glGetShaderPrecisionFormat, "glGetShaderPrecisionFormat")
    load(gles_glCopyTexSubImage3D, "glCopyTexSubImage3D")
    load(gles_glDisable, "glDisable")
    load(gles_glBlendFunc, "glBlendFunc")
    load(gles_glDrawArrays, "glDrawArrays")
    load(gles_glVertexAttribPointer, "glVertexAttribPointer")
    load(gles_glDepthFunc, "glDepthFunc")
    load(gles_glPushDebugGroup, "glPushDebugGroup")
    load(gles_glMemoryBarrierByRegion, "glMemoryBarrierByRegion")
    load(gles_glActiveTexture, "glActiveTexture")
    load(gles_glTexImage3D, "glTexImage3D")
    load(gles_glGetTexParameterIiv, "glGetTexParameterIiv")
    load(gles_glUniformMatrix3x4fv, "glUniformMatrix3x4fv")
    load(gles_glUniform2f, "glUniform2f")
    load(gles_glDepthMask, "glDepthMask")
    load(gles_glBindSampler, "glBindSampler")
    load(gles_glAttachShader, "glAttachShader")
    load(gles_glGetShaderSource, "glGetShaderSource")
    load(gles_glUniform3iv, "glUniform3iv")
    load(gles_glFramebufferTexture2D, "glFramebufferTexture2D")
    load(gles_glUniform1i, "glUniform1i")
    load(gles_glProgramUniformMatrix4x2fv, "glProgramUniformMatrix4x2fv")
    load(gles_glBlendFuncSeparate, "glBlendFuncSeparate")
    load(gles_glVertexAttrib2fv, "glVertexAttrib2fv")
    load(gles_glProgramUniform2f, "glProgramUniform2f")
    load(gles_glProgramUniform1iv, "glProgramUniform1iv")
    load(gles_glIsSampler, "glIsSampler")
    load(gles_glGetObjectPtrLabel, "glGetObjectPtrLabel")
    load(gles_glUniform2uiv, "glUniform2uiv")
    load(gles_glDrawArraysIndirect, "glDrawArraysIndirect")
    load(gles_glProgramUniform3fv, "glProgramUniform3fv")
    load(gles_glMinSampleShading, "glMinSampleShading")
    load(gles_glFrontFace, "glFrontFace")
    load(gles_glIsShader, "glIsShader")
    load(gles_glLineWidth, "glLineWidth")
    load(gles_glVertexAttribI4iv, "glVertexAttribI4iv")
    load(gles_glCompileShader, "glCompileShader")
    load(gles_glUniform2fv, "glUniform2fv")
    load(gles_glDeleteFramebuffers, "glDeleteFramebuffers")
    load(gles_glTransformFeedbackVaryings, "glTransformFeedbackVaryings")
    load(gles_glDrawArraysInstanced, "glDrawArraysInstanced")
    load(gles_glBlitFramebuffer, "glBlitFramebuffer")
    load(gles_glProgramUniform4fv, "glProgramUniform4fv")
    load(gles_glProgramUniformMatrix2x4fv, "glProgramUniformMatrix2x4fv")
    load(gles_glUniform3ui, "glUniform3ui")
    load(gles_glGetShaderiv, "glGetShaderiv")
    load(gles_glGetTexParameterIuiv, "glGetTexParameterIuiv")
    load(gles_glClearBufferfi, "glClearBufferfi")
    load(gles_glIsSync, "glIsSync")
    load(gles_glBufferSubData, "glBufferSubData")
    load(gles_glLinkProgram, "glLinkProgram")
    load(gles_glSampleCoverage, "glSampleCoverage")
    load(gles_glBindTexture, "glBindTexture")
    load(gles_glProgramUniform1ui, "glProgramUniform1ui")
    load(gles_glProgramUniform2fv, "glProgramUniform2fv")
    load(gles_glUniformMatrix4fv, "glUniformMatrix4fv")
    load(gles_glPauseTransformFeedback, "glPauseTransformFeedback")
    load(gles_glUniform2i, "glUniform2i")
    load(gles_glProgramUniform3i, "glProgramUniform3i")
    load(gles_glIsTexture, "glIsTexture")
    load(gles_glClearBufferfv, "glClearBufferfv")
    load(gles_glBindBufferRange, "glBindBufferRange")
    load(gles_glGetProgramiv, "glGetProgramiv")
    load(gles_glProgramUniform4i, "glProgramUniform4i")
    load(gles_glStencilFunc, "glStencilFunc")
    load(gles_glClearBufferiv, "glClearBufferiv")
    load(gles_glGetTransformFeedbackVarying, "glGetTransformFeedbackVarying")
    load(gles_glUniform1iv, "glUniform1iv")
    load(gles_glUniform3f, "glUniform3f")
    load(gles_glVertexBindingDivisor, "glVertexBindingDivisor")
    load(gles_glBeginQuery, "glBeginQuery")
    load(gles_glGetProgramInfoLog, "glGetProgramInfoLog")
    load(gles_glProgramUniform2i, "glProgramUniform2i")
    load(gles_glStencilFuncSeparate, "glStencilFuncSeparate")
    load(gles_glVertexAttribI4ui, "glVertexAttribI4ui")
    load(gles_glClearBufferuiv, "glClearBufferuiv")
    load(gles_glIsTransformFeedback, "glIsTransformFeedback")
    load(gles_glDisableVertexAttribArray, "glDisableVertexAttribArray")
    load(gles_glProgramUniform3uiv, "glProgramUniform3uiv")
    load(gles_glShaderBinary, "glShaderBinary")
    load(gles_glProgramUniformMatrix4x3fv, "glProgramUniformMatrix4x3fv")
    load(gles_glGetTexParameterfv, "glGetTexParameterfv")
    load(gles_glWaitSync, "glWaitSync")
    load(gles_glGetProgramInterfaceiv, "glGetProgramInterfaceiv")
    load(gles_glCompressedTexSubImage2D, "glCompressedTexSubImage2D")
    load(gles_glUniformMatrix4x2fv, "glUniformMatrix4x2fv")
    load(gles_glGetnUniformfv, "glGetnUniformfv")
    load(gles_glClearColor, "glClearColor")
    load(gles_glCheckFramebufferStatus, "glCheckFramebufferStatus")
    load(gles_glUniform1ui, "glUniform1ui")
    load(gles_glGetString, "glGetString")
    load(gles_glBindTransformFeedback, "glBindTransformFeedback")
    load(gles_glBlendFuncSeparatei, "glBlendFuncSeparatei")
    load(gles_glUniform3fv, "glUniform3fv")
    load(gles_glGetTexParameteriv, "glGetTexParameteriv")
    load(gles_glGetStringi, "glGetStringi")
    load(gles_glDisablei, "glDisablei")
    load(gles_glGetError, "glGetError")
    load(gles_glProgramUniformMatrix3fv, "glProgramUniformMatrix3fv")
    load(gles_glDrawElements, "glDrawElements")
    load(gles_glIsVertexArray, "glIsVertexArray")
    load(gles_glStencilMask, "glStencilMask")
    load(gles_glBeginTransformFeedback, "glBeginTransformFeedback")
    load(gles_glReleaseShaderCompiler, "glReleaseShaderCompiler")
    load(gles_glUniform3uiv, "glUniform3uiv")
    load(gles_glBindVertexArray, "glBindVertexArray")
    load(gles_glStencilMaskSeparate, "glStencilMaskSeparate")

fail:
    return code;
}

ErrorCode dbc_libLoadGLES(DBCLoaderFunc nullable loadfunc) {
    if (isLoaded) { return ERR_SUCCESS; }
    if (loadfunc) { loader = loadfunc; } else { loader = dbc_librarySymbol; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libGLESv2.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libGLES)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that GLES failed to load: {code}", code);
        dbc_libraryClose(libGLES);
        libGLES = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadGLES(void) {
    if (isLoaded) {
        dbc_libraryClose(libGLES);
        isLoaded = false;
        libGLES = NULL;
    }
}

bool dbc_libIsLoadedGLES(void) { return isLoaded; }

bool dbc_libIsAvailableGLES(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libGLESv2.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadGLES(DBCLoaderFunc nullable loadfunc) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadGLES(void) { /* NO OP */ }
bool dbc_libIsLoadedGLES(void) { return false; }
bool dbc_libIsAvailableGLES(void) { return false; }

#endif
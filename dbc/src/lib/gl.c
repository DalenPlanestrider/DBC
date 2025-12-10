#include "dbc/lib/gl.h"
#include "dbc/system/file.h"
#include "dbc/core/log.h"

#if DBC_LIBRARY_GL_STATIC

ErrorCode dbc_libLoadGL(DBCLoaderFunc nullable loadfunc) { return ERR_SUCCESS; }
void dbc_libUnloadGL(void) { /* NO OP */ }
bool dbc_libIsLoadedGL(void) { return true; }
bool dbc_libIsAvailableGL(void) { return true; }

#elif DBC_LIBRARY_GL_PRESENT

static DBCLibrary libGL;
static bool isLoaded = false;

static DBCLoaderFunc loader = dbc_librarySymbol;
#define load(name, namestr) if ((code = loader(libGL, namestr, (void**)&__dbc_##name))) { goto fail; }
PFN_glScissor __dbc_gl_glScissor = NULL;
PFN_glEndConditionalRender __dbc_gl_glEndConditionalRender = NULL;
PFN_glVertexAttribI4uiv __dbc_gl_glVertexAttribI4uiv = NULL;
PFN_glDeleteTransformFeedbacks __dbc_gl_glDeleteTransformFeedbacks = NULL;
PFN_glGetVertexArrayIndexed64iv __dbc_gl_glGetVertexArrayIndexed64iv = NULL;
PFN_glIsEnabled __dbc_gl_glIsEnabled = NULL;
PFN_glDrawRangeElements __dbc_gl_glDrawRangeElements = NULL;
PFN_glProgramUniform3d __dbc_gl_glProgramUniform3d = NULL;
PFN_glTextureBarrier __dbc_gl_glTextureBarrier = NULL;
PFN_glVertexAttrib4Nuiv __dbc_gl_glVertexAttrib4Nuiv = NULL;
PFN_glTexParameterIuiv __dbc_gl_glTexParameterIuiv = NULL;
PFN_glTexCoordP4uiv __dbc_gl_glTexCoordP4uiv = NULL;
PFN_glMultiTexCoordP1ui __dbc_gl_glMultiTexCoordP1ui = NULL;
PFN_glGetnHistogram __dbc_gl_glGetnHistogram = NULL;
PFN_glDrawElementsBaseVertex __dbc_gl_glDrawElementsBaseVertex = NULL;
PFN_glUniform2iv __dbc_gl_glUniform2iv = NULL;
PFN_glGetActiveAtomicCounterBufferiv __dbc_gl_glGetActiveAtomicCounterBufferiv = NULL;
PFN_glGetObjectLabel __dbc_gl_glGetObjectLabel = NULL;
PFN_glDepthRangef __dbc_gl_glDepthRangef = NULL;
PFN_glUniform3i __dbc_gl_glUniform3i = NULL;
PFN_glStencilMaskSeparate __dbc_gl_glStencilMaskSeparate = NULL;
PFN_glTextureBuffer __dbc_gl_glTextureBuffer = NULL;
PFN_glStencilOp __dbc_gl_glStencilOp = NULL;
PFN_glProgramUniform1uiv __dbc_gl_glProgramUniform1uiv = NULL;
PFN_glPolygonMode __dbc_gl_glPolygonMode = NULL;
PFN_glVertexAttrib3s __dbc_gl_glVertexAttrib3s = NULL;
PFN_glBindBuffersRange __dbc_gl_glBindBuffersRange = NULL;
PFN_glMultiDrawArrays __dbc_gl_glMultiDrawArrays = NULL;
PFN_glClearNamedFramebufferiv __dbc_gl_glClearNamedFramebufferiv = NULL;
PFN_glMultiTexCoordP1uiv __dbc_gl_glMultiTexCoordP1uiv = NULL;
PFN_glTexStorage2DMultisample __dbc_gl_glTexStorage2DMultisample = NULL;
PFN_glGetActiveUniformName __dbc_gl_glGetActiveUniformName = NULL;
PFN_glGetProgramResourceName __dbc_gl_glGetProgramResourceName = NULL;
PFN_glGetTransformFeedbacki64_v __dbc_gl_glGetTransformFeedbacki64_v = NULL;
PFN_glScissorArrayv __dbc_gl_glScissorArrayv = NULL;
PFN_glGetVertexArrayIndexediv __dbc_gl_glGetVertexArrayIndexediv = NULL;
PFN_glGetnPixelMapusv __dbc_gl_glGetnPixelMapusv = NULL;
PFN_glCopyTexSubImage2D __dbc_gl_glCopyTexSubImage2D = NULL;
PFN_glFramebufferTexture3D __dbc_gl_glFramebufferTexture3D = NULL;
PFN_glVertexAttribI1ui __dbc_gl_glVertexAttribI1ui = NULL;
PFN_glProgramUniformMatrix4fv __dbc_gl_glProgramUniformMatrix4fv = NULL;
PFN_glBindVertexBuffer __dbc_gl_glBindVertexBuffer = NULL;
PFN_glColorMask __dbc_gl_glColorMask = NULL;
PFN_glVertexAttribI4usv __dbc_gl_glVertexAttribI4usv = NULL;
PFN_glGenRenderbuffers __dbc_gl_glGenRenderbuffers = NULL;
PFN_glProgramUniform1i __dbc_gl_glProgramUniform1i = NULL;
PFN_glViewportIndexedf __dbc_gl_glViewportIndexedf = NULL;
PFN_glStencilOpSeparate __dbc_gl_glStencilOpSeparate = NULL;
PFN_glGetActiveAttrib __dbc_gl_glGetActiveAttrib = NULL;
PFN_glVertexAttrib4Nusv __dbc_gl_glVertexAttrib4Nusv = NULL;
PFN_glIsEnabledi __dbc_gl_glIsEnabledi = NULL;
PFN_glDrawRangeElementsBaseVertex __dbc_gl_glDrawRangeElementsBaseVertex = NULL;
PFN_glVertexAttrib4uiv __dbc_gl_glVertexAttrib4uiv = NULL;
PFN_glDeleteVertexArrays __dbc_gl_glDeleteVertexArrays = NULL;
PFN_glUniformMatrix3x2dv __dbc_gl_glUniformMatrix3x2dv = NULL;
PFN_glVertexAttrib3d __dbc_gl_glVertexAttrib3d = NULL;
PFN_glGenBuffers __dbc_gl_glGenBuffers = NULL;
PFN_glMultiTexCoordP2ui __dbc_gl_glMultiTexCoordP2ui = NULL;
PFN_glUniform1d __dbc_gl_glUniform1d = NULL;
PFN_glPolygonOffset __dbc_gl_glPolygonOffset = NULL;
PFN_glCompressedTexImage3D __dbc_gl_glCompressedTexImage3D = NULL;
PFN_glUniform2ui __dbc_gl_glUniform2ui = NULL;
PFN_glClearNamedFramebufferuiv __dbc_gl_glClearNamedFramebufferuiv = NULL;
PFN_glDrawBuffer __dbc_gl_glDrawBuffer = NULL;
PFN_glBindFragDataLocation __dbc_gl_glBindFragDataLocation = NULL;
PFN_glGetTransformFeedbacki_v __dbc_gl_glGetTransformFeedbacki_v = NULL;
PFN_glBindVertexBuffers __dbc_gl_glBindVertexBuffers = NULL;
PFN_glGetActiveUniformsiv __dbc_gl_glGetActiveUniformsiv = NULL;
PFN_glTextureBufferRange __dbc_gl_glTextureBufferRange = NULL;
PFN_glGetRenderbufferParameteriv __dbc_gl_glGetRenderbufferParameteriv = NULL;
PFN_glProgramUniform3iv __dbc_gl_glProgramUniform3iv = NULL;
PFN_glEndQuery __dbc_gl_glEndQuery = NULL;
PFN_glUniform1uiv __dbc_gl_glUniform1uiv = NULL;
PFN_glProgramUniformMatrix2x3fv __dbc_gl_glProgramUniformMatrix2x3fv = NULL;
PFN_glTexStorage3D __dbc_gl_glTexStorage3D = NULL;
PFN_glDrawBuffers __dbc_gl_glDrawBuffers = NULL;
PFN_glGetVertexAttribPointerv __dbc_gl_glGetVertexAttribPointerv = NULL;
PFN_glUniformMatrix3x2fv __dbc_gl_glUniformMatrix3x2fv = NULL;
PFN_glMultiTexCoordP2uiv __dbc_gl_glMultiTexCoordP2uiv = NULL;
PFN_glCompressedTexSubImage3D __dbc_gl_glCompressedTexSubImage3D = NULL;
PFN_glVertexAttribI1uiv __dbc_gl_glVertexAttribI1uiv = NULL;
PFN_glProgramUniform2d __dbc_gl_glProgramUniform2d = NULL;
PFN_glVertexAttribIFormat __dbc_gl_glVertexAttribIFormat = NULL;
PFN_glCompressedTextureSubImage1D __dbc_gl_glCompressedTextureSubImage1D = NULL;
PFN_glVertexAttrib4bv __dbc_gl_glVertexAttrib4bv = NULL;
PFN_glGetnPolygonStipple __dbc_gl_glGetnPolygonStipple = NULL;
PFN_glTexParameterf __dbc_gl_glTexParameterf = NULL;
PFN_glTexSubImage3D __dbc_gl_glTexSubImage3D = NULL;
PFN_glVertexAttrib4usv __dbc_gl_glVertexAttrib4usv = NULL;
PFN_glMultiDrawArraysIndirect __dbc_gl_glMultiDrawArraysIndirect = NULL;
PFN_glGetnMapdv __dbc_gl_glGetnMapdv = NULL;
PFN_glInvalidateBufferSubData __dbc_gl_glInvalidateBufferSubData = NULL;
PFN_glProvokingVertex __dbc_gl_glProvokingVertex = NULL;
PFN_glGetTransformFeedbackiv __dbc_gl_glGetTransformFeedbackiv = NULL;
PFN_glEnable __dbc_gl_glEnable = NULL;
PFN_glUniform1f __dbc_gl_glUniform1f = NULL;
PFN_glGenSamplers __dbc_gl_glGenSamplers = NULL;
PFN_glProgramUniform2iv __dbc_gl_glProgramUniform2iv = NULL;
PFN_glMultiTexCoordP3ui __dbc_gl_glMultiTexCoordP3ui = NULL;
PFN_glDrawTransformFeedback __dbc_gl_glDrawTransformFeedback = NULL;
PFN_glGetnUniformiv __dbc_gl_glGetnUniformiv = NULL;
PFN_glDetachShader __dbc_gl_glDetachShader = NULL;
PFN_glTexParameterfv __dbc_gl_glTexParameterfv = NULL;
PFN_glBlendColor __dbc_gl_glBlendColor = NULL;
PFN_glColorMaski __dbc_gl_glColorMaski = NULL;
PFN_glResumeTransformFeedback __dbc_gl_glResumeTransformFeedback = NULL;
PFN_glEndQueryIndexed __dbc_gl_glEndQueryIndexed = NULL;
PFN_glActiveShaderProgram __dbc_gl_glActiveShaderProgram = NULL;
PFN_glInvalidateFramebuffer __dbc_gl_glInvalidateFramebuffer = NULL;
PFN_glDeleteBuffers __dbc_gl_glDeleteBuffers = NULL;
PFN_glBindFragDataLocationIndexed __dbc_gl_glBindFragDataLocationIndexed = NULL;
PFN_glClearStencil __dbc_gl_glClearStencil = NULL;
PFN_glVertexAttribI2i __dbc_gl_glVertexAttribI2i = NULL;
PFN_glProgramUniformMatrix4x2dv __dbc_gl_glProgramUniformMatrix4x2dv = NULL;
PFN_glVertexAttrib3sv __dbc_gl_glVertexAttrib3sv = NULL;
PFN_glVertexAttrib4d __dbc_gl_glVertexAttrib4d = NULL;
PFN_glGetnSeparableFilter __dbc_gl_glGetnSeparableFilter = NULL;
PFN_glFenceSync __dbc_gl_glFenceSync = NULL;
PFN_glDrawElementsIndirect __dbc_gl_glDrawElementsIndirect = NULL;
PFN_glUniform2d __dbc_gl_glUniform2d = NULL;
PFN_glInvalidateBufferData __dbc_gl_glInvalidateBufferData = NULL;
PFN_glMultiTexCoordP3uiv __dbc_gl_glMultiTexCoordP3uiv = NULL;
PFN_glMultiDrawElementsIndirect __dbc_gl_glMultiDrawElementsIndirect = NULL;
PFN_glTransformFeedbackBufferBase __dbc_gl_glTransformFeedbackBufferBase = NULL;
PFN_glGetProgramResourceiv __dbc_gl_glGetProgramResourceiv = NULL;
PFN_glClearTexImage __dbc_gl_glClearTexImage = NULL;
PFN_glProgramUniform3ui __dbc_gl_glProgramUniform3ui = NULL;
PFN_glTexParameteri __dbc_gl_glTexParameteri = NULL;
PFN_glProgramUniform3f __dbc_gl_glProgramUniform3f = NULL;
PFN_glUniform1fv __dbc_gl_glUniform1fv = NULL;
PFN_glVertexAttribIPointer __dbc_gl_glVertexAttribIPointer = NULL;
PFN_glUniformMatrix3x4dv __dbc_gl_glUniformMatrix3x4dv = NULL;
PFN_glProgramUniform2dv __dbc_gl_glProgramUniform2dv = NULL;
PFN_glInvalidateNamedFramebufferData __dbc_gl_glInvalidateNamedFramebufferData = NULL;
PFN_glGenFramebuffers __dbc_gl_glGenFramebuffers = NULL;
PFN_glGetActiveSubroutineName __dbc_gl_glGetActiveSubroutineName = NULL;
PFN_glDrawTransformFeedbackInstanced __dbc_gl_glDrawTransformFeedbackInstanced = NULL;
PFN_glDispatchComputeIndirect __dbc_gl_glDispatchComputeIndirect = NULL;
PFN_glEndTransformFeedback __dbc_gl_glEndTransformFeedback = NULL;
PFN_glDrawElementsInstanced __dbc_gl_glDrawElementsInstanced = NULL;
PFN_glGetProgramBinary __dbc_gl_glGetProgramBinary = NULL;
PFN_glGetnMapfv __dbc_gl_glGetnMapfv = NULL;
PFN_glVertexAttrib3dv __dbc_gl_glVertexAttrib3dv = NULL;
PFN_glUniform2dv __dbc_gl_glUniform2dv = NULL;
PFN_glCopyTexSubImage3D __dbc_gl_glCopyTexSubImage3D = NULL;
PFN_glMultiTexCoordP4ui __dbc_gl_glMultiTexCoordP4ui = NULL;
PFN_glDisable __dbc_gl_glDisable = NULL;
PFN_glMemoryBarrier __dbc_gl_glMemoryBarrier = NULL;
PFN_glTransformFeedbackBufferRange __dbc_gl_glTransformFeedbackBufferRange = NULL;
PFN_glGetUniformBlockIndex __dbc_gl_glGetUniformBlockIndex = NULL;
PFN_glProgramUniformMatrix2x4dv __dbc_gl_glProgramUniformMatrix2x4dv = NULL;
PFN_glViewportIndexedfv __dbc_gl_glViewportIndexedfv = NULL;
PFN_glDrawArrays __dbc_gl_glDrawArrays = NULL;
PFN_glDepthFunc __dbc_gl_glDepthFunc = NULL;
PFN_glIsFramebuffer __dbc_gl_glIsFramebuffer = NULL;
PFN_glTexStorage3DMultisample __dbc_gl_glTexStorage3DMultisample = NULL;
PFN_glPushDebugGroup __dbc_gl_glPushDebugGroup = NULL;
PFN_glTexParameteriv __dbc_gl_glTexParameteriv = NULL;
PFN_glGetVertexAttribdv __dbc_gl_glGetVertexAttribdv = NULL;
PFN_glProgramUniform2ui __dbc_gl_glProgramUniform2ui = NULL;
PFN_glMemoryBarrierByRegion __dbc_gl_glMemoryBarrierByRegion = NULL;
PFN_glGetSamplerParameterIiv __dbc_gl_glGetSamplerParameterIiv = NULL;
PFN_glActiveTexture __dbc_gl_glActiveTexture = NULL;
PFN_glScissorIndexed __dbc_gl_glScissorIndexed = NULL;
PFN_glInvalidateNamedFramebufferSubData __dbc_gl_glInvalidateNamedFramebufferSubData = NULL;
PFN_glCopyTextureSubImage2D __dbc_gl_glCopyTextureSubImage2D = NULL;
PFN_glGenTextures __dbc_gl_glGenTextures = NULL;
PFN_glUniformMatrix3x4fv __dbc_gl_glUniformMatrix3x4fv = NULL;
PFN_glFramebufferParameteri __dbc_gl_glFramebufferParameteri = NULL;
PFN_glUniform2f __dbc_gl_glUniform2f = NULL;
PFN_glVertexAttribI2iv __dbc_gl_glVertexAttribI2iv = NULL;
PFN_glVertexAttribBinding __dbc_gl_glVertexAttribBinding = NULL;
PFN_glDepthMask __dbc_gl_glDepthMask = NULL;
PFN_glMultiTexCoordP4uiv __dbc_gl_glMultiTexCoordP4uiv = NULL;
PFN_glGetVertexArrayiv __dbc_gl_glGetVertexArrayiv = NULL;
PFN_glCompressedTextureSubImage2D __dbc_gl_glCompressedTextureSubImage2D = NULL;
PFN_glUniform3iv __dbc_gl_glUniform3iv = NULL;
PFN_glVertexAttrib4Nbv __dbc_gl_glVertexAttrib4Nbv = NULL;
PFN_glGetActiveSubroutineUniformName __dbc_gl_glGetActiveSubroutineUniformName = NULL;
PFN_glGetProgramStageiv __dbc_gl_glGetProgramStageiv = NULL;
PFN_glDepthRange __dbc_gl_glDepthRange = NULL;
PFN_glUniform1i __dbc_gl_glUniform1i = NULL;
PFN_glVertexAttribDivisor __dbc_gl_glVertexAttribDivisor = NULL;
PFN_glProgramUniformMatrix4x2fv __dbc_gl_glProgramUniformMatrix4x2fv = NULL;
PFN_glBindFramebuffer __dbc_gl_glBindFramebuffer = NULL;
PFN_glGetUniformIndices __dbc_gl_glGetUniformIndices = NULL;
PFN_glFinish __dbc_gl_glFinish = NULL;
PFN_glProgramUniform1iv __dbc_gl_glProgramUniform1iv = NULL;
PFN_glProgramUniform2f __dbc_gl_glProgramUniform2f = NULL;
PFN_glClearTexSubImage __dbc_gl_glClearTexSubImage = NULL;
PFN_glGetObjectPtrLabel __dbc_gl_glGetObjectPtrLabel = NULL;
PFN_glUniform2uiv __dbc_gl_glUniform2uiv = NULL;
PFN_glGetnMapiv __dbc_gl_glGetnMapiv = NULL;
PFN_glBlendEquation __dbc_gl_glBlendEquation = NULL;
PFN_glVertexAttribI2ui __dbc_gl_glVertexAttribI2ui = NULL;
PFN_glDrawArraysIndirect __dbc_gl_glDrawArraysIndirect = NULL;
PFN_glGenTransformFeedbacks __dbc_gl_glGenTransformFeedbacks = NULL;
PFN_glProgramUniform3fv __dbc_gl_glProgramUniform3fv = NULL;
PFN_glVertexAttribL1d __dbc_gl_glVertexAttribL1d = NULL;
PFN_glVertexAttrib3f __dbc_gl_glVertexAttrib3f = NULL;
PFN_glEnableVertexArrayAttrib __dbc_gl_glEnableVertexArrayAttrib = NULL;
PFN_glMinSampleShading __dbc_gl_glMinSampleShading = NULL;
PFN_glInvalidateSubFramebuffer __dbc_gl_glInvalidateSubFramebuffer = NULL;
PFN_glGetnTexImage __dbc_gl_glGetnTexImage = NULL;
PFN_glLineWidth __dbc_gl_glLineWidth = NULL;
PFN_glPopDebugGroup __dbc_gl_glPopDebugGroup = NULL;
PFN_glDrawTransformFeedbackStream __dbc_gl_glDrawTransformFeedbackStream = NULL;
PFN_glUniform2fv __dbc_gl_glUniform2fv = NULL;
PFN_glVertexAttrib4Niv __dbc_gl_glVertexAttrib4Niv = NULL;
PFN_glObjectLabel __dbc_gl_glObjectLabel = NULL;
PFN_glDeleteFramebuffers __dbc_gl_glDeleteFramebuffers = NULL;
PFN_glTransformFeedbackVaryings __dbc_gl_glTransformFeedbackVaryings = NULL;
PFN_glDrawArraysInstanced __dbc_gl_glDrawArraysInstanced = NULL;
PFN_glProgramUniform1d __dbc_gl_glProgramUniform1d = NULL;
PFN_glGetNamedRenderbufferParameteriv __dbc_gl_glGetNamedRenderbufferParameteriv = NULL;
PFN_glGetUniformLocation __dbc_gl_glGetUniformLocation = NULL;
PFN_glGetActiveSubroutineUniformiv __dbc_gl_glGetActiveSubroutineUniformiv = NULL;
PFN_glProgramUniformMatrix2x4fv __dbc_gl_glProgramUniformMatrix2x4fv = NULL;
PFN_glPrimitiveRestartIndex __dbc_gl_glPrimitiveRestartIndex = NULL;
PFN_glUniform3ui __dbc_gl_glUniform3ui = NULL;
PFN_glUniformMatrix4dv __dbc_gl_glUniformMatrix4dv = NULL;
PFN_glGetAttachedShaders __dbc_gl_glGetAttachedShaders = NULL;
PFN_glFramebufferRenderbuffer __dbc_gl_glFramebufferRenderbuffer = NULL;
PFN_glVertexAttrib4dv __dbc_gl_glVertexAttrib4dv = NULL;
PFN_glVertexArrayVertexBuffer __dbc_gl_glVertexArrayVertexBuffer = NULL;
PFN_glDispatchCompute __dbc_gl_glDispatchCompute = NULL;
PFN_glBlitNamedFramebuffer __dbc_gl_glBlitNamedFramebuffer = NULL;
PFN_glGetVertexAttribfv __dbc_gl_glGetVertexAttribfv = NULL;
PFN_glColorP3ui __dbc_gl_glColorP3ui = NULL;
PFN_glDrawTransformFeedbackStreamInstanced __dbc_gl_glDrawTransformFeedbackStreamInstanced = NULL;
PFN_glCompressedTexSubImage1D __dbc_gl_glCompressedTexSubImage1D = NULL;
PFN_glVertexAttribL1dv __dbc_gl_glVertexAttribL1dv = NULL;
PFN_glGenVertexArrays __dbc_gl_glGenVertexArrays = NULL;
PFN_glGetSamplerParameterIuiv __dbc_gl_glGetSamplerParameterIuiv = NULL;
PFN_glGetVertexAttribIiv __dbc_gl_glGetVertexAttribIiv = NULL;
PFN_glBindImageTexture __dbc_gl_glBindImageTexture = NULL;
PFN_glSampleCoverage __dbc_gl_glSampleCoverage = NULL;
PFN_glLinkProgram __dbc_gl_glLinkProgram = NULL;
PFN_glUniform3d __dbc_gl_glUniform3d = NULL;
PFN_glDrawElementsInstancedBaseInstance __dbc_gl_glDrawElementsInstancedBaseInstance = NULL;
PFN_glGetnUniformuiv __dbc_gl_glGetnUniformuiv = NULL;
PFN_glLogicOp __dbc_gl_glLogicOp = NULL;
PFN_glNormalP3ui __dbc_gl_glNormalP3ui = NULL;
PFN_glSecondaryColorP3ui __dbc_gl_glSecondaryColorP3ui = NULL;
PFN_glGetDoublei_v __dbc_gl_glGetDoublei_v = NULL;
PFN_glTexSubImage1D __dbc_gl_glTexSubImage1D = NULL;
PFN_glVertexAttrib4Nsv __dbc_gl_glVertexAttrib4Nsv = NULL;
PFN_glColorP3uiv __dbc_gl_glColorP3uiv = NULL;
PFN_glProgramUniform1ui __dbc_gl_glProgramUniform1ui = NULL;
PFN_glProgramUniform2fv __dbc_gl_glProgramUniform2fv = NULL;
PFN_glUniformMatrix4fv __dbc_gl_glUniformMatrix4fv = NULL;
PFN_glVertexAttribI2uiv __dbc_gl_glVertexAttribI2uiv = NULL;
PFN_glQueryCounter __dbc_gl_glQueryCounter = NULL;
PFN_glGetAttribLocation __dbc_gl_glGetAttribLocation = NULL;
PFN_glGetnMinmax __dbc_gl_glGetnMinmax = NULL;
PFN_glGetActiveUniform __dbc_gl_glGetActiveUniform = NULL;
PFN_glInvalidateTexImage __dbc_gl_glInvalidateTexImage = NULL;
PFN_glDisableVertexArrayAttrib __dbc_gl_glDisableVertexArrayAttrib = NULL;
PFN_glFlush __dbc_gl_glFlush = NULL;
PFN_glBlendEquationSeparate __dbc_gl_glBlendEquationSeparate = NULL;
PFN_glUniform2i __dbc_gl_glUniform2i = NULL;
PFN_glProgramUniform3i __dbc_gl_glProgramUniform3i = NULL;
PFN_glProgramUniformMatrix4x3dv __dbc_gl_glProgramUniformMatrix4x3dv = NULL;
PFN_glNormalP3uiv __dbc_gl_glNormalP3uiv = NULL;
PFN_glSecondaryColorP3uiv __dbc_gl_glSecondaryColorP3uiv = NULL;
PFN_glProgramUniform1dv __dbc_gl_glProgramUniform1dv = NULL;
PFN_glVertexArrayVertexBuffers __dbc_gl_glVertexArrayVertexBuffers = NULL;
PFN_glPatchParameterfv __dbc_gl_glPatchParameterfv = NULL;
PFN_glScissorIndexedv __dbc_gl_glScissorIndexedv = NULL;
PFN_glFlushMappedBufferRange __dbc_gl_glFlushMappedBufferRange = NULL;
PFN_glColorP4ui __dbc_gl_glColorP4ui = NULL;
PFN_glDepthRangeArrayv __dbc_gl_glDepthRangeArrayv = NULL;
PFN_glCopyTextureSubImage3D __dbc_gl_glCopyTextureSubImage3D = NULL;
PFN_glObjectPtrLabel __dbc_gl_glObjectPtrLabel = NULL;
PFN_glUniform3dv __dbc_gl_glUniform3dv = NULL;
PFN_glInvalidateTexSubImage __dbc_gl_glInvalidateTexSubImage = NULL;
PFN_glGetProgramiv __dbc_gl_glGetProgramiv = NULL;
PFN_glEnableVertexAttribArray __dbc_gl_glEnableVertexAttribArray = NULL;
PFN_glGetUniformSubroutineuiv __dbc_gl_glGetUniformSubroutineuiv = NULL;
PFN_glGenProgramPipelines __dbc_gl_glGenProgramPipelines = NULL;
PFN_glVertexAttribFormat __dbc_gl_glVertexAttribFormat = NULL;
PFN_glPatchParameteri __dbc_gl_glPatchParameteri = NULL;
PFN_glGetnUniformdv __dbc_gl_glGetnUniformdv = NULL;
PFN_glVertexAttrib4Nub __dbc_gl_glVertexAttrib4Nub = NULL;
PFN_glColorP4uiv __dbc_gl_glColorP4uiv = NULL;
PFN_glVertexAttrib4f __dbc_gl_glVertexAttrib4f = NULL;
PFN_glVertexAttribI3i __dbc_gl_glVertexAttribI3i = NULL;
PFN_glTexStorage1D __dbc_gl_glTexStorage1D = NULL;
PFN_glGetVertexAttribIuiv __dbc_gl_glGetVertexAttribIuiv = NULL;
PFN_glDepthRangeIndexed __dbc_gl_glDepthRangeIndexed = NULL;
PFN_glGetDoublev __dbc_gl_glGetDoublev = NULL;
PFN_glCompressedTextureSubImage3D __dbc_gl_glCompressedTextureSubImage3D = NULL;
PFN_glUniform3f __dbc_gl_glUniform3f = NULL;
PFN_glUniform1iv __dbc_gl_glUniform1iv = NULL;
PFN_glProgramUniformMatrix3dv __dbc_gl_glProgramUniformMatrix3dv = NULL;
PFN_glVertexAttrib3fv __dbc_gl_glVertexAttrib3fv = NULL;
PFN_glFramebufferTextureLayer __dbc_gl_glFramebufferTextureLayer = NULL;
PFN_glGetUniformdv __dbc_gl_glGetUniformdv = NULL;
PFN_glGetProgramInfoLog __dbc_gl_glGetProgramInfoLog = NULL;
PFN_glEnablei __dbc_gl_glEnablei = NULL;
PFN_glGenerateMipmap __dbc_gl_glGenerateMipmap = NULL;
PFN_glProgramUniform2i __dbc_gl_glProgramUniform2i = NULL;
PFN_glGetVertexAttribiv __dbc_gl_glGetVertexAttribiv = NULL;
PFN_glUniformMatrix4x2dv __dbc_gl_glUniformMatrix4x2dv = NULL;
PFN_glDrawArraysInstancedBaseInstance __dbc_gl_glDrawArraysInstancedBaseInstance = NULL;
PFN_glProgramUniform3dv __dbc_gl_glProgramUniform3dv = NULL;
PFN_glGetBooleani_v __dbc_gl_glGetBooleani_v = NULL;
PFN_glTexParameterIiv __dbc_gl_glTexParameterIiv = NULL;
PFN_glGetSamplerParameterfv __dbc_gl_glGetSamplerParameterfv = NULL;
PFN_glProgramUniform1f __dbc_gl_glProgramUniform1f = NULL;
PFN_glGetUniformfv __dbc_gl_glGetUniformfv = NULL;
PFN_glDrawElementsInstancedBaseVertex __dbc_gl_glDrawElementsInstancedBaseVertex = NULL;
PFN_glDisableVertexAttribArray __dbc_gl_glDisableVertexAttribArray = NULL;
PFN_glProgramUniform3uiv __dbc_gl_glProgramUniform3uiv = NULL;
PFN_glGetnPixelMapfv __dbc_gl_glGetnPixelMapfv = NULL;
PFN_glProgramBinary __dbc_gl_glProgramBinary = NULL;
PFN_glProgramUniform2uiv __dbc_gl_glProgramUniform2uiv = NULL;
PFN_glProgramUniformMatrix4x3fv __dbc_gl_glProgramUniformMatrix4x3fv = NULL;
PFN_glBindImageTextures __dbc_gl_glBindImageTextures = NULL;
PFN_glWaitSync __dbc_gl_glWaitSync = NULL;
PFN_glGetProgramInterfaceiv __dbc_gl_glGetProgramInterfaceiv = NULL;
PFN_glIsBuffer __dbc_gl_glIsBuffer = NULL;
PFN_glCompressedTexSubImage2D __dbc_gl_glCompressedTexSubImage2D = NULL;
PFN_glUniformMatrix4x2fv __dbc_gl_glUniformMatrix4x2fv = NULL;
PFN_glGetVertexAttribLdv __dbc_gl_glGetVertexAttribLdv = NULL;
PFN_glGetnUniformfv __dbc_gl_glGetnUniformfv = NULL;
PFN_glGetBooleanv __dbc_gl_glGetBooleanv = NULL;
PFN_glUniform1ui __dbc_gl_glUniform1ui = NULL;
PFN_glGetSamplerParameteriv __dbc_gl_glGetSamplerParameteriv = NULL;
PFN_glTexSubImage2D __dbc_gl_glTexSubImage2D = NULL;
PFN_glVertexAttrib1d __dbc_gl_glVertexAttrib1d = NULL;
PFN_glTexStorage2D __dbc_gl_glTexStorage2D = NULL;
PFN_glVertexAttribI1i __dbc_gl_glVertexAttribI1i = NULL;
PFN_glGetActiveUniformBlockName __dbc_gl_glGetActiveUniformBlockName = NULL;
PFN_glVertexAttribI3iv __dbc_gl_glVertexAttribI3iv = NULL;
PFN_glBlendEquationSeparatei __dbc_gl_glBlendEquationSeparatei = NULL;
PFN_glFlushMappedNamedBufferRange __dbc_gl_glFlushMappedNamedBufferRange = NULL;
PFN_glGetQueryBufferObjecti64v __dbc_gl_glGetQueryBufferObjecti64v = NULL;
PFN_glGenQueries __dbc_gl_glGenQueries = NULL;
PFN_glUniform3fv __dbc_gl_glUniform3fv = NULL;
PFN_glVertexAttrib4Nubv __dbc_gl_glVertexAttrib4Nubv = NULL;
PFN_glMultiDrawElements __dbc_gl_glMultiDrawElements = NULL;
PFN_glBufferData __dbc_gl_glBufferData = NULL;
PFN_glDisablei __dbc_gl_glDisablei = NULL;
PFN_glGetBufferParameteri64v __dbc_gl_glGetBufferParameteri64v = NULL;
PFN_glGetError __dbc_gl_glGetError = NULL;
PFN_glProgramUniform1fv __dbc_gl_glProgramUniform1fv = NULL;
PFN_glProgramUniformMatrix3fv __dbc_gl_glProgramUniformMatrix3fv = NULL;
PFN_glDrawElementsInstancedBaseVertexBaseInstance __dbc_gl_glDrawElementsInstancedBaseVertexBaseInstance = NULL;
PFN_glGenerateTextureMipmap __dbc_gl_glGenerateTextureMipmap = NULL;
PFN_glDrawElements __dbc_gl_glDrawElements = NULL;
PFN_glGetnPixelMapuiv __dbc_gl_glGetnPixelMapuiv = NULL;
PFN_glVertexAttribL2d __dbc_gl_glVertexAttribL2d = NULL;
PFN_glProgramParameteri __dbc_gl_glProgramParameteri = NULL;
PFN_glGetQueryBufferObjectiv __dbc_gl_glGetQueryBufferObjectiv = NULL;
PFN_glUniform3uiv __dbc_gl_glUniform3uiv = NULL;
PFN_glReleaseShaderCompiler __dbc_gl_glReleaseShaderCompiler = NULL;
PFN_glGetBufferParameteriv __dbc_gl_glGetBufferParameteriv = NULL;
PFN_glVertexAttribI3ui __dbc_gl_glVertexAttribI3ui = NULL;
PFN_glGetActiveUniformBlockiv __dbc_gl_glGetActiveUniformBlockiv = NULL;
PFN_glVertexAttribI1iv __dbc_gl_glVertexAttribI1iv = NULL;
PFN_glMultiDrawElementsBaseVertex __dbc_gl_glMultiDrawElementsBaseVertex = NULL;
PFN_glProgramUniform4d __dbc_gl_glProgramUniform4d = NULL;
PFN_glPixelStoref __dbc_gl_glPixelStoref = NULL;
PFN_glProgramUniform4uiv __dbc_gl_glProgramUniform4uiv = NULL;
PFN_glCheckNamedFramebufferStatus __dbc_gl_glCheckNamedFramebufferStatus = NULL;
PFN_glSampleMaski __dbc_gl_glSampleMaski = NULL;
PFN_glTexImage2D __dbc_gl_glTexImage2D = NULL;
PFN_glCreateShader __dbc_gl_glCreateShader = NULL;
PFN_glVertexAttrib4fv __dbc_gl_glVertexAttrib4fv = NULL;
PFN_glVertexAttribP3ui __dbc_gl_glVertexAttribP3ui = NULL;
PFN_glUniformMatrix4x3dv __dbc_gl_glUniformMatrix4x3dv = NULL;
PFN_glVertexP2uiv __dbc_gl_glVertexP2uiv = NULL;
PFN_glUniform4iv __dbc_gl_glUniform4iv = NULL;
PFN_glTexBuffer __dbc_gl_glTexBuffer = NULL;
PFN_glPointParameterf __dbc_gl_glPointParameterf = NULL;
PFN_glIsProgram __dbc_gl_glIsProgram = NULL;
PFN_glClientWaitSync __dbc_gl_glClientWaitSync = NULL;
PFN_glGetSubroutineUniformLocation __dbc_gl_glGetSubroutineUniformLocation = NULL;
PFN_glVertexAttrib1dv __dbc_gl_glVertexAttrib1dv = NULL;
PFN_glGetTextureParameterfv __dbc_gl_glGetTextureParameterfv = NULL;
PFN_glVertexAttribL4dv __dbc_gl_glVertexAttribL4dv = NULL;
PFN_glTextureParameterIiv __dbc_gl_glTextureParameterIiv = NULL;
PFN_glPixelStorei __dbc_gl_glPixelStorei = NULL;
PFN_glGetQueryBufferObjectui64v __dbc_gl_glGetQueryBufferObjectui64v = NULL;
PFN_glGetTexImage __dbc_gl_glGetTexImage = NULL;
PFN_glRenderbufferStorage __dbc_gl_glRenderbufferStorage = NULL;
PFN_glGetMultisamplefv __dbc_gl_glGetMultisamplefv = NULL;
PFN_glVertexP3ui __dbc_gl_glVertexP3ui = NULL;
PFN_glDeleteProgram __dbc_gl_glDeleteProgram = NULL;
PFN_glVertexAttribL2dv __dbc_gl_glVertexAttribL2dv = NULL;
PFN_glTextureSubImage2D __dbc_gl_glTextureSubImage2D = NULL;
PFN_glMapBufferRange __dbc_gl_glMapBufferRange = NULL;
PFN_glHint __dbc_gl_glHint = NULL;
PFN_glGetUniformiv __dbc_gl_glGetUniformiv = NULL;
PFN_glUniformMatrix4x3fv __dbc_gl_glUniformMatrix4x3fv = NULL;
PFN_glVertexAttribP3uiv __dbc_gl_glVertexAttribP3uiv = NULL;
PFN_glCopyNamedBufferSubData __dbc_gl_glCopyNamedBufferSubData = NULL;
PFN_glGetCompressedTextureImage __dbc_gl_glGetCompressedTextureImage = NULL;
PFN_glGetSynciv __dbc_gl_glGetSynciv = NULL;
PFN_glUniform4d __dbc_gl_glUniform4d = NULL;
PFN_glClampColor __dbc_gl_glClampColor = NULL;
PFN_glVertexP3uiv __dbc_gl_glVertexP3uiv = NULL;
PFN_glNamedRenderbufferStorageMultisample __dbc_gl_glNamedRenderbufferStorageMultisample = NULL;
PFN_glDeleteProgramPipelines __dbc_gl_glDeleteProgramPipelines = NULL;
PFN_glVertexAttrib2dv __dbc_gl_glVertexAttrib2dv = NULL;
PFN_glSamplerParameterIiv __dbc_gl_glSamplerParameterIiv = NULL;
PFN_glBindAttribLocation __dbc_gl_glBindAttribLocation = NULL;
PFN_glProgramUniformMatrix3x2dv __dbc_gl_glProgramUniformMatrix3x2dv = NULL;
PFN_glGetQueryBufferObjectuiv __dbc_gl_glGetQueryBufferObjectuiv = NULL;
PFN_glCreateShaderProgramv __dbc_gl_glCreateShaderProgramv = NULL;
PFN_glTextureStorage2D __dbc_gl_glTextureStorage2D = NULL;
PFN_glShaderSource __dbc_gl_glShaderSource = NULL;
PFN_glVertexAttribI3uiv __dbc_gl_glVertexAttribI3uiv = NULL;
PFN_glGetIntegeri_v __dbc_gl_glGetIntegeri_v = NULL;
PFN_glUniform4ui __dbc_gl_glUniform4ui = NULL;
PFN_glGetTexLevelParameterfv __dbc_gl_glGetTexLevelParameterfv = NULL;
PFN_glVertexP4ui __dbc_gl_glVertexP4ui = NULL;
PFN_glIsProgramPipeline __dbc_gl_glIsProgramPipeline = NULL;
PFN_glVertexAttribP4ui __dbc_gl_glVertexAttribP4ui = NULL;
PFN_glClipControl __dbc_gl_glClipControl = NULL;
PFN_glTexImage2DMultisample __dbc_gl_glTexImage2DMultisample = NULL;
PFN_glBlendEquationi __dbc_gl_glBlendEquationi = NULL;
PFN_glGetTextureParameteriv __dbc_gl_glGetTextureParameteriv = NULL;
PFN_glGetBufferPointerv __dbc_gl_glGetBufferPointerv = NULL;
PFN_glFramebufferTexture __dbc_gl_glFramebufferTexture = NULL;
PFN_glGetNamedBufferParameteri64v __dbc_gl_glGetNamedBufferParameteri64v = NULL;
PFN_glTextureParameterIuiv __dbc_gl_glTextureParameterIuiv = NULL;
PFN_glUniform4dv __dbc_gl_glUniform4dv = NULL;
PFN_glUniformMatrix2dv __dbc_gl_glUniformMatrix2dv = NULL;
PFN_glVertexAttrib1f __dbc_gl_glVertexAttrib1f = NULL;
PFN_glProgramUniform4dv __dbc_gl_glProgramUniform4dv = NULL;
PFN_glVertexP4uiv __dbc_gl_glVertexP4uiv = NULL;
PFN_glGetTextureImage __dbc_gl_glGetTextureImage = NULL;
PFN_glVertexArrayAttribBinding __dbc_gl_glVertexArrayAttribBinding = NULL;
PFN_glBindProgramPipeline __dbc_gl_glBindProgramPipeline = NULL;
PFN_glClear __dbc_gl_glClear = NULL;
PFN_glGetQueryIndexediv __dbc_gl_glGetQueryIndexediv = NULL;
PFN_glNamedFramebufferDrawBuffer __dbc_gl_glNamedFramebufferDrawBuffer = NULL;
PFN_glIsQuery __dbc_gl_glIsQuery = NULL;
PFN_glGetFramebufferAttachmentParameteriv __dbc_gl_glGetFramebufferAttachmentParameteriv = NULL;
PFN_glRenderbufferStorageMultisample __dbc_gl_glRenderbufferStorageMultisample = NULL;
PFN_glUniform1dv __dbc_gl_glUniform1dv = NULL;
PFN_glPointParameterfv __dbc_gl_glPointParameterfv = NULL;
PFN_glGetTexLevelParameteriv __dbc_gl_glGetTexLevelParameteriv = NULL;
PFN_glVertexAttribI4bv __dbc_gl_glVertexAttribI4bv = NULL;
PFN_glVertexAttribP4uiv __dbc_gl_glVertexAttribP4uiv = NULL;
PFN_glGetCompressedTextureSubImage __dbc_gl_glGetCompressedTextureSubImage = NULL;
PFN_glClearDepth __dbc_gl_glClearDepth = NULL;
PFN_glUniform4f __dbc_gl_glUniform4f = NULL;
PFN_glUniformSubroutinesuiv __dbc_gl_glUniformSubroutinesuiv = NULL;
PFN_glGetNamedBufferParameteriv __dbc_gl_glGetNamedBufferParameteriv = NULL;
PFN_glBindBuffer __dbc_gl_glBindBuffer = NULL;
PFN_glFramebufferTexture1D __dbc_gl_glFramebufferTexture1D = NULL;
PFN_glBlendFunci __dbc_gl_glBlendFunci = NULL;
PFN_glUniformMatrix2fv __dbc_gl_glUniformMatrix2fv = NULL;
PFN_glNamedBufferData __dbc_gl_glNamedBufferData = NULL;
PFN_glNamedFramebufferDrawBuffers __dbc_gl_glNamedFramebufferDrawBuffers = NULL;
PFN_glVertexArrayAttribFormat __dbc_gl_glVertexArrayAttribFormat = NULL;
PFN_glBindRenderbuffer __dbc_gl_glBindRenderbuffer = NULL;
PFN_glProgramUniform4iv __dbc_gl_glProgramUniform4iv = NULL;
PFN_glGetShaderInfoLog __dbc_gl_glGetShaderInfoLog = NULL;
PFN_glVertexAttrib2f __dbc_gl_glVertexAttrib2f = NULL;
PFN_glTexBufferRange __dbc_gl_glTexBufferRange = NULL;
PFN_glGetQueryObjecti64v __dbc_gl_glGetQueryObjecti64v = NULL;
PFN_glBufferStorage __dbc_gl_glBufferStorage = NULL;
PFN_glShaderStorageBlockBinding __dbc_gl_glShaderStorageBlockBinding = NULL;
PFN_glDeleteQueries __dbc_gl_glDeleteQueries = NULL;
PFN_glVertexAttrib4iv __dbc_gl_glVertexAttrib4iv = NULL;
PFN_glSamplerParameterIuiv __dbc_gl_glSamplerParameterIuiv = NULL;
PFN_glClearDepthf __dbc_gl_glClearDepthf = NULL;
PFN_glProgramUniformMatrix3x2fv __dbc_gl_glProgramUniformMatrix3x2fv = NULL;
PFN_glTextureParameterf __dbc_gl_glTextureParameterf = NULL;
PFN_glCopyTexImage1D __dbc_gl_glCopyTexImage1D = NULL;
PFN_glVertexAttribI4i __dbc_gl_glVertexAttribI4i = NULL;
PFN_glDebugMessageInsert __dbc_gl_glDebugMessageInsert = NULL;
PFN_glNamedFramebufferParameteri __dbc_gl_glNamedFramebufferParameteri = NULL;
PFN_glTextureStorage2DMultisample __dbc_gl_glTextureStorage2DMultisample = NULL;
PFN_glIsRenderbuffer __dbc_gl_glIsRenderbuffer = NULL;
PFN_glProgramUniform4f __dbc_gl_glProgramUniform4f = NULL;
PFN_glGetFloati_v __dbc_gl_glGetFloati_v = NULL;
PFN_glGetBufferSubData __dbc_gl_glGetBufferSubData = NULL;
PFN_glBindBufferBase __dbc_gl_glBindBufferBase = NULL;
PFN_glVertexAttrib1fv __dbc_gl_glVertexAttrib1fv = NULL;
PFN_glGetUniformuiv __dbc_gl_glGetUniformuiv = NULL;
PFN_glGetShaderPrecisionFormat __dbc_gl_glGetShaderPrecisionFormat = NULL;
PFN_glBlendFunc __dbc_gl_glBlendFunc = NULL;
PFN_glGetIntegerv __dbc_gl_glGetIntegerv = NULL;
PFN_glVertexAttribPointer __dbc_gl_glVertexAttribPointer = NULL;
PFN_glVertexArrayAttribIFormat __dbc_gl_glVertexArrayAttribIFormat = NULL;
PFN_glVertexAttribL3d __dbc_gl_glVertexAttribL3d = NULL;
PFN_glCreateTextures __dbc_gl_glCreateTextures = NULL;
PFN_glTextureSubImage3D __dbc_gl_glTextureSubImage3D = NULL;
PFN_glTexImage3D __dbc_gl_glTexImage3D = NULL;
PFN_glGetTexParameterIiv __dbc_gl_glGetTexParameterIiv = NULL;
PFN_glClearBufferData __dbc_gl_glClearBufferData = NULL;
PFN_glVertexAttribLFormat __dbc_gl_glVertexAttribLFormat = NULL;
PFN_glCopyBufferSubData __dbc_gl_glCopyBufferSubData = NULL;
PFN_glGetTextureLevelParameterfv __dbc_gl_glGetTextureLevelParameterfv = NULL;
PFN_glVertexAttrib4s __dbc_gl_glVertexAttrib4s = NULL;
PFN_glCopyImageSubData __dbc_gl_glCopyImageSubData = NULL;
PFN_glBindSampler __dbc_gl_glBindSampler = NULL;
PFN_glUniformMatrix2x3dv __dbc_gl_glUniformMatrix2x3dv = NULL;
PFN_glUnmapBuffer __dbc_gl_glUnmapBuffer = NULL;
PFN_glAttachShader __dbc_gl_glAttachShader = NULL;
PFN_glProgramUniform4ui __dbc_gl_glProgramUniform4ui = NULL;
PFN_glGetQueryObjectiv __dbc_gl_glGetQueryObjectiv = NULL;
PFN_glUniform4fv __dbc_gl_glUniform4fv = NULL;
PFN_glPointParameteri __dbc_gl_glPointParameteri = NULL;
PFN_glGetShaderSource __dbc_gl_glGetShaderSource = NULL;
PFN_glGetNamedBufferPointerv __dbc_gl_glGetNamedBufferPointerv = NULL;
PFN_glCreateTransformFeedbacks __dbc_gl_glCreateTransformFeedbacks = NULL;
PFN_glFramebufferTexture2D __dbc_gl_glFramebufferTexture2D = NULL;
PFN_glBindSamplers __dbc_gl_glBindSamplers = NULL;
PFN_glNamedFramebufferTextureLayer __dbc_gl_glNamedFramebufferTextureLayer = NULL;
PFN_glTextureParameterfv __dbc_gl_glTextureParameterfv = NULL;
PFN_glReadBuffer __dbc_gl_glReadBuffer = NULL;
PFN_glNamedFramebufferReadBuffer __dbc_gl_glNamedFramebufferReadBuffer = NULL;
PFN_glVertexArrayAttribLFormat __dbc_gl_glVertexArrayAttribLFormat = NULL;
PFN_glBlendFuncSeparate __dbc_gl_glBlendFuncSeparate = NULL;
PFN_glCreateBuffers __dbc_gl_glCreateBuffers = NULL;
PFN_glVertexAttrib2fv __dbc_gl_glVertexAttrib2fv = NULL;
PFN_glClearNamedBufferData __dbc_gl_glClearNamedBufferData = NULL;
PFN_glGetTextureSubImage __dbc_gl_glGetTextureSubImage = NULL;
PFN_glClearBufferSubData __dbc_gl_glClearBufferSubData = NULL;
PFN_glUniformMatrix2x3fv __dbc_gl_glUniformMatrix2x3fv = NULL;
PFN_glIsSampler __dbc_gl_glIsSampler = NULL;
PFN_glCreateVertexArrays __dbc_gl_glCreateVertexArrays = NULL;
PFN_glBeginConditionalRender __dbc_gl_glBeginConditionalRender = NULL;
PFN_glDeleteRenderbuffers __dbc_gl_glDeleteRenderbuffers = NULL;
PFN_glSamplerParameterf __dbc_gl_glSamplerParameterf = NULL;
PFN_glProgramUniformMatrix3x4dv __dbc_gl_glProgramUniformMatrix3x4dv = NULL;
PFN_glGetProgramPipelineInfoLog __dbc_gl_glGetProgramPipelineInfoLog = NULL;
PFN_glNamedFramebufferRenderbuffer __dbc_gl_glNamedFramebufferRenderbuffer = NULL;
PFN_glGetnColorTable __dbc_gl_glGetnColorTable = NULL;
PFN_glFrontFace __dbc_gl_glFrontFace = NULL;
PFN_glIsShader __dbc_gl_glIsShader = NULL;
PFN_glVertexAttribI4iv __dbc_gl_glVertexAttribI4iv = NULL;
PFN_glCompileShader __dbc_gl_glCompileShader = NULL;
PFN_glGetInternalformati64v __dbc_gl_glGetInternalformati64v = NULL;
PFN_glVertexAttribL3dv __dbc_gl_glVertexAttribL3dv = NULL;
PFN_glCullFace __dbc_gl_glCullFace = NULL;
PFN_glPointParameteriv __dbc_gl_glPointParameteriv = NULL;
PFN_glUnmapNamedBuffer __dbc_gl_glUnmapNamedBuffer = NULL;
PFN_glVertexAttribLPointer __dbc_gl_glVertexAttribLPointer = NULL;
PFN_glUniform4i __dbc_gl_glUniform4i = NULL;
PFN_glBlitFramebuffer __dbc_gl_glBlitFramebuffer = NULL;
PFN_glProgramUniform4fv __dbc_gl_glProgramUniform4fv = NULL;
PFN_glGetNamedBufferSubData __dbc_gl_glGetNamedBufferSubData = NULL;
PFN_glCreateFramebuffers __dbc_gl_glCreateFramebuffers = NULL;
PFN_glTextureStorage3D __dbc_gl_glTextureStorage3D = NULL;
PFN_glSamplerParameterfv __dbc_gl_glSamplerParameterfv = NULL;
PFN_glCopyTexImage2D __dbc_gl_glCopyTexImage2D = NULL;
PFN_glGetTextureLevelParameteriv __dbc_gl_glGetTextureLevelParameteriv = NULL;
PFN_glGetShaderiv __dbc_gl_glGetShaderiv = NULL;
PFN_glReadnPixels __dbc_gl_glReadnPixels = NULL;
PFN_glGetFloatv __dbc_gl_glGetFloatv = NULL;
PFN_glGetTexParameterIuiv __dbc_gl_glGetTexParameterIuiv = NULL;
PFN_glTextureParameteri __dbc_gl_glTextureParameteri = NULL;
PFN_glCompressedTexImage1D __dbc_gl_glCompressedTexImage1D = NULL;
PFN_glClearBufferfi __dbc_gl_glClearBufferfi = NULL;
PFN_glIsSync __dbc_gl_glIsSync = NULL;
PFN_glGetFramebufferParameteriv __dbc_gl_glGetFramebufferParameteriv = NULL;
PFN_glBufferSubData __dbc_gl_glBufferSubData = NULL;
PFN_glValidateProgram __dbc_gl_glValidateProgram = NULL;
PFN_glVertexAttrib1s __dbc_gl_glVertexAttrib1s = NULL;
PFN_glProgramUniformMatrix2dv __dbc_gl_glProgramUniformMatrix2dv = NULL;
PFN_glReadPixels __dbc_gl_glReadPixels = NULL;
PFN_glVertexAttribI4sv __dbc_gl_glVertexAttribI4sv = NULL;
PFN_glGetInternalformativ __dbc_gl_glGetInternalformativ = NULL;
PFN_glBindTexture __dbc_gl_glBindTexture = NULL;
PFN_glUniform4uiv __dbc_gl_glUniform4uiv = NULL;
PFN_glSamplerParameteri __dbc_gl_glSamplerParameteri = NULL;
PFN_glGetQueryObjectui64v __dbc_gl_glGetQueryObjectui64v = NULL;
PFN_glPauseTransformFeedback __dbc_gl_glPauseTransformFeedback = NULL;
PFN_glUniformMatrix2x4dv __dbc_gl_glUniformMatrix2x4dv = NULL;
PFN_glClearNamedBufferSubData __dbc_gl_glClearNamedBufferSubData = NULL;
PFN_glVertexArrayBindingDivisor __dbc_gl_glVertexArrayBindingDivisor = NULL;
PFN_glDeleteSamplers __dbc_gl_glDeleteSamplers = NULL;
PFN_glValidateProgramPipeline __dbc_gl_glValidateProgramPipeline = NULL;
PFN_glIsTexture __dbc_gl_glIsTexture = NULL;
PFN_glGetFragDataIndex __dbc_gl_glGetFragDataIndex = NULL;
PFN_glGetProgramPipelineiv __dbc_gl_glGetProgramPipelineiv = NULL;
PFN_glNamedBufferStorage __dbc_gl_glNamedBufferStorage = NULL;
PFN_glClearBufferfv __dbc_gl_glClearBufferfv = NULL;
PFN_glGetnCompressedTexImage __dbc_gl_glGetnCompressedTexImage = NULL;
PFN_glBindBufferRange __dbc_gl_glBindBufferRange = NULL;
PFN_glSamplerParameteriv __dbc_gl_glSamplerParameteriv = NULL;
PFN_glTexCoordP1ui __dbc_gl_glTexCoordP1ui = NULL;
PFN_glCreateProgram __dbc_gl_glCreateProgram = NULL;
PFN_glVertexAttrib4sv __dbc_gl_glVertexAttrib4sv = NULL;
PFN_glProgramUniformMatrix3x4fv __dbc_gl_glProgramUniformMatrix3x4fv = NULL;
PFN_glProgramUniform4i __dbc_gl_glProgramUniform4i = NULL;
PFN_glVertexAttribI4ubv __dbc_gl_glVertexAttribI4ubv = NULL;
PFN_glUniformMatrix2x4fv __dbc_gl_glUniformMatrix2x4fv = NULL;
PFN_glVertexAttribP1ui __dbc_gl_glVertexAttribP1ui = NULL;
PFN_glBindTextureUnit __dbc_gl_glBindTextureUnit = NULL;
PFN_glTexImage3DMultisample __dbc_gl_glTexImage3DMultisample = NULL;
PFN_glTextureParameteriv __dbc_gl_glTextureParameteriv = NULL;
PFN_glDebugMessageCallback __dbc_gl_glDebugMessageCallback = NULL;
PFN_glStencilFunc __dbc_gl_glStencilFunc = NULL;
PFN_glClearBufferiv __dbc_gl_glClearBufferiv = NULL;
PFN_glGetTransformFeedbackVarying __dbc_gl_glGetTransformFeedbackVarying = NULL;
PFN_glTexCoordP1uiv __dbc_gl_glTexCoordP1uiv = NULL;
PFN_glTextureView __dbc_gl_glTextureView = NULL;
PFN_glVertexAttrib2s __dbc_gl_glVertexAttrib2s = NULL;
PFN_glUniformBlockBinding __dbc_gl_glUniformBlockBinding = NULL;
PFN_glDeleteShader __dbc_gl_glDeleteShader = NULL;
PFN_glVertexBindingDivisor __dbc_gl_glVertexBindingDivisor = NULL;
PFN_glGetTextureParameterIiv __dbc_gl_glGetTextureParameterIiv = NULL;
PFN_glCreateProgramPipelines __dbc_gl_glCreateProgramPipelines = NULL;
PFN_glBeginQuery __dbc_gl_glBeginQuery = NULL;
PFN_glVertexAttrib1sv __dbc_gl_glVertexAttrib1sv = NULL;
PFN_glGetGraphicsResetStatus __dbc_gl_glGetGraphicsResetStatus = NULL;
PFN_glCopyTextureSubImage1D __dbc_gl_glCopyTextureSubImage1D = NULL;
PFN_glGetFragDataLocation __dbc_gl_glGetFragDataLocation = NULL;
PFN_glGetQueryObjectuiv __dbc_gl_glGetQueryObjectuiv = NULL;
PFN_glTexCoordP2ui __dbc_gl_glTexCoordP2ui = NULL;
PFN_glTextureStorage3DMultisample __dbc_gl_glTextureStorage3DMultisample = NULL;
PFN_glProgramUniformMatrix2fv __dbc_gl_glProgramUniformMatrix2fv = NULL;
PFN_glUseProgram __dbc_gl_glUseProgram = NULL;
PFN_glGetProgramResourceIndex __dbc_gl_glGetProgramResourceIndex = NULL;
PFN_glVertexAttribP1uiv __dbc_gl_glVertexAttribP1uiv = NULL;
PFN_glStencilFuncSeparate __dbc_gl_glStencilFuncSeparate = NULL;
PFN_glVertexAttribI4ui __dbc_gl_glVertexAttribI4ui = NULL;
PFN_glClearBufferuiv __dbc_gl_glClearBufferuiv = NULL;
PFN_glGetNamedFramebufferAttachmentParameteriv __dbc_gl_glGetNamedFramebufferAttachmentParameteriv = NULL;
PFN_glPointSize __dbc_gl_glPointSize = NULL;
PFN_glCreateQueries __dbc_gl_glCreateQueries = NULL;
PFN_glViewport __dbc_gl_glViewport = NULL;
PFN_glTexCoordP2uiv __dbc_gl_glTexCoordP2uiv = NULL;
PFN_glIsTransformFeedback __dbc_gl_glIsTransformFeedback = NULL;
PFN_glBindTextures __dbc_gl_glBindTextures = NULL;
PFN_glDeleteSync __dbc_gl_glDeleteSync = NULL;
PFN_glNamedFramebufferTexture __dbc_gl_glNamedFramebufferTexture = NULL;
PFN_glGetnConvolutionFilter __dbc_gl_glGetnConvolutionFilter = NULL;
PFN_glTextureSubImage1D __dbc_gl_glTextureSubImage1D = NULL;
PFN_glShaderBinary __dbc_gl_glShaderBinary = NULL;
PFN_glGetTexParameterfv __dbc_gl_glGetTexParameterfv = NULL;
PFN_glCompressedTexImage2D __dbc_gl_glCompressedTexImage2D = NULL;
PFN_glCopyTexSubImage1D __dbc_gl_glCopyTexSubImage1D = NULL;
PFN_glUseProgramStages __dbc_gl_glUseProgramStages = NULL;
PFN_glVertexAttribL4d __dbc_gl_glVertexAttribL4d = NULL;
PFN_glGetProgramResourceLocation __dbc_gl_glGetProgramResourceLocation = NULL;
PFN_glClearColor __dbc_gl_glClearColor = NULL;
PFN_glCheckFramebufferStatus __dbc_gl_glCheckFramebufferStatus = NULL;
PFN_glTexImage1D __dbc_gl_glTexImage1D = NULL;
PFN_glVertexAttribP2ui __dbc_gl_glVertexAttribP2ui = NULL;
PFN_glTexCoordP3ui __dbc_gl_glTexCoordP3ui = NULL;
PFN_glGetString __dbc_gl_glGetString = NULL;
PFN_glUniformMatrix3dv __dbc_gl_glUniformMatrix3dv = NULL;
PFN_glGetInteger64i_v __dbc_gl_glGetInteger64i_v = NULL;
PFN_glMapNamedBuffer __dbc_gl_glMapNamedBuffer = NULL;
PFN_glCreateRenderbuffers __dbc_gl_glCreateRenderbuffers = NULL;
PFN_glBindTransformFeedback __dbc_gl_glBindTransformFeedback = NULL;
PFN_glClearNamedFramebufferfi __dbc_gl_glClearNamedFramebufferfi = NULL;
PFN_glBlendFuncSeparatei __dbc_gl_glBlendFuncSeparatei = NULL;
PFN_glGetTextureParameterIuiv __dbc_gl_glGetTextureParameterIuiv = NULL;
PFN_glDeleteTextures __dbc_gl_glDeleteTextures = NULL;
PFN_glProgramUniformMatrix4dv __dbc_gl_glProgramUniformMatrix4dv = NULL;
PFN_glBeginQueryIndexed __dbc_gl_glBeginQueryIndexed = NULL;
PFN_glViewportArrayv __dbc_gl_glViewportArrayv = NULL;
PFN_glVertexArrayElementBuffer __dbc_gl_glVertexArrayElementBuffer = NULL;
PFN_glGetTexParameteriv __dbc_gl_glGetTexParameteriv = NULL;
PFN_glGetStringi __dbc_gl_glGetStringi = NULL;
PFN_glTexCoordP3uiv __dbc_gl_glTexCoordP3uiv = NULL;
PFN_glDebugMessageControl __dbc_gl_glDebugMessageControl = NULL;
PFN_glVertexAttrib2d __dbc_gl_glVertexAttrib2d = NULL;
PFN_glCreateSamplers __dbc_gl_glCreateSamplers = NULL;
PFN_glGetProgramResourceLocationIndex __dbc_gl_glGetProgramResourceLocationIndex = NULL;
PFN_glGetInteger64v __dbc_gl_glGetInteger64v = NULL;
PFN_glMapBuffer __dbc_gl_glMapBuffer = NULL;
PFN_glVertexAttribP2uiv __dbc_gl_glVertexAttribP2uiv = NULL;
PFN_glUniformMatrix3fv __dbc_gl_glUniformMatrix3fv = NULL;
PFN_glStencilMask __dbc_gl_glStencilMask = NULL;
PFN_glVertexAttrib2sv __dbc_gl_glVertexAttrib2sv = NULL;
PFN_glVertexAttrib4ubv __dbc_gl_glVertexAttrib4ubv = NULL;
PFN_glIsVertexArray __dbc_gl_glIsVertexArray = NULL;
PFN_glGetCompressedTexImage __dbc_gl_glGetCompressedTexImage = NULL;
PFN_glBeginTransformFeedback __dbc_gl_glBeginTransformFeedback = NULL;
PFN_glTexCoordP4ui __dbc_gl_glTexCoordP4ui = NULL;
PFN_glNamedRenderbufferStorage __dbc_gl_glNamedRenderbufferStorage = NULL;
PFN_glGetDebugMessageLog __dbc_gl_glGetDebugMessageLog = NULL;
PFN_glGetNamedFramebufferParameteriv __dbc_gl_glGetNamedFramebufferParameteriv = NULL;
PFN_glGetSubroutineIndex __dbc_gl_glGetSubroutineIndex = NULL;
PFN_glBindBuffersBase __dbc_gl_glBindBuffersBase = NULL;
PFN_glMapNamedBufferRange __dbc_gl_glMapNamedBufferRange = NULL;
PFN_glGetQueryiv __dbc_gl_glGetQueryiv = NULL;
PFN_glVertexP2ui __dbc_gl_glVertexP2ui = NULL;
PFN_glClearNamedFramebufferfv __dbc_gl_glClearNamedFramebufferfv = NULL;
PFN_glTextureStorage1D __dbc_gl_glTextureStorage1D = NULL;
PFN_glBindVertexArray __dbc_gl_glBindVertexArray = NULL;
PFN_glProgramUniformMatrix2x3dv __dbc_gl_glProgramUniformMatrix2x3dv = NULL;
PFN_glNamedBufferSubData __dbc_gl_glNamedBufferSubData = NULL;


static ErrorCode loadBlock0(void) {
    ErrorCode code = ERR_SUCCESS;
    load(gl_glScissor, "glScissor")
    load(gl_glEndConditionalRender, "glEndConditionalRender")
    load(gl_glVertexAttribI4uiv, "glVertexAttribI4uiv")
    load(gl_glDeleteTransformFeedbacks, "glDeleteTransformFeedbacks")
    load(gl_glGetVertexArrayIndexed64iv, "glGetVertexArrayIndexed64iv")
    load(gl_glIsEnabled, "glIsEnabled")
    load(gl_glDrawRangeElements, "glDrawRangeElements")
    load(gl_glProgramUniform3d, "glProgramUniform3d")
    load(gl_glTextureBarrier, "glTextureBarrier")
    load(gl_glVertexAttrib4Nuiv, "glVertexAttrib4Nuiv")
    load(gl_glTexParameterIuiv, "glTexParameterIuiv")
    load(gl_glTexCoordP4uiv, "glTexCoordP4uiv")
    load(gl_glMultiTexCoordP1ui, "glMultiTexCoordP1ui")
    load(gl_glGetnHistogram, "glGetnHistogram")
    load(gl_glDrawElementsBaseVertex, "glDrawElementsBaseVertex")
    load(gl_glUniform2iv, "glUniform2iv")
    load(gl_glGetActiveAtomicCounterBufferiv, "glGetActiveAtomicCounterBufferiv")
    load(gl_glGetObjectLabel, "glGetObjectLabel")
    load(gl_glDepthRangef, "glDepthRangef")
    load(gl_glUniform3i, "glUniform3i")
    load(gl_glStencilMaskSeparate, "glStencilMaskSeparate")
    load(gl_glTextureBuffer, "glTextureBuffer")
    load(gl_glStencilOp, "glStencilOp")
    load(gl_glProgramUniform1uiv, "glProgramUniform1uiv")
    load(gl_glPolygonMode, "glPolygonMode")
    load(gl_glVertexAttrib3s, "glVertexAttrib3s")
    load(gl_glBindBuffersRange, "glBindBuffersRange")
    load(gl_glMultiDrawArrays, "glMultiDrawArrays")
    load(gl_glClearNamedFramebufferiv, "glClearNamedFramebufferiv")
    load(gl_glMultiTexCoordP1uiv, "glMultiTexCoordP1uiv")
    load(gl_glTexStorage2DMultisample, "glTexStorage2DMultisample")
    load(gl_glGetActiveUniformName, "glGetActiveUniformName")
    load(gl_glGetProgramResourceName, "glGetProgramResourceName")
    load(gl_glGetTransformFeedbacki64_v, "glGetTransformFeedbacki64_v")
    load(gl_glScissorArrayv, "glScissorArrayv")
    load(gl_glGetVertexArrayIndexediv, "glGetVertexArrayIndexediv")
    load(gl_glGetnPixelMapusv, "glGetnPixelMapusv")
    load(gl_glCopyTexSubImage2D, "glCopyTexSubImage2D")
    load(gl_glFramebufferTexture3D, "glFramebufferTexture3D")
    load(gl_glVertexAttribI1ui, "glVertexAttribI1ui")
    load(gl_glProgramUniformMatrix4fv, "glProgramUniformMatrix4fv")
    load(gl_glBindVertexBuffer, "glBindVertexBuffer")
    load(gl_glColorMask, "glColorMask")
    load(gl_glVertexAttribI4usv, "glVertexAttribI4usv")
    load(gl_glGenRenderbuffers, "glGenRenderbuffers")
    load(gl_glProgramUniform1i, "glProgramUniform1i")
    load(gl_glViewportIndexedf, "glViewportIndexedf")
    load(gl_glStencilOpSeparate, "glStencilOpSeparate")
    load(gl_glGetActiveAttrib, "glGetActiveAttrib")
    load(gl_glVertexAttrib4Nusv, "glVertexAttrib4Nusv")
    load(gl_glIsEnabledi, "glIsEnabledi")
    load(gl_glDrawRangeElementsBaseVertex, "glDrawRangeElementsBaseVertex")
    load(gl_glVertexAttrib4uiv, "glVertexAttrib4uiv")
    load(gl_glDeleteVertexArrays, "glDeleteVertexArrays")
    load(gl_glUniformMatrix3x2dv, "glUniformMatrix3x2dv")
    load(gl_glVertexAttrib3d, "glVertexAttrib3d")
    load(gl_glGenBuffers, "glGenBuffers")
    load(gl_glMultiTexCoordP2ui, "glMultiTexCoordP2ui")
    load(gl_glUniform1d, "glUniform1d")
    load(gl_glPolygonOffset, "glPolygonOffset")
    load(gl_glCompressedTexImage3D, "glCompressedTexImage3D")
    load(gl_glUniform2ui, "glUniform2ui")
    load(gl_glClearNamedFramebufferuiv, "glClearNamedFramebufferuiv")
    load(gl_glDrawBuffer, "glDrawBuffer")
    load(gl_glBindFragDataLocation, "glBindFragDataLocation")
    load(gl_glGetTransformFeedbacki_v, "glGetTransformFeedbacki_v")
    load(gl_glBindVertexBuffers, "glBindVertexBuffers")
    load(gl_glGetActiveUniformsiv, "glGetActiveUniformsiv")
    load(gl_glTextureBufferRange, "glTextureBufferRange")
    load(gl_glGetRenderbufferParameteriv, "glGetRenderbufferParameteriv")
    load(gl_glProgramUniform3iv, "glProgramUniform3iv")
    load(gl_glEndQuery, "glEndQuery")
    load(gl_glUniform1uiv, "glUniform1uiv")
    load(gl_glProgramUniformMatrix2x3fv, "glProgramUniformMatrix2x3fv")
    load(gl_glTexStorage3D, "glTexStorage3D")
    load(gl_glDrawBuffers, "glDrawBuffers")
    load(gl_glGetVertexAttribPointerv, "glGetVertexAttribPointerv")
    load(gl_glUniformMatrix3x2fv, "glUniformMatrix3x2fv")
    load(gl_glMultiTexCoordP2uiv, "glMultiTexCoordP2uiv")
    load(gl_glCompressedTexSubImage3D, "glCompressedTexSubImage3D")
    load(gl_glVertexAttribI1uiv, "glVertexAttribI1uiv")
    load(gl_glProgramUniform2d, "glProgramUniform2d")
    load(gl_glVertexAttribIFormat, "glVertexAttribIFormat")
    load(gl_glCompressedTextureSubImage1D, "glCompressedTextureSubImage1D")
    load(gl_glVertexAttrib4bv, "glVertexAttrib4bv")
    load(gl_glGetnPolygonStipple, "glGetnPolygonStipple")
    load(gl_glTexParameterf, "glTexParameterf")
    load(gl_glTexSubImage3D, "glTexSubImage3D")
    load(gl_glVertexAttrib4usv, "glVertexAttrib4usv")
    load(gl_glMultiDrawArraysIndirect, "glMultiDrawArraysIndirect")
    load(gl_glGetnMapdv, "glGetnMapdv")
    load(gl_glInvalidateBufferSubData, "glInvalidateBufferSubData")
    load(gl_glProvokingVertex, "glProvokingVertex")
    load(gl_glGetTransformFeedbackiv, "glGetTransformFeedbackiv")
    load(gl_glEnable, "glEnable")
    load(gl_glUniform1f, "glUniform1f")
    load(gl_glGenSamplers, "glGenSamplers")
    load(gl_glProgramUniform2iv, "glProgramUniform2iv")
    load(gl_glMultiTexCoordP3ui, "glMultiTexCoordP3ui")
    load(gl_glDrawTransformFeedback, "glDrawTransformFeedback")
    load(gl_glGetnUniformiv, "glGetnUniformiv")
    load(gl_glDetachShader, "glDetachShader")
    load(gl_glTexParameterfv, "glTexParameterfv")
    load(gl_glBlendColor, "glBlendColor")
    load(gl_glColorMaski, "glColorMaski")
    load(gl_glResumeTransformFeedback, "glResumeTransformFeedback")
    load(gl_glEndQueryIndexed, "glEndQueryIndexed")
    load(gl_glActiveShaderProgram, "glActiveShaderProgram")
    load(gl_glInvalidateFramebuffer, "glInvalidateFramebuffer")
    load(gl_glDeleteBuffers, "glDeleteBuffers")
    load(gl_glBindFragDataLocationIndexed, "glBindFragDataLocationIndexed")
    load(gl_glClearStencil, "glClearStencil")
    load(gl_glVertexAttribI2i, "glVertexAttribI2i")
    load(gl_glProgramUniformMatrix4x2dv, "glProgramUniformMatrix4x2dv")
    load(gl_glVertexAttrib3sv, "glVertexAttrib3sv")
    load(gl_glVertexAttrib4d, "glVertexAttrib4d")
    load(gl_glGetnSeparableFilter, "glGetnSeparableFilter")
    load(gl_glFenceSync, "glFenceSync")
    load(gl_glDrawElementsIndirect, "glDrawElementsIndirect")
    load(gl_glUniform2d, "glUniform2d")
    load(gl_glInvalidateBufferData, "glInvalidateBufferData")
    load(gl_glMultiTexCoordP3uiv, "glMultiTexCoordP3uiv")
    load(gl_glMultiDrawElementsIndirect, "glMultiDrawElementsIndirect")
    load(gl_glTransformFeedbackBufferBase, "glTransformFeedbackBufferBase")
    load(gl_glGetProgramResourceiv, "glGetProgramResourceiv")
    load(gl_glClearTexImage, "glClearTexImage")
    load(gl_glProgramUniform3ui, "glProgramUniform3ui")
    load(gl_glTexParameteri, "glTexParameteri")
    load(gl_glProgramUniform3f, "glProgramUniform3f")
    load(gl_glUniform1fv, "glUniform1fv")
    load(gl_glVertexAttribIPointer, "glVertexAttribIPointer")
    load(gl_glUniformMatrix3x4dv, "glUniformMatrix3x4dv")
    load(gl_glProgramUniform2dv, "glProgramUniform2dv")
    load(gl_glInvalidateNamedFramebufferData, "glInvalidateNamedFramebufferData")
    load(gl_glGenFramebuffers, "glGenFramebuffers")
    load(gl_glGetActiveSubroutineName, "glGetActiveSubroutineName")
    load(gl_glDrawTransformFeedbackInstanced, "glDrawTransformFeedbackInstanced")
    load(gl_glDispatchComputeIndirect, "glDispatchComputeIndirect")
    load(gl_glEndTransformFeedback, "glEndTransformFeedback")
    load(gl_glDrawElementsInstanced, "glDrawElementsInstanced")
    load(gl_glGetProgramBinary, "glGetProgramBinary")
    load(gl_glGetnMapfv, "glGetnMapfv")
    load(gl_glVertexAttrib3dv, "glVertexAttrib3dv")
    load(gl_glUniform2dv, "glUniform2dv")
    load(gl_glCopyTexSubImage3D, "glCopyTexSubImage3D")
    load(gl_glMultiTexCoordP4ui, "glMultiTexCoordP4ui")
    load(gl_glDisable, "glDisable")
    load(gl_glMemoryBarrier, "glMemoryBarrier")
    load(gl_glTransformFeedbackBufferRange, "glTransformFeedbackBufferRange")
    load(gl_glGetUniformBlockIndex, "glGetUniformBlockIndex")
    load(gl_glProgramUniformMatrix2x4dv, "glProgramUniformMatrix2x4dv")
    load(gl_glViewportIndexedfv, "glViewportIndexedfv")
    load(gl_glDrawArrays, "glDrawArrays")
    load(gl_glDepthFunc, "glDepthFunc")
    load(gl_glIsFramebuffer, "glIsFramebuffer")
    load(gl_glTexStorage3DMultisample, "glTexStorage3DMultisample")
    load(gl_glPushDebugGroup, "glPushDebugGroup")
    load(gl_glTexParameteriv, "glTexParameteriv")
    load(gl_glGetVertexAttribdv, "glGetVertexAttribdv")
    load(gl_glProgramUniform2ui, "glProgramUniform2ui")
    load(gl_glMemoryBarrierByRegion, "glMemoryBarrierByRegion")
    load(gl_glGetSamplerParameterIiv, "glGetSamplerParameterIiv")
    load(gl_glActiveTexture, "glActiveTexture")
    load(gl_glScissorIndexed, "glScissorIndexed")
    load(gl_glInvalidateNamedFramebufferSubData, "glInvalidateNamedFramebufferSubData")
    load(gl_glCopyTextureSubImage2D, "glCopyTextureSubImage2D")
    load(gl_glGenTextures, "glGenTextures")
    load(gl_glUniformMatrix3x4fv, "glUniformMatrix3x4fv")
    load(gl_glFramebufferParameteri, "glFramebufferParameteri")
    load(gl_glUniform2f, "glUniform2f")
    load(gl_glVertexAttribI2iv, "glVertexAttribI2iv")
    load(gl_glVertexAttribBinding, "glVertexAttribBinding")
    load(gl_glDepthMask, "glDepthMask")
    load(gl_glMultiTexCoordP4uiv, "glMultiTexCoordP4uiv")
    load(gl_glGetVertexArrayiv, "glGetVertexArrayiv")
    load(gl_glCompressedTextureSubImage2D, "glCompressedTextureSubImage2D")
    load(gl_glUniform3iv, "glUniform3iv")
    load(gl_glVertexAttrib4Nbv, "glVertexAttrib4Nbv")
    load(gl_glGetActiveSubroutineUniformName, "glGetActiveSubroutineUniformName")
    load(gl_glGetProgramStageiv, "glGetProgramStageiv")
    load(gl_glDepthRange, "glDepthRange")
    load(gl_glUniform1i, "glUniform1i")
    load(gl_glVertexAttribDivisor, "glVertexAttribDivisor")
    load(gl_glProgramUniformMatrix4x2fv, "glProgramUniformMatrix4x2fv")
    load(gl_glBindFramebuffer, "glBindFramebuffer")
    load(gl_glGetUniformIndices, "glGetUniformIndices")
    load(gl_glFinish, "glFinish")
    load(gl_glProgramUniform1iv, "glProgramUniform1iv")
    load(gl_glProgramUniform2f, "glProgramUniform2f")
    load(gl_glClearTexSubImage, "glClearTexSubImage")
    load(gl_glGetObjectPtrLabel, "glGetObjectPtrLabel")
    load(gl_glUniform2uiv, "glUniform2uiv")
    load(gl_glGetnMapiv, "glGetnMapiv")
    load(gl_glBlendEquation, "glBlendEquation")
    load(gl_glVertexAttribI2ui, "glVertexAttribI2ui")
    load(gl_glDrawArraysIndirect, "glDrawArraysIndirect")
    load(gl_glGenTransformFeedbacks, "glGenTransformFeedbacks")
    load(gl_glProgramUniform3fv, "glProgramUniform3fv")
    load(gl_glVertexAttribL1d, "glVertexAttribL1d")
    load(gl_glVertexAttrib3f, "glVertexAttrib3f")
    load(gl_glEnableVertexArrayAttrib, "glEnableVertexArrayAttrib")
    load(gl_glMinSampleShading, "glMinSampleShading")
    load(gl_glInvalidateSubFramebuffer, "glInvalidateSubFramebuffer")
    load(gl_glGetnTexImage, "glGetnTexImage")
    load(gl_glLineWidth, "glLineWidth")
    load(gl_glPopDebugGroup, "glPopDebugGroup")
    load(gl_glDrawTransformFeedbackStream, "glDrawTransformFeedbackStream")
    load(gl_glUniform2fv, "glUniform2fv")
    load(gl_glVertexAttrib4Niv, "glVertexAttrib4Niv")
    load(gl_glObjectLabel, "glObjectLabel")
    load(gl_glDeleteFramebuffers, "glDeleteFramebuffers")
    load(gl_glTransformFeedbackVaryings, "glTransformFeedbackVaryings")
    load(gl_glDrawArraysInstanced, "glDrawArraysInstanced")
    load(gl_glProgramUniform1d, "glProgramUniform1d")
    load(gl_glGetNamedRenderbufferParameteriv, "glGetNamedRenderbufferParameteriv")
    load(gl_glGetUniformLocation, "glGetUniformLocation")
    load(gl_glGetActiveSubroutineUniformiv, "glGetActiveSubroutineUniformiv")
    load(gl_glProgramUniformMatrix2x4fv, "glProgramUniformMatrix2x4fv")
    load(gl_glPrimitiveRestartIndex, "glPrimitiveRestartIndex")
    load(gl_glUniform3ui, "glUniform3ui")
    load(gl_glUniformMatrix4dv, "glUniformMatrix4dv")
    load(gl_glGetAttachedShaders, "glGetAttachedShaders")
    load(gl_glFramebufferRenderbuffer, "glFramebufferRenderbuffer")
    load(gl_glVertexAttrib4dv, "glVertexAttrib4dv")
    load(gl_glVertexArrayVertexBuffer, "glVertexArrayVertexBuffer")
    load(gl_glDispatchCompute, "glDispatchCompute")
    load(gl_glBlitNamedFramebuffer, "glBlitNamedFramebuffer")
    load(gl_glGetVertexAttribfv, "glGetVertexAttribfv")
    load(gl_glColorP3ui, "glColorP3ui")
    load(gl_glDrawTransformFeedbackStreamInstanced, "glDrawTransformFeedbackStreamInstanced")
    load(gl_glCompressedTexSubImage1D, "glCompressedTexSubImage1D")
    load(gl_glVertexAttribL1dv, "glVertexAttribL1dv")
    load(gl_glGenVertexArrays, "glGenVertexArrays")
    load(gl_glGetSamplerParameterIuiv, "glGetSamplerParameterIuiv")
    load(gl_glGetVertexAttribIiv, "glGetVertexAttribIiv")
    load(gl_glBindImageTexture, "glBindImageTexture")
    load(gl_glSampleCoverage, "glSampleCoverage")
    load(gl_glLinkProgram, "glLinkProgram")
    load(gl_glUniform3d, "glUniform3d")
    load(gl_glDrawElementsInstancedBaseInstance, "glDrawElementsInstancedBaseInstance")
    load(gl_glGetnUniformuiv, "glGetnUniformuiv")
    load(gl_glLogicOp, "glLogicOp")
    load(gl_glNormalP3ui, "glNormalP3ui")
    load(gl_glSecondaryColorP3ui, "glSecondaryColorP3ui")
    load(gl_glGetDoublei_v, "glGetDoublei_v")
    load(gl_glTexSubImage1D, "glTexSubImage1D")
    load(gl_glVertexAttrib4Nsv, "glVertexAttrib4Nsv")
    load(gl_glColorP3uiv, "glColorP3uiv")
    load(gl_glProgramUniform1ui, "glProgramUniform1ui")
    load(gl_glProgramUniform2fv, "glProgramUniform2fv")
    load(gl_glUniformMatrix4fv, "glUniformMatrix4fv")
    load(gl_glVertexAttribI2uiv, "glVertexAttribI2uiv")
    load(gl_glQueryCounter, "glQueryCounter")
    load(gl_glGetAttribLocation, "glGetAttribLocation")
    load(gl_glGetnMinmax, "glGetnMinmax")
    load(gl_glGetActiveUniform, "glGetActiveUniform")
    load(gl_glInvalidateTexImage, "glInvalidateTexImage")
    load(gl_glDisableVertexArrayAttrib, "glDisableVertexArrayAttrib")
    load(gl_glFlush, "glFlush")
    load(gl_glBlendEquationSeparate, "glBlendEquationSeparate")
    load(gl_glUniform2i, "glUniform2i")
    load(gl_glProgramUniform3i, "glProgramUniform3i")
    load(gl_glProgramUniformMatrix4x3dv, "glProgramUniformMatrix4x3dv")
    load(gl_glNormalP3uiv, "glNormalP3uiv")
    load(gl_glSecondaryColorP3uiv, "glSecondaryColorP3uiv")
    load(gl_glProgramUniform1dv, "glProgramUniform1dv")
    load(gl_glVertexArrayVertexBuffers, "glVertexArrayVertexBuffers")
    load(gl_glPatchParameterfv, "glPatchParameterfv")
    load(gl_glScissorIndexedv, "glScissorIndexedv")
    load(gl_glFlushMappedBufferRange, "glFlushMappedBufferRange")
    load(gl_glColorP4ui, "glColorP4ui")
    load(gl_glDepthRangeArrayv, "glDepthRangeArrayv")
    load(gl_glCopyTextureSubImage3D, "glCopyTextureSubImage3D")
    load(gl_glObjectPtrLabel, "glObjectPtrLabel")
    load(gl_glUniform3dv, "glUniform3dv")
    load(gl_glInvalidateTexSubImage, "glInvalidateTexSubImage")
    load(gl_glGetProgramiv, "glGetProgramiv")
    load(gl_glEnableVertexAttribArray, "glEnableVertexAttribArray")
    load(gl_glGetUniformSubroutineuiv, "glGetUniformSubroutineuiv")
    load(gl_glGenProgramPipelines, "glGenProgramPipelines")
    load(gl_glVertexAttribFormat, "glVertexAttribFormat")
    load(gl_glPatchParameteri, "glPatchParameteri")
    load(gl_glGetnUniformdv, "glGetnUniformdv")
    load(gl_glVertexAttrib4Nub, "glVertexAttrib4Nub")
    load(gl_glColorP4uiv, "glColorP4uiv")
    load(gl_glVertexAttrib4f, "glVertexAttrib4f")
    load(gl_glVertexAttribI3i, "glVertexAttribI3i")
    load(gl_glTexStorage1D, "glTexStorage1D")
    load(gl_glGetVertexAttribIuiv, "glGetVertexAttribIuiv")
    load(gl_glDepthRangeIndexed, "glDepthRangeIndexed")
    load(gl_glGetDoublev, "glGetDoublev")
    load(gl_glCompressedTextureSubImage3D, "glCompressedTextureSubImage3D")
    load(gl_glUniform3f, "glUniform3f")
    load(gl_glUniform1iv, "glUniform1iv")
    load(gl_glProgramUniformMatrix3dv, "glProgramUniformMatrix3dv")
    load(gl_glVertexAttrib3fv, "glVertexAttrib3fv")
    load(gl_glFramebufferTextureLayer, "glFramebufferTextureLayer")
    load(gl_glGetUniformdv, "glGetUniformdv")
    load(gl_glGetProgramInfoLog, "glGetProgramInfoLog")
    load(gl_glEnablei, "glEnablei")
    load(gl_glGenerateMipmap, "glGenerateMipmap")
    load(gl_glProgramUniform2i, "glProgramUniform2i")
    load(gl_glGetVertexAttribiv, "glGetVertexAttribiv")
    load(gl_glUniformMatrix4x2dv, "glUniformMatrix4x2dv")
    load(gl_glDrawArraysInstancedBaseInstance, "glDrawArraysInstancedBaseInstance")
    load(gl_glProgramUniform3dv, "glProgramUniform3dv")
    load(gl_glGetBooleani_v, "glGetBooleani_v")
    load(gl_glTexParameterIiv, "glTexParameterIiv")
    load(gl_glGetSamplerParameterfv, "glGetSamplerParameterfv")
    load(gl_glProgramUniform1f, "glProgramUniform1f")
    load(gl_glGetUniformfv, "glGetUniformfv")
    load(gl_glDrawElementsInstancedBaseVertex, "glDrawElementsInstancedBaseVertex")
    load(gl_glDisableVertexAttribArray, "glDisableVertexAttribArray")
    load(gl_glProgramUniform3uiv, "glProgramUniform3uiv")
    load(gl_glGetnPixelMapfv, "glGetnPixelMapfv")
    load(gl_glProgramBinary, "glProgramBinary")
    load(gl_glProgramUniform2uiv, "glProgramUniform2uiv")
    load(gl_glProgramUniformMatrix4x3fv, "glProgramUniformMatrix4x3fv")
    load(gl_glBindImageTextures, "glBindImageTextures")
    load(gl_glWaitSync, "glWaitSync")
    load(gl_glGetProgramInterfaceiv, "glGetProgramInterfaceiv")
    load(gl_glIsBuffer, "glIsBuffer")
    load(gl_glCompressedTexSubImage2D, "glCompressedTexSubImage2D")
    load(gl_glUniformMatrix4x2fv, "glUniformMatrix4x2fv")
    load(gl_glGetVertexAttribLdv, "glGetVertexAttribLdv")
    load(gl_glGetnUniformfv, "glGetnUniformfv")
    load(gl_glGetBooleanv, "glGetBooleanv")
    load(gl_glUniform1ui, "glUniform1ui")
    load(gl_glGetSamplerParameteriv, "glGetSamplerParameteriv")
    load(gl_glTexSubImage2D, "glTexSubImage2D")
    load(gl_glVertexAttrib1d, "glVertexAttrib1d")
    load(gl_glTexStorage2D, "glTexStorage2D")
    load(gl_glVertexAttribI1i, "glVertexAttribI1i")
    load(gl_glGetActiveUniformBlockName, "glGetActiveUniformBlockName")
    load(gl_glVertexAttribI3iv, "glVertexAttribI3iv")
    load(gl_glBlendEquationSeparatei, "glBlendEquationSeparatei")
    load(gl_glFlushMappedNamedBufferRange, "glFlushMappedNamedBufferRange")
    load(gl_glGetQueryBufferObjecti64v, "glGetQueryBufferObjecti64v")
    load(gl_glGenQueries, "glGenQueries")
    load(gl_glUniform3fv, "glUniform3fv")
    load(gl_glVertexAttrib4Nubv, "glVertexAttrib4Nubv")
    load(gl_glMultiDrawElements, "glMultiDrawElements")
    load(gl_glBufferData, "glBufferData")
    load(gl_glDisablei, "glDisablei")
    load(gl_glGetBufferParameteri64v, "glGetBufferParameteri64v")
    load(gl_glGetError, "glGetError")
    load(gl_glProgramUniform1fv, "glProgramUniform1fv")
    load(gl_glProgramUniformMatrix3fv, "glProgramUniformMatrix3fv")
    load(gl_glDrawElementsInstancedBaseVertexBaseInstance, "glDrawElementsInstancedBaseVertexBaseInstance")
    load(gl_glGenerateTextureMipmap, "glGenerateTextureMipmap")
    load(gl_glDrawElements, "glDrawElements")
    load(gl_glGetnPixelMapuiv, "glGetnPixelMapuiv")
    load(gl_glVertexAttribL2d, "glVertexAttribL2d")
    load(gl_glProgramParameteri, "glProgramParameteri")
    load(gl_glGetQueryBufferObjectiv, "glGetQueryBufferObjectiv")
    load(gl_glUniform3uiv, "glUniform3uiv")
    load(gl_glReleaseShaderCompiler, "glReleaseShaderCompiler")
    load(gl_glGetBufferParameteriv, "glGetBufferParameteriv")
    load(gl_glVertexAttribI3ui, "glVertexAttribI3ui")
    load(gl_glGetActiveUniformBlockiv, "glGetActiveUniformBlockiv")
    load(gl_glVertexAttribI1iv, "glVertexAttribI1iv")
    load(gl_glMultiDrawElementsBaseVertex, "glMultiDrawElementsBaseVertex")
    load(gl_glProgramUniform4d, "glProgramUniform4d")
    load(gl_glPixelStoref, "glPixelStoref")
    load(gl_glProgramUniform4uiv, "glProgramUniform4uiv")
    load(gl_glCheckNamedFramebufferStatus, "glCheckNamedFramebufferStatus")
    load(gl_glSampleMaski, "glSampleMaski")
    load(gl_glTexImage2D, "glTexImage2D")
    load(gl_glCreateShader, "glCreateShader")
    load(gl_glVertexAttrib4fv, "glVertexAttrib4fv")
    load(gl_glVertexAttribP3ui, "glVertexAttribP3ui")
    load(gl_glUniformMatrix4x3dv, "glUniformMatrix4x3dv")
    load(gl_glVertexP2uiv, "glVertexP2uiv")
    load(gl_glUniform4iv, "glUniform4iv")
    load(gl_glTexBuffer, "glTexBuffer")
    load(gl_glPointParameterf, "glPointParameterf")
    load(gl_glIsProgram, "glIsProgram")
    load(gl_glClientWaitSync, "glClientWaitSync")
    load(gl_glGetSubroutineUniformLocation, "glGetSubroutineUniformLocation")
    load(gl_glVertexAttrib1dv, "glVertexAttrib1dv")
    load(gl_glGetTextureParameterfv, "glGetTextureParameterfv")
    load(gl_glVertexAttribL4dv, "glVertexAttribL4dv")
    load(gl_glTextureParameterIiv, "glTextureParameterIiv")
    load(gl_glPixelStorei, "glPixelStorei")
    load(gl_glGetQueryBufferObjectui64v, "glGetQueryBufferObjectui64v")
    load(gl_glGetTexImage, "glGetTexImage")
    load(gl_glRenderbufferStorage, "glRenderbufferStorage")
    load(gl_glGetMultisamplefv, "glGetMultisamplefv")
    load(gl_glVertexP3ui, "glVertexP3ui")
    load(gl_glDeleteProgram, "glDeleteProgram")
    load(gl_glVertexAttribL2dv, "glVertexAttribL2dv")
    load(gl_glTextureSubImage2D, "glTextureSubImage2D")
    load(gl_glMapBufferRange, "glMapBufferRange")
    load(gl_glHint, "glHint")
    load(gl_glGetUniformiv, "glGetUniformiv")
    load(gl_glUniformMatrix4x3fv, "glUniformMatrix4x3fv")
    load(gl_glVertexAttribP3uiv, "glVertexAttribP3uiv")
    load(gl_glCopyNamedBufferSubData, "glCopyNamedBufferSubData")
    load(gl_glGetCompressedTextureImage, "glGetCompressedTextureImage")
    load(gl_glGetSynciv, "glGetSynciv")
    load(gl_glUniform4d, "glUniform4d")
    load(gl_glClampColor, "glClampColor")
    load(gl_glVertexP3uiv, "glVertexP3uiv")
    load(gl_glNamedRenderbufferStorageMultisample, "glNamedRenderbufferStorageMultisample")
    load(gl_glDeleteProgramPipelines, "glDeleteProgramPipelines")
    load(gl_glVertexAttrib2dv, "glVertexAttrib2dv")
    load(gl_glSamplerParameterIiv, "glSamplerParameterIiv")
    load(gl_glBindAttribLocation, "glBindAttribLocation")
    load(gl_glProgramUniformMatrix3x2dv, "glProgramUniformMatrix3x2dv")
    load(gl_glGetQueryBufferObjectuiv, "glGetQueryBufferObjectuiv")
    load(gl_glCreateShaderProgramv, "glCreateShaderProgramv")
    load(gl_glTextureStorage2D, "glTextureStorage2D")
    load(gl_glShaderSource, "glShaderSource")
    load(gl_glVertexAttribI3uiv, "glVertexAttribI3uiv")
    load(gl_glGetIntegeri_v, "glGetIntegeri_v")
    load(gl_glUniform4ui, "glUniform4ui")
    load(gl_glGetTexLevelParameterfv, "glGetTexLevelParameterfv")
    load(gl_glVertexP4ui, "glVertexP4ui")
    load(gl_glIsProgramPipeline, "glIsProgramPipeline")
    load(gl_glVertexAttribP4ui, "glVertexAttribP4ui")
    load(gl_glClipControl, "glClipControl")
    load(gl_glTexImage2DMultisample, "glTexImage2DMultisample")
    load(gl_glBlendEquationi, "glBlendEquationi")
    load(gl_glGetTextureParameteriv, "glGetTextureParameteriv")
    load(gl_glGetBufferPointerv, "glGetBufferPointerv")
    load(gl_glFramebufferTexture, "glFramebufferTexture")
    load(gl_glGetNamedBufferParameteri64v, "glGetNamedBufferParameteri64v")
    load(gl_glTextureParameterIuiv, "glTextureParameterIuiv")
    load(gl_glUniform4dv, "glUniform4dv")
    load(gl_glUniformMatrix2dv, "glUniformMatrix2dv")
    load(gl_glVertexAttrib1f, "glVertexAttrib1f")
    load(gl_glProgramUniform4dv, "glProgramUniform4dv")
    load(gl_glVertexP4uiv, "glVertexP4uiv")
    load(gl_glGetTextureImage, "glGetTextureImage")
    load(gl_glVertexArrayAttribBinding, "glVertexArrayAttribBinding")
    load(gl_glBindProgramPipeline, "glBindProgramPipeline")
    load(gl_glClear, "glClear")
    load(gl_glGetQueryIndexediv, "glGetQueryIndexediv")
    load(gl_glNamedFramebufferDrawBuffer, "glNamedFramebufferDrawBuffer")
    load(gl_glIsQuery, "glIsQuery")
    load(gl_glGetFramebufferAttachmentParameteriv, "glGetFramebufferAttachmentParameteriv")
    load(gl_glRenderbufferStorageMultisample, "glRenderbufferStorageMultisample")
    load(gl_glUniform1dv, "glUniform1dv")
    load(gl_glPointParameterfv, "glPointParameterfv")
    load(gl_glGetTexLevelParameteriv, "glGetTexLevelParameteriv")
    load(gl_glVertexAttribI4bv, "glVertexAttribI4bv")
    load(gl_glVertexAttribP4uiv, "glVertexAttribP4uiv")
    load(gl_glGetCompressedTextureSubImage, "glGetCompressedTextureSubImage")
    load(gl_glClearDepth, "glClearDepth")
    load(gl_glUniform4f, "glUniform4f")
    load(gl_glUniformSubroutinesuiv, "glUniformSubroutinesuiv")
    load(gl_glGetNamedBufferParameteriv, "glGetNamedBufferParameteriv")
    load(gl_glBindBuffer, "glBindBuffer")
    load(gl_glFramebufferTexture1D, "glFramebufferTexture1D")
    load(gl_glBlendFunci, "glBlendFunci")
    load(gl_glUniformMatrix2fv, "glUniformMatrix2fv")
    load(gl_glNamedBufferData, "glNamedBufferData")
    load(gl_glNamedFramebufferDrawBuffers, "glNamedFramebufferDrawBuffers")
    load(gl_glVertexArrayAttribFormat, "glVertexArrayAttribFormat")
    load(gl_glBindRenderbuffer, "glBindRenderbuffer")
    load(gl_glProgramUniform4iv, "glProgramUniform4iv")
    load(gl_glGetShaderInfoLog, "glGetShaderInfoLog")
    load(gl_glVertexAttrib2f, "glVertexAttrib2f")
    load(gl_glTexBufferRange, "glTexBufferRange")
    load(gl_glGetQueryObjecti64v, "glGetQueryObjecti64v")
    load(gl_glBufferStorage, "glBufferStorage")
    load(gl_glShaderStorageBlockBinding, "glShaderStorageBlockBinding")
    load(gl_glDeleteQueries, "glDeleteQueries")
    load(gl_glVertexAttrib4iv, "glVertexAttrib4iv")
    load(gl_glSamplerParameterIuiv, "glSamplerParameterIuiv")
    load(gl_glClearDepthf, "glClearDepthf")
    load(gl_glProgramUniformMatrix3x2fv, "glProgramUniformMatrix3x2fv")
    load(gl_glTextureParameterf, "glTextureParameterf")
    load(gl_glCopyTexImage1D, "glCopyTexImage1D")
    load(gl_glVertexAttribI4i, "glVertexAttribI4i")
    load(gl_glDebugMessageInsert, "glDebugMessageInsert")
    load(gl_glNamedFramebufferParameteri, "glNamedFramebufferParameteri")
    load(gl_glTextureStorage2DMultisample, "glTextureStorage2DMultisample")
    load(gl_glIsRenderbuffer, "glIsRenderbuffer")
    load(gl_glProgramUniform4f, "glProgramUniform4f")
    load(gl_glGetFloati_v, "glGetFloati_v")
    load(gl_glGetBufferSubData, "glGetBufferSubData")
    load(gl_glBindBufferBase, "glBindBufferBase")
    load(gl_glVertexAttrib1fv, "glVertexAttrib1fv")
    load(gl_glGetUniformuiv, "glGetUniformuiv")
    load(gl_glGetShaderPrecisionFormat, "glGetShaderPrecisionFormat")
    load(gl_glBlendFunc, "glBlendFunc")
    load(gl_glGetIntegerv, "glGetIntegerv")
    load(gl_glVertexAttribPointer, "glVertexAttribPointer")
    load(gl_glVertexArrayAttribIFormat, "glVertexArrayAttribIFormat")
    load(gl_glVertexAttribL3d, "glVertexAttribL3d")
    load(gl_glCreateTextures, "glCreateTextures")
    load(gl_glTextureSubImage3D, "glTextureSubImage3D")
    load(gl_glTexImage3D, "glTexImage3D")
    load(gl_glGetTexParameterIiv, "glGetTexParameterIiv")
    load(gl_glClearBufferData, "glClearBufferData")
    load(gl_glVertexAttribLFormat, "glVertexAttribLFormat")
    load(gl_glCopyBufferSubData, "glCopyBufferSubData")
    load(gl_glGetTextureLevelParameterfv, "glGetTextureLevelParameterfv")
    load(gl_glVertexAttrib4s, "glVertexAttrib4s")
    load(gl_glCopyImageSubData, "glCopyImageSubData")
    load(gl_glBindSampler, "glBindSampler")
    load(gl_glUniformMatrix2x3dv, "glUniformMatrix2x3dv")
    load(gl_glUnmapBuffer, "glUnmapBuffer")
    load(gl_glAttachShader, "glAttachShader")
    load(gl_glProgramUniform4ui, "glProgramUniform4ui")
    load(gl_glGetQueryObjectiv, "glGetQueryObjectiv")
    load(gl_glUniform4fv, "glUniform4fv")
    load(gl_glPointParameteri, "glPointParameteri")
    load(gl_glGetShaderSource, "glGetShaderSource")
    load(gl_glGetNamedBufferPointerv, "glGetNamedBufferPointerv")
    load(gl_glCreateTransformFeedbacks, "glCreateTransformFeedbacks")
    load(gl_glFramebufferTexture2D, "glFramebufferTexture2D")
    load(gl_glBindSamplers, "glBindSamplers")
    load(gl_glNamedFramebufferTextureLayer, "glNamedFramebufferTextureLayer")
    load(gl_glTextureParameterfv, "glTextureParameterfv")
    load(gl_glReadBuffer, "glReadBuffer")
    load(gl_glNamedFramebufferReadBuffer, "glNamedFramebufferReadBuffer")
    load(gl_glVertexArrayAttribLFormat, "glVertexArrayAttribLFormat")
    load(gl_glBlendFuncSeparate, "glBlendFuncSeparate")
    load(gl_glCreateBuffers, "glCreateBuffers")
    load(gl_glVertexAttrib2fv, "glVertexAttrib2fv")
    load(gl_glClearNamedBufferData, "glClearNamedBufferData")
    load(gl_glGetTextureSubImage, "glGetTextureSubImage")
    load(gl_glClearBufferSubData, "glClearBufferSubData")
    load(gl_glUniformMatrix2x3fv, "glUniformMatrix2x3fv")
    load(gl_glIsSampler, "glIsSampler")
    load(gl_glCreateVertexArrays, "glCreateVertexArrays")
    load(gl_glBeginConditionalRender, "glBeginConditionalRender")
    load(gl_glDeleteRenderbuffers, "glDeleteRenderbuffers")
    load(gl_glSamplerParameterf, "glSamplerParameterf")
    load(gl_glProgramUniformMatrix3x4dv, "glProgramUniformMatrix3x4dv")
    load(gl_glGetProgramPipelineInfoLog, "glGetProgramPipelineInfoLog")
    load(gl_glNamedFramebufferRenderbuffer, "glNamedFramebufferRenderbuffer")
    load(gl_glGetnColorTable, "glGetnColorTable")
    load(gl_glFrontFace, "glFrontFace")
    load(gl_glIsShader, "glIsShader")
    load(gl_glVertexAttribI4iv, "glVertexAttribI4iv")
    load(gl_glCompileShader, "glCompileShader")
    load(gl_glGetInternalformati64v, "glGetInternalformati64v")
    load(gl_glVertexAttribL3dv, "glVertexAttribL3dv")
    load(gl_glCullFace, "glCullFace")
    load(gl_glPointParameteriv, "glPointParameteriv")
    load(gl_glUnmapNamedBuffer, "glUnmapNamedBuffer")
    load(gl_glVertexAttribLPointer, "glVertexAttribLPointer")
    load(gl_glUniform4i, "glUniform4i")
    load(gl_glBlitFramebuffer, "glBlitFramebuffer")
    load(gl_glProgramUniform4fv, "glProgramUniform4fv")
    load(gl_glGetNamedBufferSubData, "glGetNamedBufferSubData")
    load(gl_glCreateFramebuffers, "glCreateFramebuffers")
    load(gl_glTextureStorage3D, "glTextureStorage3D")
    load(gl_glSamplerParameterfv, "glSamplerParameterfv")
    load(gl_glCopyTexImage2D, "glCopyTexImage2D")
    load(gl_glGetTextureLevelParameteriv, "glGetTextureLevelParameteriv")
    load(gl_glGetShaderiv, "glGetShaderiv")
    load(gl_glReadnPixels, "glReadnPixels")
    load(gl_glGetFloatv, "glGetFloatv")
    load(gl_glGetTexParameterIuiv, "glGetTexParameterIuiv")
    load(gl_glTextureParameteri, "glTextureParameteri")
    load(gl_glCompressedTexImage1D, "glCompressedTexImage1D")
    load(gl_glClearBufferfi, "glClearBufferfi")
    load(gl_glIsSync, "glIsSync")
    load(gl_glGetFramebufferParameteriv, "glGetFramebufferParameteriv")
    load(gl_glBufferSubData, "glBufferSubData")
    load(gl_glValidateProgram, "glValidateProgram")
    load(gl_glVertexAttrib1s, "glVertexAttrib1s")
    load(gl_glProgramUniformMatrix2dv, "glProgramUniformMatrix2dv")
    load(gl_glReadPixels, "glReadPixels")
    load(gl_glVertexAttribI4sv, "glVertexAttribI4sv")
    load(gl_glGetInternalformativ, "glGetInternalformativ")
    load(gl_glBindTexture, "glBindTexture")
    load(gl_glUniform4uiv, "glUniform4uiv")
    load(gl_glSamplerParameteri, "glSamplerParameteri")
    load(gl_glGetQueryObjectui64v, "glGetQueryObjectui64v")
    load(gl_glPauseTransformFeedback, "glPauseTransformFeedback")
    load(gl_glUniformMatrix2x4dv, "glUniformMatrix2x4dv")
    load(gl_glClearNamedBufferSubData, "glClearNamedBufferSubData")
    load(gl_glVertexArrayBindingDivisor, "glVertexArrayBindingDivisor")
    load(gl_glDeleteSamplers, "glDeleteSamplers")
    load(gl_glValidateProgramPipeline, "glValidateProgramPipeline")
    load(gl_glIsTexture, "glIsTexture")
    load(gl_glGetFragDataIndex, "glGetFragDataIndex")
    load(gl_glGetProgramPipelineiv, "glGetProgramPipelineiv")
    load(gl_glNamedBufferStorage, "glNamedBufferStorage")
    load(gl_glClearBufferfv, "glClearBufferfv")
    load(gl_glGetnCompressedTexImage, "glGetnCompressedTexImage")
    load(gl_glBindBufferRange, "glBindBufferRange")
    load(gl_glSamplerParameteriv, "glSamplerParameteriv")
    load(gl_glTexCoordP1ui, "glTexCoordP1ui")
    load(gl_glCreateProgram, "glCreateProgram")
    load(gl_glVertexAttrib4sv, "glVertexAttrib4sv")
    load(gl_glProgramUniformMatrix3x4fv, "glProgramUniformMatrix3x4fv")
    load(gl_glProgramUniform4i, "glProgramUniform4i")
    load(gl_glVertexAttribI4ubv, "glVertexAttribI4ubv")
    load(gl_glUniformMatrix2x4fv, "glUniformMatrix2x4fv")
    load(gl_glVertexAttribP1ui, "glVertexAttribP1ui")
    load(gl_glBindTextureUnit, "glBindTextureUnit")
    load(gl_glTexImage3DMultisample, "glTexImage3DMultisample")
    load(gl_glTextureParameteriv, "glTextureParameteriv")
    load(gl_glDebugMessageCallback, "glDebugMessageCallback")
    load(gl_glStencilFunc, "glStencilFunc")
    load(gl_glClearBufferiv, "glClearBufferiv")
    load(gl_glGetTransformFeedbackVarying, "glGetTransformFeedbackVarying")
    load(gl_glTexCoordP1uiv, "glTexCoordP1uiv")
    load(gl_glTextureView, "glTextureView")
    load(gl_glVertexAttrib2s, "glVertexAttrib2s")
    load(gl_glUniformBlockBinding, "glUniformBlockBinding")
    load(gl_glDeleteShader, "glDeleteShader")
    load(gl_glVertexBindingDivisor, "glVertexBindingDivisor")
    load(gl_glGetTextureParameterIiv, "glGetTextureParameterIiv")
    load(gl_glCreateProgramPipelines, "glCreateProgramPipelines")
    load(gl_glBeginQuery, "glBeginQuery")
    load(gl_glVertexAttrib1sv, "glVertexAttrib1sv")
    load(gl_glGetGraphicsResetStatus, "glGetGraphicsResetStatus")
    load(gl_glCopyTextureSubImage1D, "glCopyTextureSubImage1D")
    load(gl_glGetFragDataLocation, "glGetFragDataLocation")
    load(gl_glGetQueryObjectuiv, "glGetQueryObjectuiv")
    load(gl_glTexCoordP2ui, "glTexCoordP2ui")
    load(gl_glTextureStorage3DMultisample, "glTextureStorage3DMultisample")
    load(gl_glProgramUniformMatrix2fv, "glProgramUniformMatrix2fv")
    load(gl_glUseProgram, "glUseProgram")
    load(gl_glGetProgramResourceIndex, "glGetProgramResourceIndex")
    load(gl_glVertexAttribP1uiv, "glVertexAttribP1uiv")
    load(gl_glStencilFuncSeparate, "glStencilFuncSeparate")
    load(gl_glVertexAttribI4ui, "glVertexAttribI4ui")
    load(gl_glClearBufferuiv, "glClearBufferuiv")
    load(gl_glGetNamedFramebufferAttachmentParameteriv, "glGetNamedFramebufferAttachmentParameteriv")
    load(gl_glPointSize, "glPointSize")
    load(gl_glCreateQueries, "glCreateQueries")
    load(gl_glViewport, "glViewport")
    load(gl_glTexCoordP2uiv, "glTexCoordP2uiv")
    load(gl_glIsTransformFeedback, "glIsTransformFeedback")
    load(gl_glBindTextures, "glBindTextures")
    load(gl_glDeleteSync, "glDeleteSync")
    load(gl_glNamedFramebufferTexture, "glNamedFramebufferTexture")
    load(gl_glGetnConvolutionFilter, "glGetnConvolutionFilter")
    load(gl_glTextureSubImage1D, "glTextureSubImage1D")
    load(gl_glShaderBinary, "glShaderBinary")
    load(gl_glGetTexParameterfv, "glGetTexParameterfv")
    load(gl_glCompressedTexImage2D, "glCompressedTexImage2D")
    load(gl_glCopyTexSubImage1D, "glCopyTexSubImage1D")
    load(gl_glUseProgramStages, "glUseProgramStages")
    load(gl_glVertexAttribL4d, "glVertexAttribL4d")
    load(gl_glGetProgramResourceLocation, "glGetProgramResourceLocation")
    load(gl_glClearColor, "glClearColor")
    load(gl_glCheckFramebufferStatus, "glCheckFramebufferStatus")
    load(gl_glTexImage1D, "glTexImage1D")
    load(gl_glVertexAttribP2ui, "glVertexAttribP2ui")
    load(gl_glTexCoordP3ui, "glTexCoordP3ui")
    load(gl_glGetString, "glGetString")
    load(gl_glUniformMatrix3dv, "glUniformMatrix3dv")
    load(gl_glGetInteger64i_v, "glGetInteger64i_v")
    load(gl_glMapNamedBuffer, "glMapNamedBuffer")
    load(gl_glCreateRenderbuffers, "glCreateRenderbuffers")
    load(gl_glBindTransformFeedback, "glBindTransformFeedback")
    load(gl_glClearNamedFramebufferfi, "glClearNamedFramebufferfi")
    load(gl_glBlendFuncSeparatei, "glBlendFuncSeparatei")
    load(gl_glGetTextureParameterIuiv, "glGetTextureParameterIuiv")
    load(gl_glDeleteTextures, "glDeleteTextures")
    load(gl_glProgramUniformMatrix4dv, "glProgramUniformMatrix4dv")
    load(gl_glBeginQueryIndexed, "glBeginQueryIndexed")
    load(gl_glViewportArrayv, "glViewportArrayv")
    load(gl_glVertexArrayElementBuffer, "glVertexArrayElementBuffer")
    load(gl_glGetTexParameteriv, "glGetTexParameteriv")
    load(gl_glGetStringi, "glGetStringi")
    load(gl_glTexCoordP3uiv, "glTexCoordP3uiv")
    load(gl_glDebugMessageControl, "glDebugMessageControl")
    load(gl_glVertexAttrib2d, "glVertexAttrib2d")
    load(gl_glCreateSamplers, "glCreateSamplers")
    load(gl_glGetProgramResourceLocationIndex, "glGetProgramResourceLocationIndex")
    load(gl_glGetInteger64v, "glGetInteger64v")
    load(gl_glMapBuffer, "glMapBuffer")
    load(gl_glVertexAttribP2uiv, "glVertexAttribP2uiv")
    load(gl_glUniformMatrix3fv, "glUniformMatrix3fv")
    load(gl_glStencilMask, "glStencilMask")
    load(gl_glVertexAttrib2sv, "glVertexAttrib2sv")
    load(gl_glVertexAttrib4ubv, "glVertexAttrib4ubv")
    load(gl_glIsVertexArray, "glIsVertexArray")
    load(gl_glGetCompressedTexImage, "glGetCompressedTexImage")
    load(gl_glBeginTransformFeedback, "glBeginTransformFeedback")
    load(gl_glTexCoordP4ui, "glTexCoordP4ui")
    load(gl_glNamedRenderbufferStorage, "glNamedRenderbufferStorage")
    load(gl_glGetDebugMessageLog, "glGetDebugMessageLog")
    load(gl_glGetNamedFramebufferParameteriv, "glGetNamedFramebufferParameteriv")
    load(gl_glGetSubroutineIndex, "glGetSubroutineIndex")
    load(gl_glBindBuffersBase, "glBindBuffersBase")
    load(gl_glMapNamedBufferRange, "glMapNamedBufferRange")
    load(gl_glGetQueryiv, "glGetQueryiv")
    load(gl_glVertexP2ui, "glVertexP2ui")
    load(gl_glClearNamedFramebufferfv, "glClearNamedFramebufferfv")
    load(gl_glTextureStorage1D, "glTextureStorage1D")
    load(gl_glBindVertexArray, "glBindVertexArray")
    load(gl_glProgramUniformMatrix2x3dv, "glProgramUniformMatrix2x3dv")
    load(gl_glNamedBufferSubData, "glNamedBufferSubData")

fail:
    return code;
}

ErrorCode dbc_libLoadGL(DBCLoaderFunc nullable loadfunc) {
    if (isLoaded) { return ERR_SUCCESS; }
    if (loadfunc) { loader = loadfunc; } else { loader = dbc_librarySymbol; }

    ErrorCode code = ERR_SUCCESS;
    strbuf path = dbc_strbufStack(4096);

    try(dbc_libraryLocate("libGL.so", &path)) {
        goto end;
    }

    try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &libGL)) {
        goto end;
    }

    try(loadBlock0()) { goto end; }

end:
    if (code) {
        DBC_TRACE("Loader reports that GL failed to load: {code}", code);
        dbc_libraryClose(libGL);
        libGL = NULL;
        return code;
    }

    isLoaded = true;
    return code;
}

void dbc_libUnloadGL(void) {
    if (isLoaded) {
        dbc_libraryClose(libGL);
        isLoaded = false;
        libGL = NULL;
    }
}

bool dbc_libIsLoadedGL(void) { return isLoaded; }

bool dbc_libIsAvailableGL(void) {
    strbuf path = dbc_strbufStack(4096);

    ErrorCode code;
    try(dbc_libraryLocate("libGL.so", &path)) { return false; }

    return true;
}

#else

ErrorCode dbc_libLoadGL(DBCLoaderFunc nullable loadfunc) { return ERR_COMPILED_WITHOUT_SUPPORT; }
void dbc_libUnloadGL(void) { /* NO OP */ }
bool dbc_libIsLoadedGL(void) { return false; }
bool dbc_libIsAvailableGL(void) { return false; }

#endif
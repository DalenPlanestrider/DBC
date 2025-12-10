#ifndef DBC_LIB_GLES_H
#define DBC_LIB_GLES_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_GLES_PRESENT
//block 0
#include <GLES3/gl3.h>

typedef void (*GLDEBUGPROC)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);

#if !DBC_LIBRARY_GLES_STATIC
typedef void  (*PFN_glVertexAttribI4uiv)(GLuint index, const GLuint * v);
typedef GLboolean (*PFN_glIsEnabled)(GLenum cap);
typedef void  (*PFN_glPrimitiveBoundingBox)(GLfloat minX, GLfloat minY, GLfloat minZ, GLfloat minW, GLfloat maxX, GLfloat maxY, GLfloat maxZ, GLfloat maxW);
typedef void  (*PFN_glProgramUniform4uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glTexParameterIuiv)(GLenum target, GLenum pname, const GLuint * params);
typedef void  (*PFN_glSampleMaski)(GLuint maskNumber, GLbitfield mask);
typedef void  (*PFN_glDrawElementsBaseVertex)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLint basevertex);
typedef GLuint (*PFN_glCreateShader)(GLenum type);
typedef void  (*PFN_glUniform4iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glStencilOp)(GLenum fail, GLenum zfail, GLenum zpass);
typedef void  (*PFN_glRenderbufferStorage)(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glTexStorage2DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations);
typedef void  (*PFN_glGetMultisamplefv)(GLenum pname, GLuint index, GLfloat * val);
typedef void  (*PFN_glDeleteProgram)(GLuint program);
typedef void  (*PFN_glBindVertexBuffer)(GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride);
typedef void  (*PFN_glColorMask)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
typedef void  (*PFN_glGenRenderbuffers)(GLsizei n, GLuint * renderbuffers);
typedef void * (*PFN_glMapBufferRange)(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access);
typedef void  (*PFN_glUniformMatrix4x3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glGetActiveAttrib)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLint * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glStencilOpSeparate)(GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass);
typedef GLboolean (*PFN_glIsEnabledi)(GLenum target, GLuint index);
typedef void  (*PFN_glGenBuffers)(GLsizei n, GLuint * buffers);
typedef void  (*PFN_glDeleteProgramPipelines)(GLsizei n, const GLuint * pipelines);
typedef void  (*PFN_glSamplerParameterIiv)(GLuint sampler, GLenum pname, const GLint * param);
typedef void  (*PFN_glPolygonOffset)(GLfloat factor, GLfloat units);
typedef GLuint (*PFN_glCreateShaderProgramv)(GLenum type, GLsizei count, const GLchar *const* strings);
typedef void  (*PFN_glGetIntegeri_v)(GLenum target, GLuint index, GLint * data);
typedef void  (*PFN_glUniform4ui)(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void  (*PFN_glGetActiveUniformsiv)(GLuint program, GLsizei uniformCount, const GLuint * uniformIndices, GLenum pname, GLint * params);
typedef void  (*PFN_glGetRenderbufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glEndQuery)(GLenum target);
typedef void  (*PFN_glTexStorage3D)(GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth);
typedef void  (*PFN_glGetVertexAttribPointerv)(GLuint index, GLenum pname, void ** pointer);
typedef void  (*PFN_glVertexAttribIFormat)(GLuint attribindex, GLint size, GLenum type, GLuint relativeoffset);
typedef void  (*PFN_glTexParameterf)(GLenum target, GLenum pname, GLfloat param);
typedef void  (*PFN_glBlendBarrier)();
typedef void  (*PFN_glGetFramebufferAttachmentParameteriv)(GLenum target, GLenum attachment, GLenum pname, GLint * params);
typedef void  (*PFN_glRenderbufferStorageMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glEnable)(GLenum cap);
typedef void  (*PFN_glGenSamplers)(GLsizei count, GLuint * samplers);
typedef void  (*PFN_glProgramUniform2iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glGetnUniformiv)(GLuint program, GLint location, GLsizei bufSize, GLint * params);
typedef void  (*PFN_glUniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void  (*PFN_glTexParameterfv)(GLenum target, GLenum pname, const GLfloat * params);
typedef void  (*PFN_glBlendColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void  (*PFN_glUniformMatrix2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glColorMaski)(GLuint index, GLboolean r, GLboolean g, GLboolean b, GLboolean a);
typedef void  (*PFN_glInvalidateFramebuffer)(GLenum target, GLsizei numAttachments, const GLenum * attachments);
typedef void  (*PFN_glProgramUniform4iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glClearStencil)(GLint s);
typedef GLsync (*PFN_glFenceSync)(GLenum condition, GLbitfield flags);
typedef void  (*PFN_glDrawElementsIndirect)(GLenum mode, GLenum type, const void * indirect);
typedef void  (*PFN_glDeleteQueries)(GLsizei n, const GLuint * ids);
typedef void  (*PFN_glProgramUniformMatrix3x2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glSamplerParameterIuiv)(GLuint sampler, GLenum pname, const GLuint * param);
typedef void  (*PFN_glTexParameteri)(GLenum target, GLenum pname, GLint param);
typedef void  (*PFN_glVertexAttribIPointer)(GLuint index, GLint size, GLenum type, GLsizei stride, const void * pointer);
typedef void  (*PFN_glDebugMessageInsert)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar * buf);
typedef void  (*PFN_glGenFramebuffers)(GLsizei n, GLuint * framebuffers);
typedef void  (*PFN_glEndTransformFeedback)();
typedef void  (*PFN_glDrawElementsInstanced)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount);
typedef GLuint (*PFN_glGetUniformBlockIndex)(GLuint program, const GLchar * uniformBlockName);
typedef void  (*PFN_glGetIntegerv)(GLenum pname, GLint * data);
typedef GLboolean (*PFN_glIsFramebuffer)(GLuint framebuffer);
typedef void  (*PFN_glTexStorage3DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLboolean fixedsamplelocations);
typedef void  (*PFN_glTexParameteriv)(GLenum target, GLenum pname, const GLint * params);
typedef void  (*PFN_glProgramUniform2ui)(GLuint program, GLint location, GLuint v0, GLuint v1);
typedef void  (*PFN_glGetSamplerParameterIiv)(GLuint sampler, GLenum pname, GLint * params);
typedef void  (*PFN_glGenTextures)(GLsizei n, GLuint * textures);
typedef void  (*PFN_glCopyBufferSubData)(GLenum readTarget, GLenum writeTarget, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size);
typedef void  (*PFN_glFramebufferParameteri)(GLenum target, GLenum pname, GLint param);
typedef void  (*PFN_glVertexAttribBinding)(GLuint attribindex, GLuint bindingindex);
typedef void  (*PFN_glCopyImageSubData)(GLuint srcName, GLenum srcTarget, GLint srcLevel, GLint srcX, GLint srcY, GLint srcZ, GLuint dstName, GLenum dstTarget, GLint dstLevel, GLint dstX, GLint dstY, GLint dstZ, GLsizei srcWidth, GLsizei srcHeight, GLsizei srcDepth);
typedef GLboolean (*PFN_glUnmapBuffer)(GLenum target);
typedef void  (*PFN_glProgramUniform4ui)(GLuint program, GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void  (*PFN_glUniform4fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttribDivisor)(GLuint index, GLuint divisor);
typedef void  (*PFN_glBindFramebuffer)(GLenum target, GLuint framebuffer);
typedef void  (*PFN_glReadBuffer)(GLenum src);
typedef void  (*PFN_glGetUniformIndices)(GLuint program, GLsizei uniformCount, const GLchar *const* uniformNames, GLuint * uniformIndices);
typedef void  (*PFN_glFinish)();
typedef void  (*PFN_glUniformMatrix2x3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBlendEquation)(GLenum mode);
typedef void  (*PFN_glGenTransformFeedbacks)(GLsizei n, GLuint * ids);
typedef void  (*PFN_glDeleteRenderbuffers)(GLsizei n, const GLuint * renderbuffers);
typedef void  (*PFN_glVertexAttrib3f)(GLuint index, GLfloat x, GLfloat y, GLfloat z);
typedef void  (*PFN_glSamplerParameterf)(GLuint sampler, GLenum pname, GLfloat param);
typedef void  (*PFN_glGetProgramPipelineInfoLog)(GLuint pipeline, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glInvalidateSubFramebuffer)(GLenum target, GLsizei numAttachments, const GLenum * attachments, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glPopDebugGroup)();
typedef void  (*PFN_glObjectLabel)(GLenum identifier, GLuint name, GLsizei length, const GLchar * label);
typedef void  (*PFN_glCullFace)(GLenum mode);
typedef GLint (*PFN_glGetUniformLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glUniform4i)(GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
typedef void  (*PFN_glFramebufferRenderbuffer)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
typedef void  (*PFN_glGetAttachedShaders)(GLuint program, GLsizei maxCount, GLsizei * count, GLuint * shaders);
typedef void  (*PFN_glSamplerParameterfv)(GLuint sampler, GLenum pname, const GLfloat * param);
typedef void  (*PFN_glCopyTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border);
typedef void  (*PFN_glGetVertexAttribfv)(GLuint index, GLenum pname, GLfloat * params);
typedef void  (*PFN_glGetFloatv)(GLenum pname, GLfloat * data);
typedef void  (*PFN_glGetFramebufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glValidateProgram)(GLuint program);
typedef void  (*PFN_glGenVertexArrays)(GLsizei n, GLuint * arrays);
typedef void  (*PFN_glGetSamplerParameterIuiv)(GLuint sampler, GLenum pname, GLuint * params);
typedef void  (*PFN_glReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void * pixels);
typedef void  (*PFN_glGetVertexAttribIiv)(GLuint index, GLenum pname, GLint * params);
typedef void  (*PFN_glBindImageTexture)(GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format);
typedef void  (*PFN_glGetInternalformativ)(GLenum target, GLenum internalformat, GLenum pname, GLsizei count, GLint * params);
typedef void  (*PFN_glGetnUniformuiv)(GLuint program, GLint location, GLsizei bufSize, GLuint * params);
typedef void  (*PFN_glUniform4uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glSamplerParameteri)(GLuint sampler, GLenum pname, GLint param);
typedef GLint (*PFN_glGetAttribLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetActiveUniform)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLint * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glBlendEquationSeparate)(GLenum modeRGB, GLenum modeAlpha);
typedef void  (*PFN_glFlush)();
typedef void  (*PFN_glDeleteSamplers)(GLsizei count, const GLuint * samplers);
typedef void  (*PFN_glValidateProgramPipeline)(GLuint pipeline);
typedef void  (*PFN_glGetProgramPipelineiv)(GLuint pipeline, GLenum pname, GLint * params);
typedef void  (*PFN_glFlushMappedBufferRange)(GLenum target, GLintptr offset, GLsizeiptr length);
typedef void  (*PFN_glObjectPtrLabel)(const void * ptr, GLsizei length, const GLchar * label);
typedef void  (*PFN_glSamplerParameteriv)(GLuint sampler, GLenum pname, const GLint * param);
typedef GLuint (*PFN_glCreateProgram)();
typedef void  (*PFN_glProgramUniformMatrix3x4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glEnableVertexAttribArray)(GLuint index);
typedef void  (*PFN_glGenProgramPipelines)(GLsizei n, GLuint * pipelines);
typedef void  (*PFN_glVertexAttribFormat)(GLuint attribindex, GLint size, GLenum type, GLboolean normalized, GLuint relativeoffset);
typedef void  (*PFN_glPatchParameteri)(GLenum pname, GLint value);
typedef void  (*PFN_glUniformMatrix2x4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glVertexAttrib4f)(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
typedef void  (*PFN_glGetVertexAttribIuiv)(GLuint index, GLenum pname, GLuint * params);
typedef void  (*PFN_glDebugMessageCallback)(GLDEBUGPROC callback, const void * userParam);
typedef void  (*PFN_glReadnPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLsizei bufSize, void * data);
typedef void  (*PFN_glUniformBlockBinding)(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding);
typedef void  (*PFN_glDeleteShader)(GLuint shader);
typedef void  (*PFN_glVertexAttrib3fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glFramebufferTextureLayer)(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer);
typedef GLenum (*PFN_glGetGraphicsResetStatus)();
typedef GLint (*PFN_glGetFragDataLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetQueryObjectuiv)(GLuint id, GLenum pname, GLuint * params);
typedef void  (*PFN_glGenerateMipmap)(GLenum target);
typedef void  (*PFN_glEnablei)(GLenum target, GLuint index);
typedef void  (*PFN_glGetVertexAttribiv)(GLuint index, GLenum pname, GLint * params);
typedef void  (*PFN_glProgramUniformMatrix2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glUseProgram)(GLuint program);
typedef GLuint (*PFN_glGetProgramResourceIndex)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void  (*PFN_glGetSamplerParameterfv)(GLuint sampler, GLenum pname, GLfloat * params);
typedef void  (*PFN_glProgramUniform1f)(GLuint program, GLint location, GLfloat v0);
typedef void  (*PFN_glGetBooleani_v)(GLenum target, GLuint index, GLboolean * data);
typedef void  (*PFN_glTexParameterIiv)(GLenum target, GLenum pname, const GLint * params);
typedef void  (*PFN_glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glGetUniformfv)(GLuint program, GLint location, GLfloat * params);
typedef void  (*PFN_glDeleteSync)(GLsync sync);
typedef void  (*PFN_glDrawElementsInstancedBaseVertex)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount, GLint basevertex);
typedef void  (*PFN_glProgramBinary)(GLuint program, GLenum binaryFormat, const void * binary, GLsizei length);
typedef void  (*PFN_glProgramUniform2uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glCompressedTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void * data);
typedef GLboolean (*PFN_glIsBuffer)(GLuint buffer);
typedef void  (*PFN_glUseProgramStages)(GLuint pipeline, GLbitfield stages, GLuint program);
typedef GLint (*PFN_glGetProgramResourceLocation)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void  (*PFN_glGetBooleanv)(GLenum pname, GLboolean * data);
typedef void  (*PFN_glGetSamplerParameteriv)(GLuint sampler, GLenum pname, GLint * params);
typedef void  (*PFN_glTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glGetInteger64i_v)(GLenum target, GLuint index, GLint64 * data);
typedef void  (*PFN_glTexStorage2D)(GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glGetActiveUniformBlockName)(GLuint program, GLuint uniformBlockIndex, GLsizei bufSize, GLsizei * length, GLchar * uniformBlockName);
typedef void  (*PFN_glBlendEquationSeparatei)(GLuint buf, GLenum modeRGB, GLenum modeAlpha);
typedef void  (*PFN_glDeleteTextures)(GLsizei n, const GLuint * textures);
typedef void  (*PFN_glGenQueries)(GLsizei n, GLuint * ids);
typedef void  (*PFN_glBufferData)(GLenum target, GLsizeiptr size, const void * data, GLenum usage);
typedef void  (*PFN_glDebugMessageControl)(GLenum source, GLenum type, GLenum severity, GLsizei count, const GLuint * ids, GLboolean enabled);
typedef void  (*PFN_glGetBufferParameteri64v)(GLenum target, GLenum pname, GLint64 * params);
typedef void  (*PFN_glProgramUniform1fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glGetInteger64v)(GLenum pname, GLint64 * data);
typedef void  (*PFN_glUniformMatrix3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef GLuint (*PFN_glGetDebugMessageLog)(GLuint count, GLsizei bufSize, GLenum * sources, GLenum * types, GLuint * ids, GLenum * severities, GLsizei * lengths, GLchar * messageLog);
typedef void  (*PFN_glProgramParameteri)(GLuint program, GLenum pname, GLint value);
typedef void  (*PFN_glGetQueryiv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glGetBufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glGetActiveUniformBlockiv)(GLuint program, GLuint uniformBlockIndex, GLenum pname, GLint * params);
typedef void  (*PFN_glScissor)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glDeleteTransformFeedbacks)(GLsizei n, const GLuint * ids);
typedef void  (*PFN_glDrawRangeElements)(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void * indices);
typedef void  (*PFN_glTexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glUniform2iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glGetObjectLabel)(GLenum identifier, GLuint name, GLsizei bufSize, GLsizei * length, GLchar * label);
typedef void  (*PFN_glDepthRangef)(GLfloat n, GLfloat f);
typedef void  (*PFN_glVertexAttrib4fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glUniform3i)(GLint location, GLint v0, GLint v1, GLint v2);
typedef void  (*PFN_glTexBuffer)(GLenum target, GLenum internalformat, GLuint buffer);
typedef GLboolean (*PFN_glIsProgram)(GLuint program);
typedef GLenum (*PFN_glClientWaitSync)(GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef void  (*PFN_glProgramUniform1uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glPixelStorei)(GLenum pname, GLint param);
typedef void  (*PFN_glGetProgramResourceName)(GLuint program, GLenum programInterface, GLuint index, GLsizei bufSize, GLsizei * length, GLchar * name);
typedef void  (*PFN_glCopyTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glProgramUniformMatrix4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glProgramUniform1i)(GLuint program, GLint location, GLint v0);
typedef void  (*PFN_glGetUniformiv)(GLuint program, GLint location, GLint * params);
typedef void  (*PFN_glHint)(GLenum target, GLenum mode);
typedef void  (*PFN_glDrawRangeElementsBaseVertex)(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void * indices, GLint basevertex);
typedef void  (*PFN_glDeleteVertexArrays)(GLsizei n, const GLuint * arrays);
typedef void  (*PFN_glGetSynciv)(GLsync sync, GLenum pname, GLsizei count, GLsizei * length, GLint * values);
typedef void  (*PFN_glBindAttribLocation)(GLuint program, GLuint index, const GLchar * name);
typedef void  (*PFN_glCompressedTexImage3D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniform2ui)(GLint location, GLuint v0, GLuint v1);
typedef void  (*PFN_glShaderSource)(GLuint shader, GLsizei count, const GLchar *const* string, const GLint * length);
typedef GLboolean (*PFN_glIsProgramPipeline)(GLuint pipeline);
typedef void  (*PFN_glGetTexLevelParameterfv)(GLenum target, GLint level, GLenum pname, GLfloat * params);
typedef void  (*PFN_glProgramUniform3iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glUniform1uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glDispatchCompute)(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
typedef void  (*PFN_glProgramUniformMatrix2x3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBlendEquationi)(GLuint buf, GLenum mode);
typedef void  (*PFN_glGetBufferPointerv)(GLenum target, GLenum pname, void ** params);
typedef void  (*PFN_glDrawBuffers)(GLsizei n, const GLenum * bufs);
typedef void  (*PFN_glUniformMatrix3x2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glGetPointerv)(GLenum pname, void ** params);
typedef void  (*PFN_glFramebufferTexture)(GLenum target, GLenum attachment, GLuint texture, GLint level);
typedef void  (*PFN_glCompressedTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glVertexAttrib1f)(GLuint index, GLfloat x);
typedef void  (*PFN_glTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glBindProgramPipeline)(GLuint pipeline);
typedef void  (*PFN_glClear)(GLbitfield mask);
typedef GLboolean (*PFN_glIsQuery)(GLuint id);
typedef void  (*PFN_glUniform1f)(GLint location, GLfloat v0);
typedef void  (*PFN_glGetTexLevelParameteriv)(GLenum target, GLint level, GLenum pname, GLint * params);
typedef void  (*PFN_glBindBuffer)(GLenum target, GLuint buffer);
typedef void  (*PFN_glDetachShader)(GLuint program, GLuint shader);
typedef void  (*PFN_glBlendFunci)(GLuint buf, GLenum src, GLenum dst);
typedef void  (*PFN_glResumeTransformFeedback)();
typedef void  (*PFN_glActiveShaderProgram)(GLuint pipeline, GLuint program);
typedef void  (*PFN_glBindRenderbuffer)(GLenum target, GLuint renderbuffer);
typedef void  (*PFN_glDeleteBuffers)(GLsizei n, const GLuint * buffers);
typedef void  (*PFN_glGetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glVertexAttrib2f)(GLuint index, GLfloat x, GLfloat y);
typedef void  (*PFN_glTexBufferRange)(GLenum target, GLenum internalformat, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void  (*PFN_glGetProgramResourceiv)(GLuint program, GLenum programInterface, GLuint index, GLsizei propCount, const GLenum * props, GLsizei count, GLsizei * length, GLint * params);
typedef void  (*PFN_glClearDepthf)(GLfloat d);
typedef void  (*PFN_glProgramUniform3ui)(GLuint program, GLint location, GLuint v0, GLuint v1, GLuint v2);
typedef void  (*PFN_glProgramUniform3f)(GLuint program, GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void  (*PFN_glUniform1fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttribI4i)(GLuint index, GLint x, GLint y, GLint z, GLint w);
typedef GLboolean (*PFN_glIsRenderbuffer)(GLuint renderbuffer);
typedef void  (*PFN_glDispatchComputeIndirect)(GLintptr indirect);
typedef void  (*PFN_glProgramUniform4f)(GLuint program, GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void  (*PFN_glBindBufferBase)(GLenum target, GLuint index, GLuint buffer);
typedef void  (*PFN_glGetProgramBinary)(GLuint program, GLsizei bufSize, GLsizei * length, GLenum * binaryFormat, void * binary);
typedef void  (*PFN_glVertexAttrib1fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glGetUniformuiv)(GLuint program, GLint location, GLuint * params);
typedef void  (*PFN_glMemoryBarrier)(GLbitfield barriers);
typedef void  (*PFN_glGetShaderPrecisionFormat)(GLenum shadertype, GLenum precisiontype, GLint * range, GLint * precision);
typedef void  (*PFN_glCopyTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glDisable)(GLenum cap);
typedef void  (*PFN_glBlendFunc)(GLenum sfactor, GLenum dfactor);
typedef void  (*PFN_glDrawArrays)(GLenum mode, GLint first, GLsizei count);
typedef void  (*PFN_glVertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void * pointer);
typedef void  (*PFN_glDepthFunc)(GLenum func);
typedef void  (*PFN_glPushDebugGroup)(GLenum source, GLuint id, GLsizei length, const GLchar * message);
typedef void  (*PFN_glMemoryBarrierByRegion)(GLbitfield barriers);
typedef void  (*PFN_glActiveTexture)(GLenum texture);
typedef void  (*PFN_glTexImage3D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glGetTexParameterIiv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glUniformMatrix3x4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glUniform2f)(GLint location, GLfloat v0, GLfloat v1);
typedef void  (*PFN_glDepthMask)(GLboolean flag);
typedef void  (*PFN_glBindSampler)(GLuint unit, GLuint sampler);
typedef void  (*PFN_glAttachShader)(GLuint program, GLuint shader);
typedef void  (*PFN_glGetShaderSource)(GLuint shader, GLsizei bufSize, GLsizei * length, GLchar * source);
typedef void  (*PFN_glUniform3iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glFramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef void  (*PFN_glUniform1i)(GLint location, GLint v0);
typedef void  (*PFN_glProgramUniformMatrix4x2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBlendFuncSeparate)(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
typedef void  (*PFN_glVertexAttrib2fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glProgramUniform2f)(GLuint program, GLint location, GLfloat v0, GLfloat v1);
typedef void  (*PFN_glProgramUniform1iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef GLboolean (*PFN_glIsSampler)(GLuint sampler);
typedef void  (*PFN_glGetObjectPtrLabel)(const void * ptr, GLsizei bufSize, GLsizei * length, GLchar * label);
typedef void  (*PFN_glUniform2uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glDrawArraysIndirect)(GLenum mode, const void * indirect);
typedef void  (*PFN_glProgramUniform3fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glMinSampleShading)(GLfloat value);
typedef void  (*PFN_glFrontFace)(GLenum mode);
typedef GLboolean (*PFN_glIsShader)(GLuint shader);
typedef void  (*PFN_glLineWidth)(GLfloat width);
typedef void  (*PFN_glVertexAttribI4iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glCompileShader)(GLuint shader);
typedef void  (*PFN_glUniform2fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glDeleteFramebuffers)(GLsizei n, const GLuint * framebuffers);
typedef void  (*PFN_glTransformFeedbackVaryings)(GLuint program, GLsizei count, const GLchar *const* varyings, GLenum bufferMode);
typedef void  (*PFN_glDrawArraysInstanced)(GLenum mode, GLint first, GLsizei count, GLsizei instancecount);
typedef void  (*PFN_glBlitFramebuffer)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
typedef void  (*PFN_glProgramUniform4fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glProgramUniformMatrix2x4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glUniform3ui)(GLint location, GLuint v0, GLuint v1, GLuint v2);
typedef void  (*PFN_glGetShaderiv)(GLuint shader, GLenum pname, GLint * params);
typedef void  (*PFN_glGetTexParameterIuiv)(GLenum target, GLenum pname, GLuint * params);
typedef void  (*PFN_glClearBufferfi)(GLenum buffer, GLint drawbuffer, GLfloat depth, GLint stencil);
typedef GLboolean (*PFN_glIsSync)(GLsync sync);
typedef void  (*PFN_glBufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void * data);
typedef void  (*PFN_glLinkProgram)(GLuint program);
typedef void  (*PFN_glSampleCoverage)(GLfloat value, GLboolean invert);
typedef void  (*PFN_glBindTexture)(GLenum target, GLuint texture);
typedef void  (*PFN_glProgramUniform1ui)(GLuint program, GLint location, GLuint v0);
typedef void  (*PFN_glProgramUniform2fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glUniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glPauseTransformFeedback)();
typedef void  (*PFN_glUniform2i)(GLint location, GLint v0, GLint v1);
typedef void  (*PFN_glProgramUniform3i)(GLuint program, GLint location, GLint v0, GLint v1, GLint v2);
typedef GLboolean (*PFN_glIsTexture)(GLuint texture);
typedef void  (*PFN_glClearBufferfv)(GLenum buffer, GLint drawbuffer, const GLfloat * value);
typedef void  (*PFN_glBindBufferRange)(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void  (*PFN_glGetProgramiv)(GLuint program, GLenum pname, GLint * params);
typedef void  (*PFN_glProgramUniform4i)(GLuint program, GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
typedef void  (*PFN_glStencilFunc)(GLenum func, GLint ref, GLuint mask);
typedef void  (*PFN_glClearBufferiv)(GLenum buffer, GLint drawbuffer, const GLint * value);
typedef void  (*PFN_glGetTransformFeedbackVarying)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLsizei * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glUniform1iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glUniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void  (*PFN_glVertexBindingDivisor)(GLuint bindingindex, GLuint divisor);
typedef void  (*PFN_glBeginQuery)(GLenum target, GLuint id);
typedef void  (*PFN_glGetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glProgramUniform2i)(GLuint program, GLint location, GLint v0, GLint v1);
typedef void  (*PFN_glStencilFuncSeparate)(GLenum face, GLenum func, GLint ref, GLuint mask);
typedef void  (*PFN_glVertexAttribI4ui)(GLuint index, GLuint x, GLuint y, GLuint z, GLuint w);
typedef void  (*PFN_glClearBufferuiv)(GLenum buffer, GLint drawbuffer, const GLuint * value);
typedef GLboolean (*PFN_glIsTransformFeedback)(GLuint id);
typedef void  (*PFN_glDisableVertexAttribArray)(GLuint index);
typedef void  (*PFN_glProgramUniform3uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glShaderBinary)(GLsizei count, const GLuint * shaders, GLenum binaryFormat, const void * binary, GLsizei length);
typedef void  (*PFN_glProgramUniformMatrix4x3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glGetTexParameterfv)(GLenum target, GLenum pname, GLfloat * params);
typedef void  (*PFN_glWaitSync)(GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef void  (*PFN_glGetProgramInterfaceiv)(GLuint program, GLenum programInterface, GLenum pname, GLint * params);
typedef void  (*PFN_glCompressedTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniformMatrix4x2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glGetnUniformfv)(GLuint program, GLint location, GLsizei bufSize, GLfloat * params);
typedef void  (*PFN_glClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef GLenum (*PFN_glCheckFramebufferStatus)(GLenum target);
typedef void  (*PFN_glUniform1ui)(GLint location, GLuint v0);
typedef GLubyte * (*PFN_glGetString)(GLenum name);
typedef void  (*PFN_glBindTransformFeedback)(GLenum target, GLuint id);
typedef void  (*PFN_glBlendFuncSeparatei)(GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha);
typedef void  (*PFN_glUniform3fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glGetTexParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef GLubyte * (*PFN_glGetStringi)(GLenum name, GLuint index);
typedef void  (*PFN_glDisablei)(GLenum target, GLuint index);
typedef GLenum (*PFN_glGetError)();
typedef void  (*PFN_glProgramUniformMatrix3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void * indices);
typedef GLboolean (*PFN_glIsVertexArray)(GLuint array);
typedef void  (*PFN_glStencilMask)(GLuint mask);
typedef void  (*PFN_glBeginTransformFeedback)(GLenum primitiveMode);
typedef void  (*PFN_glReleaseShaderCompiler)();
typedef void  (*PFN_glUniform3uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glBindVertexArray)(GLuint array);
typedef void  (*PFN_glStencilMaskSeparate)(GLenum face, GLuint mask);

extern PFN_glVertexAttribI4uiv __dbc_gles_glVertexAttribI4uiv;
extern PFN_glIsEnabled __dbc_gles_glIsEnabled;
extern PFN_glPrimitiveBoundingBox __dbc_gles_glPrimitiveBoundingBox;
extern PFN_glProgramUniform4uiv __dbc_gles_glProgramUniform4uiv;
extern PFN_glTexParameterIuiv __dbc_gles_glTexParameterIuiv;
extern PFN_glSampleMaski __dbc_gles_glSampleMaski;
extern PFN_glDrawElementsBaseVertex __dbc_gles_glDrawElementsBaseVertex;
extern PFN_glCreateShader __dbc_gles_glCreateShader;
extern PFN_glUniform4iv __dbc_gles_glUniform4iv;
extern PFN_glStencilOp __dbc_gles_glStencilOp;
extern PFN_glRenderbufferStorage __dbc_gles_glRenderbufferStorage;
extern PFN_glTexStorage2DMultisample __dbc_gles_glTexStorage2DMultisample;
extern PFN_glGetMultisamplefv __dbc_gles_glGetMultisamplefv;
extern PFN_glDeleteProgram __dbc_gles_glDeleteProgram;
extern PFN_glBindVertexBuffer __dbc_gles_glBindVertexBuffer;
extern PFN_glColorMask __dbc_gles_glColorMask;
extern PFN_glGenRenderbuffers __dbc_gles_glGenRenderbuffers;
extern PFN_glMapBufferRange __dbc_gles_glMapBufferRange;
extern PFN_glUniformMatrix4x3fv __dbc_gles_glUniformMatrix4x3fv;
extern PFN_glGetActiveAttrib __dbc_gles_glGetActiveAttrib;
extern PFN_glStencilOpSeparate __dbc_gles_glStencilOpSeparate;
extern PFN_glIsEnabledi __dbc_gles_glIsEnabledi;
extern PFN_glGenBuffers __dbc_gles_glGenBuffers;
extern PFN_glDeleteProgramPipelines __dbc_gles_glDeleteProgramPipelines;
extern PFN_glSamplerParameterIiv __dbc_gles_glSamplerParameterIiv;
extern PFN_glPolygonOffset __dbc_gles_glPolygonOffset;
extern PFN_glCreateShaderProgramv __dbc_gles_glCreateShaderProgramv;
extern PFN_glGetIntegeri_v __dbc_gles_glGetIntegeri_v;
extern PFN_glUniform4ui __dbc_gles_glUniform4ui;
extern PFN_glGetActiveUniformsiv __dbc_gles_glGetActiveUniformsiv;
extern PFN_glGetRenderbufferParameteriv __dbc_gles_glGetRenderbufferParameteriv;
extern PFN_glEndQuery __dbc_gles_glEndQuery;
extern PFN_glTexStorage3D __dbc_gles_glTexStorage3D;
extern PFN_glGetVertexAttribPointerv __dbc_gles_glGetVertexAttribPointerv;
extern PFN_glVertexAttribIFormat __dbc_gles_glVertexAttribIFormat;
extern PFN_glTexParameterf __dbc_gles_glTexParameterf;
extern PFN_glBlendBarrier __dbc_gles_glBlendBarrier;
extern PFN_glGetFramebufferAttachmentParameteriv __dbc_gles_glGetFramebufferAttachmentParameteriv;
extern PFN_glRenderbufferStorageMultisample __dbc_gles_glRenderbufferStorageMultisample;
extern PFN_glEnable __dbc_gles_glEnable;
extern PFN_glGenSamplers __dbc_gles_glGenSamplers;
extern PFN_glProgramUniform2iv __dbc_gles_glProgramUniform2iv;
extern PFN_glGetnUniformiv __dbc_gles_glGetnUniformiv;
extern PFN_glUniform4f __dbc_gles_glUniform4f;
extern PFN_glTexParameterfv __dbc_gles_glTexParameterfv;
extern PFN_glBlendColor __dbc_gles_glBlendColor;
extern PFN_glUniformMatrix2fv __dbc_gles_glUniformMatrix2fv;
extern PFN_glColorMaski __dbc_gles_glColorMaski;
extern PFN_glInvalidateFramebuffer __dbc_gles_glInvalidateFramebuffer;
extern PFN_glProgramUniform4iv __dbc_gles_glProgramUniform4iv;
extern PFN_glClearStencil __dbc_gles_glClearStencil;
extern PFN_glFenceSync __dbc_gles_glFenceSync;
extern PFN_glDrawElementsIndirect __dbc_gles_glDrawElementsIndirect;
extern PFN_glDeleteQueries __dbc_gles_glDeleteQueries;
extern PFN_glProgramUniformMatrix3x2fv __dbc_gles_glProgramUniformMatrix3x2fv;
extern PFN_glSamplerParameterIuiv __dbc_gles_glSamplerParameterIuiv;
extern PFN_glTexParameteri __dbc_gles_glTexParameteri;
extern PFN_glVertexAttribIPointer __dbc_gles_glVertexAttribIPointer;
extern PFN_glDebugMessageInsert __dbc_gles_glDebugMessageInsert;
extern PFN_glGenFramebuffers __dbc_gles_glGenFramebuffers;
extern PFN_glEndTransformFeedback __dbc_gles_glEndTransformFeedback;
extern PFN_glDrawElementsInstanced __dbc_gles_glDrawElementsInstanced;
extern PFN_glGetUniformBlockIndex __dbc_gles_glGetUniformBlockIndex;
extern PFN_glGetIntegerv __dbc_gles_glGetIntegerv;
extern PFN_glIsFramebuffer __dbc_gles_glIsFramebuffer;
extern PFN_glTexStorage3DMultisample __dbc_gles_glTexStorage3DMultisample;
extern PFN_glTexParameteriv __dbc_gles_glTexParameteriv;
extern PFN_glProgramUniform2ui __dbc_gles_glProgramUniform2ui;
extern PFN_glGetSamplerParameterIiv __dbc_gles_glGetSamplerParameterIiv;
extern PFN_glGenTextures __dbc_gles_glGenTextures;
extern PFN_glCopyBufferSubData __dbc_gles_glCopyBufferSubData;
extern PFN_glFramebufferParameteri __dbc_gles_glFramebufferParameteri;
extern PFN_glVertexAttribBinding __dbc_gles_glVertexAttribBinding;
extern PFN_glCopyImageSubData __dbc_gles_glCopyImageSubData;
extern PFN_glUnmapBuffer __dbc_gles_glUnmapBuffer;
extern PFN_glProgramUniform4ui __dbc_gles_glProgramUniform4ui;
extern PFN_glUniform4fv __dbc_gles_glUniform4fv;
extern PFN_glVertexAttribDivisor __dbc_gles_glVertexAttribDivisor;
extern PFN_glBindFramebuffer __dbc_gles_glBindFramebuffer;
extern PFN_glReadBuffer __dbc_gles_glReadBuffer;
extern PFN_glGetUniformIndices __dbc_gles_glGetUniformIndices;
extern PFN_glFinish __dbc_gles_glFinish;
extern PFN_glUniformMatrix2x3fv __dbc_gles_glUniformMatrix2x3fv;
extern PFN_glBlendEquation __dbc_gles_glBlendEquation;
extern PFN_glGenTransformFeedbacks __dbc_gles_glGenTransformFeedbacks;
extern PFN_glDeleteRenderbuffers __dbc_gles_glDeleteRenderbuffers;
extern PFN_glVertexAttrib3f __dbc_gles_glVertexAttrib3f;
extern PFN_glSamplerParameterf __dbc_gles_glSamplerParameterf;
extern PFN_glGetProgramPipelineInfoLog __dbc_gles_glGetProgramPipelineInfoLog;
extern PFN_glInvalidateSubFramebuffer __dbc_gles_glInvalidateSubFramebuffer;
extern PFN_glPopDebugGroup __dbc_gles_glPopDebugGroup;
extern PFN_glObjectLabel __dbc_gles_glObjectLabel;
extern PFN_glCullFace __dbc_gles_glCullFace;
extern PFN_glGetUniformLocation __dbc_gles_glGetUniformLocation;
extern PFN_glUniform4i __dbc_gles_glUniform4i;
extern PFN_glFramebufferRenderbuffer __dbc_gles_glFramebufferRenderbuffer;
extern PFN_glGetAttachedShaders __dbc_gles_glGetAttachedShaders;
extern PFN_glSamplerParameterfv __dbc_gles_glSamplerParameterfv;
extern PFN_glCopyTexImage2D __dbc_gles_glCopyTexImage2D;
extern PFN_glGetVertexAttribfv __dbc_gles_glGetVertexAttribfv;
extern PFN_glGetFloatv __dbc_gles_glGetFloatv;
extern PFN_glGetFramebufferParameteriv __dbc_gles_glGetFramebufferParameteriv;
extern PFN_glValidateProgram __dbc_gles_glValidateProgram;
extern PFN_glGenVertexArrays __dbc_gles_glGenVertexArrays;
extern PFN_glGetSamplerParameterIuiv __dbc_gles_glGetSamplerParameterIuiv;
extern PFN_glReadPixels __dbc_gles_glReadPixels;
extern PFN_glGetVertexAttribIiv __dbc_gles_glGetVertexAttribIiv;
extern PFN_glBindImageTexture __dbc_gles_glBindImageTexture;
extern PFN_glGetInternalformativ __dbc_gles_glGetInternalformativ;
extern PFN_glGetnUniformuiv __dbc_gles_glGetnUniformuiv;
extern PFN_glUniform4uiv __dbc_gles_glUniform4uiv;
extern PFN_glSamplerParameteri __dbc_gles_glSamplerParameteri;
extern PFN_glGetAttribLocation __dbc_gles_glGetAttribLocation;
extern PFN_glGetActiveUniform __dbc_gles_glGetActiveUniform;
extern PFN_glBlendEquationSeparate __dbc_gles_glBlendEquationSeparate;
extern PFN_glFlush __dbc_gles_glFlush;
extern PFN_glDeleteSamplers __dbc_gles_glDeleteSamplers;
extern PFN_glValidateProgramPipeline __dbc_gles_glValidateProgramPipeline;
extern PFN_glGetProgramPipelineiv __dbc_gles_glGetProgramPipelineiv;
extern PFN_glFlushMappedBufferRange __dbc_gles_glFlushMappedBufferRange;
extern PFN_glObjectPtrLabel __dbc_gles_glObjectPtrLabel;
extern PFN_glSamplerParameteriv __dbc_gles_glSamplerParameteriv;
extern PFN_glCreateProgram __dbc_gles_glCreateProgram;
extern PFN_glProgramUniformMatrix3x4fv __dbc_gles_glProgramUniformMatrix3x4fv;
extern PFN_glEnableVertexAttribArray __dbc_gles_glEnableVertexAttribArray;
extern PFN_glGenProgramPipelines __dbc_gles_glGenProgramPipelines;
extern PFN_glVertexAttribFormat __dbc_gles_glVertexAttribFormat;
extern PFN_glPatchParameteri __dbc_gles_glPatchParameteri;
extern PFN_glUniformMatrix2x4fv __dbc_gles_glUniformMatrix2x4fv;
extern PFN_glVertexAttrib4f __dbc_gles_glVertexAttrib4f;
extern PFN_glGetVertexAttribIuiv __dbc_gles_glGetVertexAttribIuiv;
extern PFN_glDebugMessageCallback __dbc_gles_glDebugMessageCallback;
extern PFN_glReadnPixels __dbc_gles_glReadnPixels;
extern PFN_glUniformBlockBinding __dbc_gles_glUniformBlockBinding;
extern PFN_glDeleteShader __dbc_gles_glDeleteShader;
extern PFN_glVertexAttrib3fv __dbc_gles_glVertexAttrib3fv;
extern PFN_glFramebufferTextureLayer __dbc_gles_glFramebufferTextureLayer;
extern PFN_glGetGraphicsResetStatus __dbc_gles_glGetGraphicsResetStatus;
extern PFN_glGetFragDataLocation __dbc_gles_glGetFragDataLocation;
extern PFN_glGetQueryObjectuiv __dbc_gles_glGetQueryObjectuiv;
extern PFN_glGenerateMipmap __dbc_gles_glGenerateMipmap;
extern PFN_glEnablei __dbc_gles_glEnablei;
extern PFN_glGetVertexAttribiv __dbc_gles_glGetVertexAttribiv;
extern PFN_glProgramUniformMatrix2fv __dbc_gles_glProgramUniformMatrix2fv;
extern PFN_glUseProgram __dbc_gles_glUseProgram;
extern PFN_glGetProgramResourceIndex __dbc_gles_glGetProgramResourceIndex;
extern PFN_glGetSamplerParameterfv __dbc_gles_glGetSamplerParameterfv;
extern PFN_glProgramUniform1f __dbc_gles_glProgramUniform1f;
extern PFN_glGetBooleani_v __dbc_gles_glGetBooleani_v;
extern PFN_glTexParameterIiv __dbc_gles_glTexParameterIiv;
extern PFN_glViewport __dbc_gles_glViewport;
extern PFN_glGetUniformfv __dbc_gles_glGetUniformfv;
extern PFN_glDeleteSync __dbc_gles_glDeleteSync;
extern PFN_glDrawElementsInstancedBaseVertex __dbc_gles_glDrawElementsInstancedBaseVertex;
extern PFN_glProgramBinary __dbc_gles_glProgramBinary;
extern PFN_glProgramUniform2uiv __dbc_gles_glProgramUniform2uiv;
extern PFN_glCompressedTexImage2D __dbc_gles_glCompressedTexImage2D;
extern PFN_glIsBuffer __dbc_gles_glIsBuffer;
extern PFN_glUseProgramStages __dbc_gles_glUseProgramStages;
extern PFN_glGetProgramResourceLocation __dbc_gles_glGetProgramResourceLocation;
extern PFN_glGetBooleanv __dbc_gles_glGetBooleanv;
extern PFN_glGetSamplerParameteriv __dbc_gles_glGetSamplerParameteriv;
extern PFN_glTexSubImage2D __dbc_gles_glTexSubImage2D;
extern PFN_glGetInteger64i_v __dbc_gles_glGetInteger64i_v;
extern PFN_glTexStorage2D __dbc_gles_glTexStorage2D;
extern PFN_glGetActiveUniformBlockName __dbc_gles_glGetActiveUniformBlockName;
extern PFN_glBlendEquationSeparatei __dbc_gles_glBlendEquationSeparatei;
extern PFN_glDeleteTextures __dbc_gles_glDeleteTextures;
extern PFN_glGenQueries __dbc_gles_glGenQueries;
extern PFN_glBufferData __dbc_gles_glBufferData;
extern PFN_glDebugMessageControl __dbc_gles_glDebugMessageControl;
extern PFN_glGetBufferParameteri64v __dbc_gles_glGetBufferParameteri64v;
extern PFN_glProgramUniform1fv __dbc_gles_glProgramUniform1fv;
extern PFN_glGetInteger64v __dbc_gles_glGetInteger64v;
extern PFN_glUniformMatrix3fv __dbc_gles_glUniformMatrix3fv;
extern PFN_glGetDebugMessageLog __dbc_gles_glGetDebugMessageLog;
extern PFN_glProgramParameteri __dbc_gles_glProgramParameteri;
extern PFN_glGetQueryiv __dbc_gles_glGetQueryiv;
extern PFN_glGetBufferParameteriv __dbc_gles_glGetBufferParameteriv;
extern PFN_glGetActiveUniformBlockiv __dbc_gles_glGetActiveUniformBlockiv;
extern PFN_glScissor __dbc_gles_glScissor;
extern PFN_glDeleteTransformFeedbacks __dbc_gles_glDeleteTransformFeedbacks;
extern PFN_glDrawRangeElements __dbc_gles_glDrawRangeElements;
extern PFN_glTexImage2D __dbc_gles_glTexImage2D;
extern PFN_glUniform2iv __dbc_gles_glUniform2iv;
extern PFN_glGetObjectLabel __dbc_gles_glGetObjectLabel;
extern PFN_glDepthRangef __dbc_gles_glDepthRangef;
extern PFN_glVertexAttrib4fv __dbc_gles_glVertexAttrib4fv;
extern PFN_glUniform3i __dbc_gles_glUniform3i;
extern PFN_glTexBuffer __dbc_gles_glTexBuffer;
extern PFN_glIsProgram __dbc_gles_glIsProgram;
extern PFN_glClientWaitSync __dbc_gles_glClientWaitSync;
extern PFN_glProgramUniform1uiv __dbc_gles_glProgramUniform1uiv;
extern PFN_glPixelStorei __dbc_gles_glPixelStorei;
extern PFN_glGetProgramResourceName __dbc_gles_glGetProgramResourceName;
extern PFN_glCopyTexSubImage2D __dbc_gles_glCopyTexSubImage2D;
extern PFN_glProgramUniformMatrix4fv __dbc_gles_glProgramUniformMatrix4fv;
extern PFN_glProgramUniform1i __dbc_gles_glProgramUniform1i;
extern PFN_glGetUniformiv __dbc_gles_glGetUniformiv;
extern PFN_glHint __dbc_gles_glHint;
extern PFN_glDrawRangeElementsBaseVertex __dbc_gles_glDrawRangeElementsBaseVertex;
extern PFN_glDeleteVertexArrays __dbc_gles_glDeleteVertexArrays;
extern PFN_glGetSynciv __dbc_gles_glGetSynciv;
extern PFN_glBindAttribLocation __dbc_gles_glBindAttribLocation;
extern PFN_glCompressedTexImage3D __dbc_gles_glCompressedTexImage3D;
extern PFN_glUniform2ui __dbc_gles_glUniform2ui;
extern PFN_glShaderSource __dbc_gles_glShaderSource;
extern PFN_glIsProgramPipeline __dbc_gles_glIsProgramPipeline;
extern PFN_glGetTexLevelParameterfv __dbc_gles_glGetTexLevelParameterfv;
extern PFN_glProgramUniform3iv __dbc_gles_glProgramUniform3iv;
extern PFN_glUniform1uiv __dbc_gles_glUniform1uiv;
extern PFN_glDispatchCompute __dbc_gles_glDispatchCompute;
extern PFN_glProgramUniformMatrix2x3fv __dbc_gles_glProgramUniformMatrix2x3fv;
extern PFN_glBlendEquationi __dbc_gles_glBlendEquationi;
extern PFN_glGetBufferPointerv __dbc_gles_glGetBufferPointerv;
extern PFN_glDrawBuffers __dbc_gles_glDrawBuffers;
extern PFN_glUniformMatrix3x2fv __dbc_gles_glUniformMatrix3x2fv;
extern PFN_glGetPointerv __dbc_gles_glGetPointerv;
extern PFN_glFramebufferTexture __dbc_gles_glFramebufferTexture;
extern PFN_glCompressedTexSubImage3D __dbc_gles_glCompressedTexSubImage3D;
extern PFN_glVertexAttrib1f __dbc_gles_glVertexAttrib1f;
extern PFN_glTexSubImage3D __dbc_gles_glTexSubImage3D;
extern PFN_glBindProgramPipeline __dbc_gles_glBindProgramPipeline;
extern PFN_glClear __dbc_gles_glClear;
extern PFN_glIsQuery __dbc_gles_glIsQuery;
extern PFN_glUniform1f __dbc_gles_glUniform1f;
extern PFN_glGetTexLevelParameteriv __dbc_gles_glGetTexLevelParameteriv;
extern PFN_glBindBuffer __dbc_gles_glBindBuffer;
extern PFN_glDetachShader __dbc_gles_glDetachShader;
extern PFN_glBlendFunci __dbc_gles_glBlendFunci;
extern PFN_glResumeTransformFeedback __dbc_gles_glResumeTransformFeedback;
extern PFN_glActiveShaderProgram __dbc_gles_glActiveShaderProgram;
extern PFN_glBindRenderbuffer __dbc_gles_glBindRenderbuffer;
extern PFN_glDeleteBuffers __dbc_gles_glDeleteBuffers;
extern PFN_glGetShaderInfoLog __dbc_gles_glGetShaderInfoLog;
extern PFN_glVertexAttrib2f __dbc_gles_glVertexAttrib2f;
extern PFN_glTexBufferRange __dbc_gles_glTexBufferRange;
extern PFN_glGetProgramResourceiv __dbc_gles_glGetProgramResourceiv;
extern PFN_glClearDepthf __dbc_gles_glClearDepthf;
extern PFN_glProgramUniform3ui __dbc_gles_glProgramUniform3ui;
extern PFN_glProgramUniform3f __dbc_gles_glProgramUniform3f;
extern PFN_glUniform1fv __dbc_gles_glUniform1fv;
extern PFN_glVertexAttribI4i __dbc_gles_glVertexAttribI4i;
extern PFN_glIsRenderbuffer __dbc_gles_glIsRenderbuffer;
extern PFN_glDispatchComputeIndirect __dbc_gles_glDispatchComputeIndirect;
extern PFN_glProgramUniform4f __dbc_gles_glProgramUniform4f;
extern PFN_glBindBufferBase __dbc_gles_glBindBufferBase;
extern PFN_glGetProgramBinary __dbc_gles_glGetProgramBinary;
extern PFN_glVertexAttrib1fv __dbc_gles_glVertexAttrib1fv;
extern PFN_glGetUniformuiv __dbc_gles_glGetUniformuiv;
extern PFN_glMemoryBarrier __dbc_gles_glMemoryBarrier;
extern PFN_glGetShaderPrecisionFormat __dbc_gles_glGetShaderPrecisionFormat;
extern PFN_glCopyTexSubImage3D __dbc_gles_glCopyTexSubImage3D;
extern PFN_glDisable __dbc_gles_glDisable;
extern PFN_glBlendFunc __dbc_gles_glBlendFunc;
extern PFN_glDrawArrays __dbc_gles_glDrawArrays;
extern PFN_glVertexAttribPointer __dbc_gles_glVertexAttribPointer;
extern PFN_glDepthFunc __dbc_gles_glDepthFunc;
extern PFN_glPushDebugGroup __dbc_gles_glPushDebugGroup;
extern PFN_glMemoryBarrierByRegion __dbc_gles_glMemoryBarrierByRegion;
extern PFN_glActiveTexture __dbc_gles_glActiveTexture;
extern PFN_glTexImage3D __dbc_gles_glTexImage3D;
extern PFN_glGetTexParameterIiv __dbc_gles_glGetTexParameterIiv;
extern PFN_glUniformMatrix3x4fv __dbc_gles_glUniformMatrix3x4fv;
extern PFN_glUniform2f __dbc_gles_glUniform2f;
extern PFN_glDepthMask __dbc_gles_glDepthMask;
extern PFN_glBindSampler __dbc_gles_glBindSampler;
extern PFN_glAttachShader __dbc_gles_glAttachShader;
extern PFN_glGetShaderSource __dbc_gles_glGetShaderSource;
extern PFN_glUniform3iv __dbc_gles_glUniform3iv;
extern PFN_glFramebufferTexture2D __dbc_gles_glFramebufferTexture2D;
extern PFN_glUniform1i __dbc_gles_glUniform1i;
extern PFN_glProgramUniformMatrix4x2fv __dbc_gles_glProgramUniformMatrix4x2fv;
extern PFN_glBlendFuncSeparate __dbc_gles_glBlendFuncSeparate;
extern PFN_glVertexAttrib2fv __dbc_gles_glVertexAttrib2fv;
extern PFN_glProgramUniform2f __dbc_gles_glProgramUniform2f;
extern PFN_glProgramUniform1iv __dbc_gles_glProgramUniform1iv;
extern PFN_glIsSampler __dbc_gles_glIsSampler;
extern PFN_glGetObjectPtrLabel __dbc_gles_glGetObjectPtrLabel;
extern PFN_glUniform2uiv __dbc_gles_glUniform2uiv;
extern PFN_glDrawArraysIndirect __dbc_gles_glDrawArraysIndirect;
extern PFN_glProgramUniform3fv __dbc_gles_glProgramUniform3fv;
extern PFN_glMinSampleShading __dbc_gles_glMinSampleShading;
extern PFN_glFrontFace __dbc_gles_glFrontFace;
extern PFN_glIsShader __dbc_gles_glIsShader;
extern PFN_glLineWidth __dbc_gles_glLineWidth;
extern PFN_glVertexAttribI4iv __dbc_gles_glVertexAttribI4iv;
extern PFN_glCompileShader __dbc_gles_glCompileShader;
extern PFN_glUniform2fv __dbc_gles_glUniform2fv;
extern PFN_glDeleteFramebuffers __dbc_gles_glDeleteFramebuffers;
extern PFN_glTransformFeedbackVaryings __dbc_gles_glTransformFeedbackVaryings;
extern PFN_glDrawArraysInstanced __dbc_gles_glDrawArraysInstanced;
extern PFN_glBlitFramebuffer __dbc_gles_glBlitFramebuffer;
extern PFN_glProgramUniform4fv __dbc_gles_glProgramUniform4fv;
extern PFN_glProgramUniformMatrix2x4fv __dbc_gles_glProgramUniformMatrix2x4fv;
extern PFN_glUniform3ui __dbc_gles_glUniform3ui;
extern PFN_glGetShaderiv __dbc_gles_glGetShaderiv;
extern PFN_glGetTexParameterIuiv __dbc_gles_glGetTexParameterIuiv;
extern PFN_glClearBufferfi __dbc_gles_glClearBufferfi;
extern PFN_glIsSync __dbc_gles_glIsSync;
extern PFN_glBufferSubData __dbc_gles_glBufferSubData;
extern PFN_glLinkProgram __dbc_gles_glLinkProgram;
extern PFN_glSampleCoverage __dbc_gles_glSampleCoverage;
extern PFN_glBindTexture __dbc_gles_glBindTexture;
extern PFN_glProgramUniform1ui __dbc_gles_glProgramUniform1ui;
extern PFN_glProgramUniform2fv __dbc_gles_glProgramUniform2fv;
extern PFN_glUniformMatrix4fv __dbc_gles_glUniformMatrix4fv;
extern PFN_glPauseTransformFeedback __dbc_gles_glPauseTransformFeedback;
extern PFN_glUniform2i __dbc_gles_glUniform2i;
extern PFN_glProgramUniform3i __dbc_gles_glProgramUniform3i;
extern PFN_glIsTexture __dbc_gles_glIsTexture;
extern PFN_glClearBufferfv __dbc_gles_glClearBufferfv;
extern PFN_glBindBufferRange __dbc_gles_glBindBufferRange;
extern PFN_glGetProgramiv __dbc_gles_glGetProgramiv;
extern PFN_glProgramUniform4i __dbc_gles_glProgramUniform4i;
extern PFN_glStencilFunc __dbc_gles_glStencilFunc;
extern PFN_glClearBufferiv __dbc_gles_glClearBufferiv;
extern PFN_glGetTransformFeedbackVarying __dbc_gles_glGetTransformFeedbackVarying;
extern PFN_glUniform1iv __dbc_gles_glUniform1iv;
extern PFN_glUniform3f __dbc_gles_glUniform3f;
extern PFN_glVertexBindingDivisor __dbc_gles_glVertexBindingDivisor;
extern PFN_glBeginQuery __dbc_gles_glBeginQuery;
extern PFN_glGetProgramInfoLog __dbc_gles_glGetProgramInfoLog;
extern PFN_glProgramUniform2i __dbc_gles_glProgramUniform2i;
extern PFN_glStencilFuncSeparate __dbc_gles_glStencilFuncSeparate;
extern PFN_glVertexAttribI4ui __dbc_gles_glVertexAttribI4ui;
extern PFN_glClearBufferuiv __dbc_gles_glClearBufferuiv;
extern PFN_glIsTransformFeedback __dbc_gles_glIsTransformFeedback;
extern PFN_glDisableVertexAttribArray __dbc_gles_glDisableVertexAttribArray;
extern PFN_glProgramUniform3uiv __dbc_gles_glProgramUniform3uiv;
extern PFN_glShaderBinary __dbc_gles_glShaderBinary;
extern PFN_glProgramUniformMatrix4x3fv __dbc_gles_glProgramUniformMatrix4x3fv;
extern PFN_glGetTexParameterfv __dbc_gles_glGetTexParameterfv;
extern PFN_glWaitSync __dbc_gles_glWaitSync;
extern PFN_glGetProgramInterfaceiv __dbc_gles_glGetProgramInterfaceiv;
extern PFN_glCompressedTexSubImage2D __dbc_gles_glCompressedTexSubImage2D;
extern PFN_glUniformMatrix4x2fv __dbc_gles_glUniformMatrix4x2fv;
extern PFN_glGetnUniformfv __dbc_gles_glGetnUniformfv;
extern PFN_glClearColor __dbc_gles_glClearColor;
extern PFN_glCheckFramebufferStatus __dbc_gles_glCheckFramebufferStatus;
extern PFN_glUniform1ui __dbc_gles_glUniform1ui;
extern PFN_glGetString __dbc_gles_glGetString;
extern PFN_glBindTransformFeedback __dbc_gles_glBindTransformFeedback;
extern PFN_glBlendFuncSeparatei __dbc_gles_glBlendFuncSeparatei;
extern PFN_glUniform3fv __dbc_gles_glUniform3fv;
extern PFN_glGetTexParameteriv __dbc_gles_glGetTexParameteriv;
extern PFN_glGetStringi __dbc_gles_glGetStringi;
extern PFN_glDisablei __dbc_gles_glDisablei;
extern PFN_glGetError __dbc_gles_glGetError;
extern PFN_glProgramUniformMatrix3fv __dbc_gles_glProgramUniformMatrix3fv;
extern PFN_glDrawElements __dbc_gles_glDrawElements;
extern PFN_glIsVertexArray __dbc_gles_glIsVertexArray;
extern PFN_glStencilMask __dbc_gles_glStencilMask;
extern PFN_glBeginTransformFeedback __dbc_gles_glBeginTransformFeedback;
extern PFN_glReleaseShaderCompiler __dbc_gles_glReleaseShaderCompiler;
extern PFN_glUniform3uiv __dbc_gles_glUniform3uiv;
extern PFN_glBindVertexArray __dbc_gles_glBindVertexArray;
extern PFN_glStencilMaskSeparate __dbc_gles_glStencilMaskSeparate;

#define glVertexAttribI4uiv(index, v) __dbc_gles_glVertexAttribI4uiv(index, v)
#define glIsEnabled(cap) __dbc_gles_glIsEnabled(cap)
#define glPrimitiveBoundingBox(minX, minY, minZ, minW, maxX, maxY, maxZ, maxW) __dbc_gles_glPrimitiveBoundingBox(minX, minY, minZ, minW, maxX, maxY, maxZ, maxW)
#define glProgramUniform4uiv(program, location, count, value) __dbc_gles_glProgramUniform4uiv(program, location, count, value)
#define glTexParameterIuiv(target, pname, params) __dbc_gles_glTexParameterIuiv(target, pname, params)
#define glSampleMaski(maskNumber, mask) __dbc_gles_glSampleMaski(maskNumber, mask)
#define glDrawElementsBaseVertex(mode, count, type, indices, basevertex) __dbc_gles_glDrawElementsBaseVertex(mode, count, type, indices, basevertex)
#define glCreateShader(type) __dbc_gles_glCreateShader(type)
#define glUniform4iv(location, count, value) __dbc_gles_glUniform4iv(location, count, value)
#define glStencilOp(fail, zfail, zpass) __dbc_gles_glStencilOp(fail, zfail, zpass)
#define glRenderbufferStorage(target, internalformat, width, height) __dbc_gles_glRenderbufferStorage(target, internalformat, width, height)
#define glTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations) __dbc_gles_glTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations)
#define glGetMultisamplefv(pname, index, val) __dbc_gles_glGetMultisamplefv(pname, index, val)
#define glDeleteProgram(program) __dbc_gles_glDeleteProgram(program)
#define glBindVertexBuffer(bindingindex, buffer, offset, stride) __dbc_gles_glBindVertexBuffer(bindingindex, buffer, offset, stride)
#define glColorMask(red, green, blue, alpha) __dbc_gles_glColorMask(red, green, blue, alpha)
#define glGenRenderbuffers(n, renderbuffers) __dbc_gles_glGenRenderbuffers(n, renderbuffers)
#define glMapBufferRange(target, offset, length, access) __dbc_gles_glMapBufferRange(target, offset, length, access)
#define glUniformMatrix4x3fv(location, count, transpose, value) __dbc_gles_glUniformMatrix4x3fv(location, count, transpose, value)
#define glGetActiveAttrib(program, index, bufSize, length, size, type, name) __dbc_gles_glGetActiveAttrib(program, index, bufSize, length, size, type, name)
#define glStencilOpSeparate(face, sfail, dpfail, dppass) __dbc_gles_glStencilOpSeparate(face, sfail, dpfail, dppass)
#define glIsEnabledi(target, index) __dbc_gles_glIsEnabledi(target, index)
#define glGenBuffers(n, buffers) __dbc_gles_glGenBuffers(n, buffers)
#define glDeleteProgramPipelines(n, pipelines) __dbc_gles_glDeleteProgramPipelines(n, pipelines)
#define glSamplerParameterIiv(sampler, pname, param) __dbc_gles_glSamplerParameterIiv(sampler, pname, param)
#define glPolygonOffset(factor, units) __dbc_gles_glPolygonOffset(factor, units)
#define glCreateShaderProgramv(type, count, strings) __dbc_gles_glCreateShaderProgramv(type, count, strings)
#define glGetIntegeri_v(target, index, data) __dbc_gles_glGetIntegeri_v(target, index, data)
#define glUniform4ui(location, v0, v1, v2, v3) __dbc_gles_glUniform4ui(location, v0, v1, v2, v3)
#define glGetActiveUniformsiv(program, uniformCount, uniformIndices, pname, params) __dbc_gles_glGetActiveUniformsiv(program, uniformCount, uniformIndices, pname, params)
#define glGetRenderbufferParameteriv(target, pname, params) __dbc_gles_glGetRenderbufferParameteriv(target, pname, params)
#define glEndQuery(target) __dbc_gles_glEndQuery(target)
#define glTexStorage3D(target, levels, internalformat, width, height, depth) __dbc_gles_glTexStorage3D(target, levels, internalformat, width, height, depth)
#define glGetVertexAttribPointerv(index, pname, pointer) __dbc_gles_glGetVertexAttribPointerv(index, pname, pointer)
#define glVertexAttribIFormat(attribindex, size, type, relativeoffset) __dbc_gles_glVertexAttribIFormat(attribindex, size, type, relativeoffset)
#define glTexParameterf(target, pname, param) __dbc_gles_glTexParameterf(target, pname, param)
#define glBlendBarrier() __dbc_gles_glBlendBarrier()
#define glGetFramebufferAttachmentParameteriv(target, attachment, pname, params) __dbc_gles_glGetFramebufferAttachmentParameteriv(target, attachment, pname, params)
#define glRenderbufferStorageMultisample(target, samples, internalformat, width, height) __dbc_gles_glRenderbufferStorageMultisample(target, samples, internalformat, width, height)
#define glEnable(cap) __dbc_gles_glEnable(cap)
#define glGenSamplers(count, samplers) __dbc_gles_glGenSamplers(count, samplers)
#define glProgramUniform2iv(program, location, count, value) __dbc_gles_glProgramUniform2iv(program, location, count, value)
#define glGetnUniformiv(program, location, bufSize, params) __dbc_gles_glGetnUniformiv(program, location, bufSize, params)
#define glUniform4f(location, v0, v1, v2, v3) __dbc_gles_glUniform4f(location, v0, v1, v2, v3)
#define glTexParameterfv(target, pname, params) __dbc_gles_glTexParameterfv(target, pname, params)
#define glBlendColor(red, green, blue, alpha) __dbc_gles_glBlendColor(red, green, blue, alpha)
#define glUniformMatrix2fv(location, count, transpose, value) __dbc_gles_glUniformMatrix2fv(location, count, transpose, value)
#define glColorMaski(index, r, g, b, a) __dbc_gles_glColorMaski(index, r, g, b, a)
#define glInvalidateFramebuffer(target, numAttachments, attachments) __dbc_gles_glInvalidateFramebuffer(target, numAttachments, attachments)
#define glProgramUniform4iv(program, location, count, value) __dbc_gles_glProgramUniform4iv(program, location, count, value)
#define glClearStencil(s) __dbc_gles_glClearStencil(s)
#define glFenceSync(condition, flags) __dbc_gles_glFenceSync(condition, flags)
#define glDrawElementsIndirect(mode, type, indirect) __dbc_gles_glDrawElementsIndirect(mode, type, indirect)
#define glDeleteQueries(n, ids) __dbc_gles_glDeleteQueries(n, ids)
#define glProgramUniformMatrix3x2fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix3x2fv(program, location, count, transpose, value)
#define glSamplerParameterIuiv(sampler, pname, param) __dbc_gles_glSamplerParameterIuiv(sampler, pname, param)
#define glTexParameteri(target, pname, param) __dbc_gles_glTexParameteri(target, pname, param)
#define glVertexAttribIPointer(index, size, type, stride, pointer) __dbc_gles_glVertexAttribIPointer(index, size, type, stride, pointer)
#define glDebugMessageInsert(source, type, id, severity, length, buf) __dbc_gles_glDebugMessageInsert(source, type, id, severity, length, buf)
#define glGenFramebuffers(n, framebuffers) __dbc_gles_glGenFramebuffers(n, framebuffers)
#define glEndTransformFeedback() __dbc_gles_glEndTransformFeedback()
#define glDrawElementsInstanced(mode, count, type, indices, instancecount) __dbc_gles_glDrawElementsInstanced(mode, count, type, indices, instancecount)
#define glGetUniformBlockIndex(program, uniformBlockName) __dbc_gles_glGetUniformBlockIndex(program, uniformBlockName)
#define glGetIntegerv(pname, data) __dbc_gles_glGetIntegerv(pname, data)
#define glIsFramebuffer(framebuffer) __dbc_gles_glIsFramebuffer(framebuffer)
#define glTexStorage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations) __dbc_gles_glTexStorage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations)
#define glTexParameteriv(target, pname, params) __dbc_gles_glTexParameteriv(target, pname, params)
#define glProgramUniform2ui(program, location, v0, v1) __dbc_gles_glProgramUniform2ui(program, location, v0, v1)
#define glGetSamplerParameterIiv(sampler, pname, params) __dbc_gles_glGetSamplerParameterIiv(sampler, pname, params)
#define glGenTextures(n, textures) __dbc_gles_glGenTextures(n, textures)
#define glCopyBufferSubData(readTarget, writeTarget, readOffset, writeOffset, size) __dbc_gles_glCopyBufferSubData(readTarget, writeTarget, readOffset, writeOffset, size)
#define glFramebufferParameteri(target, pname, param) __dbc_gles_glFramebufferParameteri(target, pname, param)
#define glVertexAttribBinding(attribindex, bindingindex) __dbc_gles_glVertexAttribBinding(attribindex, bindingindex)
#define glCopyImageSubData(srcName, srcTarget, srcLevel, srcX, srcY, srcZ, dstName, dstTarget, dstLevel, dstX, dstY, dstZ, srcWidth, srcHeight, srcDepth) __dbc_gles_glCopyImageSubData(srcName, srcTarget, srcLevel, srcX, srcY, srcZ, dstName, dstTarget, dstLevel, dstX, dstY, dstZ, srcWidth, srcHeight, srcDepth)
#define glUnmapBuffer(target) __dbc_gles_glUnmapBuffer(target)
#define glProgramUniform4ui(program, location, v0, v1, v2, v3) __dbc_gles_glProgramUniform4ui(program, location, v0, v1, v2, v3)
#define glUniform4fv(location, count, value) __dbc_gles_glUniform4fv(location, count, value)
#define glVertexAttribDivisor(index, divisor) __dbc_gles_glVertexAttribDivisor(index, divisor)
#define glBindFramebuffer(target, framebuffer) __dbc_gles_glBindFramebuffer(target, framebuffer)
#define glReadBuffer(src) __dbc_gles_glReadBuffer(src)
#define glGetUniformIndices(program, uniformCount, uniformNames, uniformIndices) __dbc_gles_glGetUniformIndices(program, uniformCount, uniformNames, uniformIndices)
#define glFinish() __dbc_gles_glFinish()
#define glUniformMatrix2x3fv(location, count, transpose, value) __dbc_gles_glUniformMatrix2x3fv(location, count, transpose, value)
#define glBlendEquation(mode) __dbc_gles_glBlendEquation(mode)
#define glGenTransformFeedbacks(n, ids) __dbc_gles_glGenTransformFeedbacks(n, ids)
#define glDeleteRenderbuffers(n, renderbuffers) __dbc_gles_glDeleteRenderbuffers(n, renderbuffers)
#define glVertexAttrib3f(index, x, y, z) __dbc_gles_glVertexAttrib3f(index, x, y, z)
#define glSamplerParameterf(sampler, pname, param) __dbc_gles_glSamplerParameterf(sampler, pname, param)
#define glGetProgramPipelineInfoLog(pipeline, bufSize, length, infoLog) __dbc_gles_glGetProgramPipelineInfoLog(pipeline, bufSize, length, infoLog)
#define glInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height) __dbc_gles_glInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height)
#define glPopDebugGroup() __dbc_gles_glPopDebugGroup()
#define glObjectLabel(identifier, name, length, label) __dbc_gles_glObjectLabel(identifier, name, length, label)
#define glCullFace(mode) __dbc_gles_glCullFace(mode)
#define glGetUniformLocation(program, name) __dbc_gles_glGetUniformLocation(program, name)
#define glUniform4i(location, v0, v1, v2, v3) __dbc_gles_glUniform4i(location, v0, v1, v2, v3)
#define glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer) __dbc_gles_glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer)
#define glGetAttachedShaders(program, maxCount, count, shaders) __dbc_gles_glGetAttachedShaders(program, maxCount, count, shaders)
#define glSamplerParameterfv(sampler, pname, param) __dbc_gles_glSamplerParameterfv(sampler, pname, param)
#define glCopyTexImage2D(target, level, internalformat, x, y, width, height, border) __dbc_gles_glCopyTexImage2D(target, level, internalformat, x, y, width, height, border)
#define glGetVertexAttribfv(index, pname, params) __dbc_gles_glGetVertexAttribfv(index, pname, params)
#define glGetFloatv(pname, data) __dbc_gles_glGetFloatv(pname, data)
#define glGetFramebufferParameteriv(target, pname, params) __dbc_gles_glGetFramebufferParameteriv(target, pname, params)
#define glValidateProgram(program) __dbc_gles_glValidateProgram(program)
#define glGenVertexArrays(n, arrays) __dbc_gles_glGenVertexArrays(n, arrays)
#define glGetSamplerParameterIuiv(sampler, pname, params) __dbc_gles_glGetSamplerParameterIuiv(sampler, pname, params)
#define glReadPixels(x, y, width, height, format, type, pixels) __dbc_gles_glReadPixels(x, y, width, height, format, type, pixels)
#define glGetVertexAttribIiv(index, pname, params) __dbc_gles_glGetVertexAttribIiv(index, pname, params)
#define glBindImageTexture(unit, texture, level, layered, layer, access, format) __dbc_gles_glBindImageTexture(unit, texture, level, layered, layer, access, format)
#define glGetInternalformativ(target, internalformat, pname, count, params) __dbc_gles_glGetInternalformativ(target, internalformat, pname, count, params)
#define glGetnUniformuiv(program, location, bufSize, params) __dbc_gles_glGetnUniformuiv(program, location, bufSize, params)
#define glUniform4uiv(location, count, value) __dbc_gles_glUniform4uiv(location, count, value)
#define glSamplerParameteri(sampler, pname, param) __dbc_gles_glSamplerParameteri(sampler, pname, param)
#define glGetAttribLocation(program, name) __dbc_gles_glGetAttribLocation(program, name)
#define glGetActiveUniform(program, index, bufSize, length, size, type, name) __dbc_gles_glGetActiveUniform(program, index, bufSize, length, size, type, name)
#define glBlendEquationSeparate(modeRGB, modeAlpha) __dbc_gles_glBlendEquationSeparate(modeRGB, modeAlpha)
#define glFlush() __dbc_gles_glFlush()
#define glDeleteSamplers(count, samplers) __dbc_gles_glDeleteSamplers(count, samplers)
#define glValidateProgramPipeline(pipeline) __dbc_gles_glValidateProgramPipeline(pipeline)
#define glGetProgramPipelineiv(pipeline, pname, params) __dbc_gles_glGetProgramPipelineiv(pipeline, pname, params)
#define glFlushMappedBufferRange(target, offset, length) __dbc_gles_glFlushMappedBufferRange(target, offset, length)
#define glObjectPtrLabel(ptr, length, label) __dbc_gles_glObjectPtrLabel(ptr, length, label)
#define glSamplerParameteriv(sampler, pname, param) __dbc_gles_glSamplerParameteriv(sampler, pname, param)
#define glCreateProgram() __dbc_gles_glCreateProgram()
#define glProgramUniformMatrix3x4fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix3x4fv(program, location, count, transpose, value)
#define glEnableVertexAttribArray(index) __dbc_gles_glEnableVertexAttribArray(index)
#define glGenProgramPipelines(n, pipelines) __dbc_gles_glGenProgramPipelines(n, pipelines)
#define glVertexAttribFormat(attribindex, size, type, normalized, relativeoffset) __dbc_gles_glVertexAttribFormat(attribindex, size, type, normalized, relativeoffset)
#define glPatchParameteri(pname, value) __dbc_gles_glPatchParameteri(pname, value)
#define glUniformMatrix2x4fv(location, count, transpose, value) __dbc_gles_glUniformMatrix2x4fv(location, count, transpose, value)
#define glVertexAttrib4f(index, x, y, z, w) __dbc_gles_glVertexAttrib4f(index, x, y, z, w)
#define glGetVertexAttribIuiv(index, pname, params) __dbc_gles_glGetVertexAttribIuiv(index, pname, params)
#define glDebugMessageCallback(callback, userParam) __dbc_gles_glDebugMessageCallback(callback, userParam)
#define glReadnPixels(x, y, width, height, format, type, bufSize, data) __dbc_gles_glReadnPixels(x, y, width, height, format, type, bufSize, data)
#define glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding) __dbc_gles_glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding)
#define glDeleteShader(shader) __dbc_gles_glDeleteShader(shader)
#define glVertexAttrib3fv(index, v) __dbc_gles_glVertexAttrib3fv(index, v)
#define glFramebufferTextureLayer(target, attachment, texture, level, layer) __dbc_gles_glFramebufferTextureLayer(target, attachment, texture, level, layer)
#define glGetGraphicsResetStatus() __dbc_gles_glGetGraphicsResetStatus()
#define glGetFragDataLocation(program, name) __dbc_gles_glGetFragDataLocation(program, name)
#define glGetQueryObjectuiv(id, pname, params) __dbc_gles_glGetQueryObjectuiv(id, pname, params)
#define glGenerateMipmap(target) __dbc_gles_glGenerateMipmap(target)
#define glEnablei(target, index) __dbc_gles_glEnablei(target, index)
#define glGetVertexAttribiv(index, pname, params) __dbc_gles_glGetVertexAttribiv(index, pname, params)
#define glProgramUniformMatrix2fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix2fv(program, location, count, transpose, value)
#define glUseProgram(program) __dbc_gles_glUseProgram(program)
#define glGetProgramResourceIndex(program, programInterface, name) __dbc_gles_glGetProgramResourceIndex(program, programInterface, name)
#define glGetSamplerParameterfv(sampler, pname, params) __dbc_gles_glGetSamplerParameterfv(sampler, pname, params)
#define glProgramUniform1f(program, location, v0) __dbc_gles_glProgramUniform1f(program, location, v0)
#define glGetBooleani_v(target, index, data) __dbc_gles_glGetBooleani_v(target, index, data)
#define glTexParameterIiv(target, pname, params) __dbc_gles_glTexParameterIiv(target, pname, params)
#define glViewport(x, y, width, height) __dbc_gles_glViewport(x, y, width, height)
#define glGetUniformfv(program, location, params) __dbc_gles_glGetUniformfv(program, location, params)
#define glDeleteSync(sync) __dbc_gles_glDeleteSync(sync)
#define glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex) __dbc_gles_glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex)
#define glProgramBinary(program, binaryFormat, binary, length) __dbc_gles_glProgramBinary(program, binaryFormat, binary, length)
#define glProgramUniform2uiv(program, location, count, value) __dbc_gles_glProgramUniform2uiv(program, location, count, value)
#define glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data) __dbc_gles_glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data)
#define glIsBuffer(buffer) __dbc_gles_glIsBuffer(buffer)
#define glUseProgramStages(pipeline, stages, program) __dbc_gles_glUseProgramStages(pipeline, stages, program)
#define glGetProgramResourceLocation(program, programInterface, name) __dbc_gles_glGetProgramResourceLocation(program, programInterface, name)
#define glGetBooleanv(pname, data) __dbc_gles_glGetBooleanv(pname, data)
#define glGetSamplerParameteriv(sampler, pname, params) __dbc_gles_glGetSamplerParameteriv(sampler, pname, params)
#define glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels) __dbc_gles_glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels)
#define glGetInteger64i_v(target, index, data) __dbc_gles_glGetInteger64i_v(target, index, data)
#define glTexStorage2D(target, levels, internalformat, width, height) __dbc_gles_glTexStorage2D(target, levels, internalformat, width, height)
#define glGetActiveUniformBlockName(program, uniformBlockIndex, bufSize, length, uniformBlockName) __dbc_gles_glGetActiveUniformBlockName(program, uniformBlockIndex, bufSize, length, uniformBlockName)
#define glBlendEquationSeparatei(buf, modeRGB, modeAlpha) __dbc_gles_glBlendEquationSeparatei(buf, modeRGB, modeAlpha)
#define glDeleteTextures(n, textures) __dbc_gles_glDeleteTextures(n, textures)
#define glGenQueries(n, ids) __dbc_gles_glGenQueries(n, ids)
#define glBufferData(target, size, data, usage) __dbc_gles_glBufferData(target, size, data, usage)
#define glDebugMessageControl(source, type, severity, count, ids, enabled) __dbc_gles_glDebugMessageControl(source, type, severity, count, ids, enabled)
#define glGetBufferParameteri64v(target, pname, params) __dbc_gles_glGetBufferParameteri64v(target, pname, params)
#define glProgramUniform1fv(program, location, count, value) __dbc_gles_glProgramUniform1fv(program, location, count, value)
#define glGetInteger64v(pname, data) __dbc_gles_glGetInteger64v(pname, data)
#define glUniformMatrix3fv(location, count, transpose, value) __dbc_gles_glUniformMatrix3fv(location, count, transpose, value)
#define glGetDebugMessageLog(count, bufSize, sources, types, ids, severities, lengths, messageLog) __dbc_gles_glGetDebugMessageLog(count, bufSize, sources, types, ids, severities, lengths, messageLog)
#define glProgramParameteri(program, pname, value) __dbc_gles_glProgramParameteri(program, pname, value)
#define glGetQueryiv(target, pname, params) __dbc_gles_glGetQueryiv(target, pname, params)
#define glGetBufferParameteriv(target, pname, params) __dbc_gles_glGetBufferParameteriv(target, pname, params)
#define glGetActiveUniformBlockiv(program, uniformBlockIndex, pname, params) __dbc_gles_glGetActiveUniformBlockiv(program, uniformBlockIndex, pname, params)
#define glScissor(x, y, width, height) __dbc_gles_glScissor(x, y, width, height)
#define glDeleteTransformFeedbacks(n, ids) __dbc_gles_glDeleteTransformFeedbacks(n, ids)
#define glDrawRangeElements(mode, start, end, count, type, indices) __dbc_gles_glDrawRangeElements(mode, start, end, count, type, indices)
#define glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels) __dbc_gles_glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels)
#define glUniform2iv(location, count, value) __dbc_gles_glUniform2iv(location, count, value)
#define glGetObjectLabel(identifier, name, bufSize, length, label) __dbc_gles_glGetObjectLabel(identifier, name, bufSize, length, label)
#define glDepthRangef(n, f) __dbc_gles_glDepthRangef(n, f)
#define glVertexAttrib4fv(index, v) __dbc_gles_glVertexAttrib4fv(index, v)
#define glUniform3i(location, v0, v1, v2) __dbc_gles_glUniform3i(location, v0, v1, v2)
#define glTexBuffer(target, internalformat, buffer) __dbc_gles_glTexBuffer(target, internalformat, buffer)
#define glIsProgram(program) __dbc_gles_glIsProgram(program)
#define glClientWaitSync(sync, flags, timeout) __dbc_gles_glClientWaitSync(sync, flags, timeout)
#define glProgramUniform1uiv(program, location, count, value) __dbc_gles_glProgramUniform1uiv(program, location, count, value)
#define glPixelStorei(pname, param) __dbc_gles_glPixelStorei(pname, param)
#define glGetProgramResourceName(program, programInterface, index, bufSize, length, name) __dbc_gles_glGetProgramResourceName(program, programInterface, index, bufSize, length, name)
#define glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height) __dbc_gles_glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height)
#define glProgramUniformMatrix4fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix4fv(program, location, count, transpose, value)
#define glProgramUniform1i(program, location, v0) __dbc_gles_glProgramUniform1i(program, location, v0)
#define glGetUniformiv(program, location, params) __dbc_gles_glGetUniformiv(program, location, params)
#define glHint(target, mode) __dbc_gles_glHint(target, mode)
#define glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex) __dbc_gles_glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex)
#define glDeleteVertexArrays(n, arrays) __dbc_gles_glDeleteVertexArrays(n, arrays)
#define glGetSynciv(sync, pname, count, length, values) __dbc_gles_glGetSynciv(sync, pname, count, length, values)
#define glBindAttribLocation(program, index, name) __dbc_gles_glBindAttribLocation(program, index, name)
#define glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, data) __dbc_gles_glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, data)
#define glUniform2ui(location, v0, v1) __dbc_gles_glUniform2ui(location, v0, v1)
#define glShaderSource(shader, count, string, length) __dbc_gles_glShaderSource(shader, count, string, length)
#define glIsProgramPipeline(pipeline) __dbc_gles_glIsProgramPipeline(pipeline)
#define glGetTexLevelParameterfv(target, level, pname, params) __dbc_gles_glGetTexLevelParameterfv(target, level, pname, params)
#define glProgramUniform3iv(program, location, count, value) __dbc_gles_glProgramUniform3iv(program, location, count, value)
#define glUniform1uiv(location, count, value) __dbc_gles_glUniform1uiv(location, count, value)
#define glDispatchCompute(num_groups_x, num_groups_y, num_groups_z) __dbc_gles_glDispatchCompute(num_groups_x, num_groups_y, num_groups_z)
#define glProgramUniformMatrix2x3fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix2x3fv(program, location, count, transpose, value)
#define glBlendEquationi(buf, mode) __dbc_gles_glBlendEquationi(buf, mode)
#define glGetBufferPointerv(target, pname, params) __dbc_gles_glGetBufferPointerv(target, pname, params)
#define glDrawBuffers(n, bufs) __dbc_gles_glDrawBuffers(n, bufs)
#define glUniformMatrix3x2fv(location, count, transpose, value) __dbc_gles_glUniformMatrix3x2fv(location, count, transpose, value)
#define glGetPointerv(pname, params) __dbc_gles_glGetPointerv(pname, params)
#define glFramebufferTexture(target, attachment, texture, level) __dbc_gles_glFramebufferTexture(target, attachment, texture, level)
#define glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data) __dbc_gles_glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data)
#define glVertexAttrib1f(index, x) __dbc_gles_glVertexAttrib1f(index, x)
#define glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels) __dbc_gles_glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels)
#define glBindProgramPipeline(pipeline) __dbc_gles_glBindProgramPipeline(pipeline)
#define glClear(mask) __dbc_gles_glClear(mask)
#define glIsQuery(id) __dbc_gles_glIsQuery(id)
#define glUniform1f(location, v0) __dbc_gles_glUniform1f(location, v0)
#define glGetTexLevelParameteriv(target, level, pname, params) __dbc_gles_glGetTexLevelParameteriv(target, level, pname, params)
#define glBindBuffer(target, buffer) __dbc_gles_glBindBuffer(target, buffer)
#define glDetachShader(program, shader) __dbc_gles_glDetachShader(program, shader)
#define glBlendFunci(buf, src, dst) __dbc_gles_glBlendFunci(buf, src, dst)
#define glResumeTransformFeedback() __dbc_gles_glResumeTransformFeedback()
#define glActiveShaderProgram(pipeline, program) __dbc_gles_glActiveShaderProgram(pipeline, program)
#define glBindRenderbuffer(target, renderbuffer) __dbc_gles_glBindRenderbuffer(target, renderbuffer)
#define glDeleteBuffers(n, buffers) __dbc_gles_glDeleteBuffers(n, buffers)
#define glGetShaderInfoLog(shader, bufSize, length, infoLog) __dbc_gles_glGetShaderInfoLog(shader, bufSize, length, infoLog)
#define glVertexAttrib2f(index, x, y) __dbc_gles_glVertexAttrib2f(index, x, y)
#define glTexBufferRange(target, internalformat, buffer, offset, size) __dbc_gles_glTexBufferRange(target, internalformat, buffer, offset, size)
#define glGetProgramResourceiv(program, programInterface, index, propCount, props, count, length, params) __dbc_gles_glGetProgramResourceiv(program, programInterface, index, propCount, props, count, length, params)
#define glClearDepthf(d) __dbc_gles_glClearDepthf(d)
#define glProgramUniform3ui(program, location, v0, v1, v2) __dbc_gles_glProgramUniform3ui(program, location, v0, v1, v2)
#define glProgramUniform3f(program, location, v0, v1, v2) __dbc_gles_glProgramUniform3f(program, location, v0, v1, v2)
#define glUniform1fv(location, count, value) __dbc_gles_glUniform1fv(location, count, value)
#define glVertexAttribI4i(index, x, y, z, w) __dbc_gles_glVertexAttribI4i(index, x, y, z, w)
#define glIsRenderbuffer(renderbuffer) __dbc_gles_glIsRenderbuffer(renderbuffer)
#define glDispatchComputeIndirect(indirect) __dbc_gles_glDispatchComputeIndirect(indirect)
#define glProgramUniform4f(program, location, v0, v1, v2, v3) __dbc_gles_glProgramUniform4f(program, location, v0, v1, v2, v3)
#define glBindBufferBase(target, index, buffer) __dbc_gles_glBindBufferBase(target, index, buffer)
#define glGetProgramBinary(program, bufSize, length, binaryFormat, binary) __dbc_gles_glGetProgramBinary(program, bufSize, length, binaryFormat, binary)
#define glVertexAttrib1fv(index, v) __dbc_gles_glVertexAttrib1fv(index, v)
#define glGetUniformuiv(program, location, params) __dbc_gles_glGetUniformuiv(program, location, params)
#define glMemoryBarrier(barriers) __dbc_gles_glMemoryBarrier(barriers)
#define glGetShaderPrecisionFormat(shadertype, precisiontype, range, precision) __dbc_gles_glGetShaderPrecisionFormat(shadertype, precisiontype, range, precision)
#define glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height) __dbc_gles_glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height)
#define glDisable(cap) __dbc_gles_glDisable(cap)
#define glBlendFunc(sfactor, dfactor) __dbc_gles_glBlendFunc(sfactor, dfactor)
#define glDrawArrays(mode, first, count) __dbc_gles_glDrawArrays(mode, first, count)
#define glVertexAttribPointer(index, size, type, normalized, stride, pointer) __dbc_gles_glVertexAttribPointer(index, size, type, normalized, stride, pointer)
#define glDepthFunc(func) __dbc_gles_glDepthFunc(func)
#define glPushDebugGroup(source, id, length, message) __dbc_gles_glPushDebugGroup(source, id, length, message)
#define glMemoryBarrierByRegion(barriers) __dbc_gles_glMemoryBarrierByRegion(barriers)
#define glActiveTexture(texture) __dbc_gles_glActiveTexture(texture)
#define glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels) __dbc_gles_glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels)
#define glGetTexParameterIiv(target, pname, params) __dbc_gles_glGetTexParameterIiv(target, pname, params)
#define glUniformMatrix3x4fv(location, count, transpose, value) __dbc_gles_glUniformMatrix3x4fv(location, count, transpose, value)
#define glUniform2f(location, v0, v1) __dbc_gles_glUniform2f(location, v0, v1)
#define glDepthMask(flag) __dbc_gles_glDepthMask(flag)
#define glBindSampler(unit, sampler) __dbc_gles_glBindSampler(unit, sampler)
#define glAttachShader(program, shader) __dbc_gles_glAttachShader(program, shader)
#define glGetShaderSource(shader, bufSize, length, source) __dbc_gles_glGetShaderSource(shader, bufSize, length, source)
#define glUniform3iv(location, count, value) __dbc_gles_glUniform3iv(location, count, value)
#define glFramebufferTexture2D(target, attachment, textarget, texture, level) __dbc_gles_glFramebufferTexture2D(target, attachment, textarget, texture, level)
#define glUniform1i(location, v0) __dbc_gles_glUniform1i(location, v0)
#define glProgramUniformMatrix4x2fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix4x2fv(program, location, count, transpose, value)
#define glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha) __dbc_gles_glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha)
#define glVertexAttrib2fv(index, v) __dbc_gles_glVertexAttrib2fv(index, v)
#define glProgramUniform2f(program, location, v0, v1) __dbc_gles_glProgramUniform2f(program, location, v0, v1)
#define glProgramUniform1iv(program, location, count, value) __dbc_gles_glProgramUniform1iv(program, location, count, value)
#define glIsSampler(sampler) __dbc_gles_glIsSampler(sampler)
#define glGetObjectPtrLabel(ptr, bufSize, length, label) __dbc_gles_glGetObjectPtrLabel(ptr, bufSize, length, label)
#define glUniform2uiv(location, count, value) __dbc_gles_glUniform2uiv(location, count, value)
#define glDrawArraysIndirect(mode, indirect) __dbc_gles_glDrawArraysIndirect(mode, indirect)
#define glProgramUniform3fv(program, location, count, value) __dbc_gles_glProgramUniform3fv(program, location, count, value)
#define glMinSampleShading(value) __dbc_gles_glMinSampleShading(value)
#define glFrontFace(mode) __dbc_gles_glFrontFace(mode)
#define glIsShader(shader) __dbc_gles_glIsShader(shader)
#define glLineWidth(width) __dbc_gles_glLineWidth(width)
#define glVertexAttribI4iv(index, v) __dbc_gles_glVertexAttribI4iv(index, v)
#define glCompileShader(shader) __dbc_gles_glCompileShader(shader)
#define glUniform2fv(location, count, value) __dbc_gles_glUniform2fv(location, count, value)
#define glDeleteFramebuffers(n, framebuffers) __dbc_gles_glDeleteFramebuffers(n, framebuffers)
#define glTransformFeedbackVaryings(program, count, varyings, bufferMode) __dbc_gles_glTransformFeedbackVaryings(program, count, varyings, bufferMode)
#define glDrawArraysInstanced(mode, first, count, instancecount) __dbc_gles_glDrawArraysInstanced(mode, first, count, instancecount)
#define glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter) __dbc_gles_glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter)
#define glProgramUniform4fv(program, location, count, value) __dbc_gles_glProgramUniform4fv(program, location, count, value)
#define glProgramUniformMatrix2x4fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix2x4fv(program, location, count, transpose, value)
#define glUniform3ui(location, v0, v1, v2) __dbc_gles_glUniform3ui(location, v0, v1, v2)
#define glGetShaderiv(shader, pname, params) __dbc_gles_glGetShaderiv(shader, pname, params)
#define glGetTexParameterIuiv(target, pname, params) __dbc_gles_glGetTexParameterIuiv(target, pname, params)
#define glClearBufferfi(buffer, drawbuffer, depth, stencil) __dbc_gles_glClearBufferfi(buffer, drawbuffer, depth, stencil)
#define glIsSync(sync) __dbc_gles_glIsSync(sync)
#define glBufferSubData(target, offset, size, data) __dbc_gles_glBufferSubData(target, offset, size, data)
#define glLinkProgram(program) __dbc_gles_glLinkProgram(program)
#define glSampleCoverage(value, invert) __dbc_gles_glSampleCoverage(value, invert)
#define glBindTexture(target, texture) __dbc_gles_glBindTexture(target, texture)
#define glProgramUniform1ui(program, location, v0) __dbc_gles_glProgramUniform1ui(program, location, v0)
#define glProgramUniform2fv(program, location, count, value) __dbc_gles_glProgramUniform2fv(program, location, count, value)
#define glUniformMatrix4fv(location, count, transpose, value) __dbc_gles_glUniformMatrix4fv(location, count, transpose, value)
#define glPauseTransformFeedback() __dbc_gles_glPauseTransformFeedback()
#define glUniform2i(location, v0, v1) __dbc_gles_glUniform2i(location, v0, v1)
#define glProgramUniform3i(program, location, v0, v1, v2) __dbc_gles_glProgramUniform3i(program, location, v0, v1, v2)
#define glIsTexture(texture) __dbc_gles_glIsTexture(texture)
#define glClearBufferfv(buffer, drawbuffer, value) __dbc_gles_glClearBufferfv(buffer, drawbuffer, value)
#define glBindBufferRange(target, index, buffer, offset, size) __dbc_gles_glBindBufferRange(target, index, buffer, offset, size)
#define glGetProgramiv(program, pname, params) __dbc_gles_glGetProgramiv(program, pname, params)
#define glProgramUniform4i(program, location, v0, v1, v2, v3) __dbc_gles_glProgramUniform4i(program, location, v0, v1, v2, v3)
#define glStencilFunc(func, ref, mask) __dbc_gles_glStencilFunc(func, ref, mask)
#define glClearBufferiv(buffer, drawbuffer, value) __dbc_gles_glClearBufferiv(buffer, drawbuffer, value)
#define glGetTransformFeedbackVarying(program, index, bufSize, length, size, type, name) __dbc_gles_glGetTransformFeedbackVarying(program, index, bufSize, length, size, type, name)
#define glUniform1iv(location, count, value) __dbc_gles_glUniform1iv(location, count, value)
#define glUniform3f(location, v0, v1, v2) __dbc_gles_glUniform3f(location, v0, v1, v2)
#define glVertexBindingDivisor(bindingindex, divisor) __dbc_gles_glVertexBindingDivisor(bindingindex, divisor)
#define glBeginQuery(target, id) __dbc_gles_glBeginQuery(target, id)
#define glGetProgramInfoLog(program, bufSize, length, infoLog) __dbc_gles_glGetProgramInfoLog(program, bufSize, length, infoLog)
#define glProgramUniform2i(program, location, v0, v1) __dbc_gles_glProgramUniform2i(program, location, v0, v1)
#define glStencilFuncSeparate(face, func, ref, mask) __dbc_gles_glStencilFuncSeparate(face, func, ref, mask)
#define glVertexAttribI4ui(index, x, y, z, w) __dbc_gles_glVertexAttribI4ui(index, x, y, z, w)
#define glClearBufferuiv(buffer, drawbuffer, value) __dbc_gles_glClearBufferuiv(buffer, drawbuffer, value)
#define glIsTransformFeedback(id) __dbc_gles_glIsTransformFeedback(id)
#define glDisableVertexAttribArray(index) __dbc_gles_glDisableVertexAttribArray(index)
#define glProgramUniform3uiv(program, location, count, value) __dbc_gles_glProgramUniform3uiv(program, location, count, value)
#define glShaderBinary(count, shaders, binaryFormat, binary, length) __dbc_gles_glShaderBinary(count, shaders, binaryFormat, binary, length)
#define glProgramUniformMatrix4x3fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix4x3fv(program, location, count, transpose, value)
#define glGetTexParameterfv(target, pname, params) __dbc_gles_glGetTexParameterfv(target, pname, params)
#define glWaitSync(sync, flags, timeout) __dbc_gles_glWaitSync(sync, flags, timeout)
#define glGetProgramInterfaceiv(program, programInterface, pname, params) __dbc_gles_glGetProgramInterfaceiv(program, programInterface, pname, params)
#define glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data) __dbc_gles_glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data)
#define glUniformMatrix4x2fv(location, count, transpose, value) __dbc_gles_glUniformMatrix4x2fv(location, count, transpose, value)
#define glGetnUniformfv(program, location, bufSize, params) __dbc_gles_glGetnUniformfv(program, location, bufSize, params)
#define glClearColor(red, green, blue, alpha) __dbc_gles_glClearColor(red, green, blue, alpha)
#define glCheckFramebufferStatus(target) __dbc_gles_glCheckFramebufferStatus(target)
#define glUniform1ui(location, v0) __dbc_gles_glUniform1ui(location, v0)
#define glGetString(name) __dbc_gles_glGetString(name)
#define glBindTransformFeedback(target, id) __dbc_gles_glBindTransformFeedback(target, id)
#define glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha) __dbc_gles_glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha)
#define glUniform3fv(location, count, value) __dbc_gles_glUniform3fv(location, count, value)
#define glGetTexParameteriv(target, pname, params) __dbc_gles_glGetTexParameteriv(target, pname, params)
#define glGetStringi(name, index) __dbc_gles_glGetStringi(name, index)
#define glDisablei(target, index) __dbc_gles_glDisablei(target, index)
#define glGetError() __dbc_gles_glGetError()
#define glProgramUniformMatrix3fv(program, location, count, transpose, value) __dbc_gles_glProgramUniformMatrix3fv(program, location, count, transpose, value)
#define glDrawElements(mode, count, type, indices) __dbc_gles_glDrawElements(mode, count, type, indices)
#define glIsVertexArray(array) __dbc_gles_glIsVertexArray(array)
#define glStencilMask(mask) __dbc_gles_glStencilMask(mask)
#define glBeginTransformFeedback(primitiveMode) __dbc_gles_glBeginTransformFeedback(primitiveMode)
#define glReleaseShaderCompiler() __dbc_gles_glReleaseShaderCompiler()
#define glUniform3uiv(location, count, value) __dbc_gles_glUniform3uiv(location, count, value)
#define glBindVertexArray(array) __dbc_gles_glBindVertexArray(array)
#define glStencilMaskSeparate(face, mask) __dbc_gles_glStencilMaskSeparate(face, mask)

#endif //DBC_LIBRARY_GLES_STATIC
//end block 0

#endif //DBC_LIBRARY_GLES_PRESENT

ErrorCode dbc_libLoadGLES(DBCLoaderFunc nullable loadfunc);
void dbc_libUnloadGLES(void);
bool dbc_libIsLoadedGLES(void);
bool dbc_libIsAvailableGLES(void);
DBCLibrary* dbc_libGetRawGLES(void);

#endif //DBC_LIBRARY_GLES_H
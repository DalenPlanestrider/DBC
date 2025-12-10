#ifndef DBC_LIB_GL_H
#define DBC_LIB_GL_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

#if DBC_LIBRARY_GL_PRESENT
//block 0
#include <GL/gl.h>

typedef void (*GLDEBUGPROC)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);

#if !DBC_LIBRARY_GL_STATIC
typedef void  (*PFN_glScissor)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glEndConditionalRender)();
typedef void  (*PFN_glVertexAttribI4uiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glDeleteTransformFeedbacks)(GLsizei n, const GLuint * ids);
typedef void  (*PFN_glGetVertexArrayIndexed64iv)(GLuint vaobj, GLuint index, GLenum pname, GLint64 * param);
typedef GLboolean (*PFN_glIsEnabled)(GLenum cap);
typedef void  (*PFN_glDrawRangeElements)(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void * indices);
typedef void  (*PFN_glProgramUniform3d)(GLuint program, GLint location, GLdouble v0, GLdouble v1, GLdouble v2);
typedef void  (*PFN_glTextureBarrier)();
typedef void  (*PFN_glVertexAttrib4Nuiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glTexParameterIuiv)(GLenum target, GLenum pname, const GLuint * params);
typedef void  (*PFN_glTexCoordP4uiv)(GLenum type, const GLuint * coords);
typedef void  (*PFN_glMultiTexCoordP1ui)(GLenum texture, GLenum type, GLuint coords);
typedef void  (*PFN_glGetnHistogram)(GLenum target, GLboolean reset, GLenum format, GLenum type, GLsizei bufSize, void * values);
typedef void  (*PFN_glDrawElementsBaseVertex)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLint basevertex);
typedef void  (*PFN_glUniform2iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glGetActiveAtomicCounterBufferiv)(GLuint program, GLuint bufferIndex, GLenum pname, GLint * params);
typedef void  (*PFN_glGetObjectLabel)(GLenum identifier, GLuint name, GLsizei bufSize, GLsizei * length, GLchar * label);
typedef void  (*PFN_glDepthRangef)(GLfloat n, GLfloat f);
typedef void  (*PFN_glUniform3i)(GLint location, GLint v0, GLint v1, GLint v2);
typedef void  (*PFN_glStencilMaskSeparate)(GLenum face, GLuint mask);
typedef void  (*PFN_glTextureBuffer)(GLuint texture, GLenum internalformat, GLuint buffer);
typedef void  (*PFN_glStencilOp)(GLenum fail, GLenum zfail, GLenum zpass);
typedef void  (*PFN_glProgramUniform1uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glPolygonMode)(GLenum face, GLenum mode);
typedef void  (*PFN_glVertexAttrib3s)(GLuint index, GLshort x, GLshort y, GLshort z);
typedef void  (*PFN_glBindBuffersRange)(GLenum target, GLuint first, GLsizei count, const GLuint * buffers, const GLintptr * offsets, const GLsizeiptr * sizes);
typedef void  (*PFN_glMultiDrawArrays)(GLenum mode, const GLint * first, const GLsizei * count, GLsizei drawcount);
typedef void  (*PFN_glClearNamedFramebufferiv)(GLuint framebuffer, GLenum buffer, GLint drawbuffer, const GLint * value);
typedef void  (*PFN_glMultiTexCoordP1uiv)(GLenum texture, GLenum type, const GLuint * coords);
typedef void  (*PFN_glTexStorage2DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations);
typedef void  (*PFN_glGetActiveUniformName)(GLuint program, GLuint uniformIndex, GLsizei bufSize, GLsizei * length, GLchar * uniformName);
typedef void  (*PFN_glGetProgramResourceName)(GLuint program, GLenum programInterface, GLuint index, GLsizei bufSize, GLsizei * length, GLchar * name);
typedef void  (*PFN_glGetTransformFeedbacki64_v)(GLuint xfb, GLenum pname, GLuint index, GLint64 * param);
typedef void  (*PFN_glScissorArrayv)(GLuint first, GLsizei count, const GLint * v);
typedef void  (*PFN_glGetVertexArrayIndexediv)(GLuint vaobj, GLuint index, GLenum pname, GLint * param);
typedef void  (*PFN_glGetnPixelMapusv)(GLenum map, GLsizei bufSize, GLushort * values);
typedef void  (*PFN_glCopyTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glFramebufferTexture3D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLint zoffset);
typedef void  (*PFN_glVertexAttribI1ui)(GLuint index, GLuint x);
typedef void  (*PFN_glProgramUniformMatrix4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBindVertexBuffer)(GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride);
typedef void  (*PFN_glColorMask)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
typedef void  (*PFN_glVertexAttribI4usv)(GLuint index, const GLushort * v);
typedef void  (*PFN_glGenRenderbuffers)(GLsizei n, GLuint * renderbuffers);
typedef void  (*PFN_glProgramUniform1i)(GLuint program, GLint location, GLint v0);
typedef void  (*PFN_glViewportIndexedf)(GLuint index, GLfloat x, GLfloat y, GLfloat w, GLfloat h);
typedef void  (*PFN_glStencilOpSeparate)(GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass);
typedef void  (*PFN_glGetActiveAttrib)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLint * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glVertexAttrib4Nusv)(GLuint index, const GLushort * v);
typedef GLboolean (*PFN_glIsEnabledi)(GLenum target, GLuint index);
typedef void  (*PFN_glDrawRangeElementsBaseVertex)(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void * indices, GLint basevertex);
typedef void  (*PFN_glVertexAttrib4uiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glDeleteVertexArrays)(GLsizei n, const GLuint * arrays);
typedef void  (*PFN_glUniformMatrix3x2dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glVertexAttrib3d)(GLuint index, GLdouble x, GLdouble y, GLdouble z);
typedef void  (*PFN_glGenBuffers)(GLsizei n, GLuint * buffers);
typedef void  (*PFN_glMultiTexCoordP2ui)(GLenum texture, GLenum type, GLuint coords);
typedef void  (*PFN_glUniform1d)(GLint location, GLdouble x);
typedef void  (*PFN_glPolygonOffset)(GLfloat factor, GLfloat units);
typedef void  (*PFN_glCompressedTexImage3D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniform2ui)(GLint location, GLuint v0, GLuint v1);
typedef void  (*PFN_glClearNamedFramebufferuiv)(GLuint framebuffer, GLenum buffer, GLint drawbuffer, const GLuint * value);
typedef void  (*PFN_glDrawBuffer)(GLenum buf);
typedef void  (*PFN_glBindFragDataLocation)(GLuint program, GLuint color, const GLchar * name);
typedef void  (*PFN_glGetTransformFeedbacki_v)(GLuint xfb, GLenum pname, GLuint index, GLint * param);
typedef void  (*PFN_glBindVertexBuffers)(GLuint first, GLsizei count, const GLuint * buffers, const GLintptr * offsets, const GLsizei * strides);
typedef void  (*PFN_glGetActiveUniformsiv)(GLuint program, GLsizei uniformCount, const GLuint * uniformIndices, GLenum pname, GLint * params);
typedef void  (*PFN_glTextureBufferRange)(GLuint texture, GLenum internalformat, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void  (*PFN_glGetRenderbufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glProgramUniform3iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glEndQuery)(GLenum target);
typedef void  (*PFN_glUniform1uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glProgramUniformMatrix2x3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glTexStorage3D)(GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth);
typedef void  (*PFN_glDrawBuffers)(GLsizei n, const GLenum * bufs);
typedef void  (*PFN_glGetVertexAttribPointerv)(GLuint index, GLenum pname, void ** pointer);
typedef void  (*PFN_glUniformMatrix3x2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glMultiTexCoordP2uiv)(GLenum texture, GLenum type, const GLuint * coords);
typedef void  (*PFN_glCompressedTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glVertexAttribI1uiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glProgramUniform2d)(GLuint program, GLint location, GLdouble v0, GLdouble v1);
typedef void  (*PFN_glVertexAttribIFormat)(GLuint attribindex, GLint size, GLenum type, GLuint relativeoffset);
typedef void  (*PFN_glCompressedTextureSubImage1D)(GLuint texture, GLint level, GLint xoffset, GLsizei width, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glVertexAttrib4bv)(GLuint index, const GLbyte * v);
typedef void  (*PFN_glGetnPolygonStipple)(GLsizei bufSize, GLubyte * pattern);
typedef void  (*PFN_glTexParameterf)(GLenum target, GLenum pname, GLfloat param);
typedef void  (*PFN_glTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glVertexAttrib4usv)(GLuint index, const GLushort * v);
typedef void  (*PFN_glMultiDrawArraysIndirect)(GLenum mode, const void * indirect, GLsizei drawcount, GLsizei stride);
typedef void  (*PFN_glGetnMapdv)(GLenum target, GLenum query, GLsizei bufSize, GLdouble * v);
typedef void  (*PFN_glInvalidateBufferSubData)(GLuint buffer, GLintptr offset, GLsizeiptr length);
typedef void  (*PFN_glProvokingVertex)(GLenum mode);
typedef void  (*PFN_glGetTransformFeedbackiv)(GLuint xfb, GLenum pname, GLint * param);
typedef void  (*PFN_glEnable)(GLenum cap);
typedef void  (*PFN_glUniform1f)(GLint location, GLfloat v0);
typedef void  (*PFN_glGenSamplers)(GLsizei count, GLuint * samplers);
typedef void  (*PFN_glProgramUniform2iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glMultiTexCoordP3ui)(GLenum texture, GLenum type, GLuint coords);
typedef void  (*PFN_glDrawTransformFeedback)(GLenum mode, GLuint id);
typedef void  (*PFN_glGetnUniformiv)(GLuint program, GLint location, GLsizei bufSize, GLint * params);
typedef void  (*PFN_glDetachShader)(GLuint program, GLuint shader);
typedef void  (*PFN_glTexParameterfv)(GLenum target, GLenum pname, const GLfloat * params);
typedef void  (*PFN_glBlendColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void  (*PFN_glColorMaski)(GLuint index, GLboolean r, GLboolean g, GLboolean b, GLboolean a);
typedef void  (*PFN_glResumeTransformFeedback)();
typedef void  (*PFN_glEndQueryIndexed)(GLenum target, GLuint index);
typedef void  (*PFN_glActiveShaderProgram)(GLuint pipeline, GLuint program);
typedef void  (*PFN_glInvalidateFramebuffer)(GLenum target, GLsizei numAttachments, const GLenum * attachments);
typedef void  (*PFN_glDeleteBuffers)(GLsizei n, const GLuint * buffers);
typedef void  (*PFN_glBindFragDataLocationIndexed)(GLuint program, GLuint colorNumber, GLuint index, const GLchar * name);
typedef void  (*PFN_glClearStencil)(GLint s);
typedef void  (*PFN_glVertexAttribI2i)(GLuint index, GLint x, GLint y);
typedef void  (*PFN_glProgramUniformMatrix4x2dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glVertexAttrib3sv)(GLuint index, const GLshort * v);
typedef void  (*PFN_glVertexAttrib4d)(GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w);
typedef void  (*PFN_glGetnSeparableFilter)(GLenum target, GLenum format, GLenum type, GLsizei rowBufSize, void * row, GLsizei columnBufSize, void * column, void * span);
typedef GLsync (*PFN_glFenceSync)(GLenum condition, GLbitfield flags);
typedef void  (*PFN_glDrawElementsIndirect)(GLenum mode, GLenum type, const void * indirect);
typedef void  (*PFN_glUniform2d)(GLint location, GLdouble x, GLdouble y);
typedef void  (*PFN_glInvalidateBufferData)(GLuint buffer);
typedef void  (*PFN_glMultiTexCoordP3uiv)(GLenum texture, GLenum type, const GLuint * coords);
typedef void  (*PFN_glMultiDrawElementsIndirect)(GLenum mode, GLenum type, const void * indirect, GLsizei drawcount, GLsizei stride);
typedef void  (*PFN_glTransformFeedbackBufferBase)(GLuint xfb, GLuint index, GLuint buffer);
typedef void  (*PFN_glGetProgramResourceiv)(GLuint program, GLenum programInterface, GLuint index, GLsizei propCount, const GLenum * props, GLsizei count, GLsizei * length, GLint * params);
typedef void  (*PFN_glClearTexImage)(GLuint texture, GLint level, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glProgramUniform3ui)(GLuint program, GLint location, GLuint v0, GLuint v1, GLuint v2);
typedef void  (*PFN_glTexParameteri)(GLenum target, GLenum pname, GLint param);
typedef void  (*PFN_glProgramUniform3f)(GLuint program, GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void  (*PFN_glUniform1fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttribIPointer)(GLuint index, GLint size, GLenum type, GLsizei stride, const void * pointer);
typedef void  (*PFN_glUniformMatrix3x4dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glProgramUniform2dv)(GLuint program, GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glInvalidateNamedFramebufferData)(GLuint framebuffer, GLsizei numAttachments, const GLenum * attachments);
typedef void  (*PFN_glGenFramebuffers)(GLsizei n, GLuint * framebuffers);
typedef void  (*PFN_glGetActiveSubroutineName)(GLuint program, GLenum shadertype, GLuint index, GLsizei bufSize, GLsizei * length, GLchar * name);
typedef void  (*PFN_glDrawTransformFeedbackInstanced)(GLenum mode, GLuint id, GLsizei instancecount);
typedef void  (*PFN_glDispatchComputeIndirect)(GLintptr indirect);
typedef void  (*PFN_glEndTransformFeedback)();
typedef void  (*PFN_glDrawElementsInstanced)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount);
typedef void  (*PFN_glGetProgramBinary)(GLuint program, GLsizei bufSize, GLsizei * length, GLenum * binaryFormat, void * binary);
typedef void  (*PFN_glGetnMapfv)(GLenum target, GLenum query, GLsizei bufSize, GLfloat * v);
typedef void  (*PFN_glVertexAttrib3dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glUniform2dv)(GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glCopyTexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glMultiTexCoordP4ui)(GLenum texture, GLenum type, GLuint coords);
typedef void  (*PFN_glDisable)(GLenum cap);
typedef void  (*PFN_glMemoryBarrier)(GLbitfield barriers);
typedef void  (*PFN_glTransformFeedbackBufferRange)(GLuint xfb, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef GLuint (*PFN_glGetUniformBlockIndex)(GLuint program, const GLchar * uniformBlockName);
typedef void  (*PFN_glProgramUniformMatrix2x4dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glViewportIndexedfv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glDrawArrays)(GLenum mode, GLint first, GLsizei count);
typedef void  (*PFN_glDepthFunc)(GLenum func);
typedef GLboolean (*PFN_glIsFramebuffer)(GLuint framebuffer);
typedef void  (*PFN_glTexStorage3DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLboolean fixedsamplelocations);
typedef void  (*PFN_glPushDebugGroup)(GLenum source, GLuint id, GLsizei length, const GLchar * message);
typedef void  (*PFN_glTexParameteriv)(GLenum target, GLenum pname, const GLint * params);
typedef void  (*PFN_glGetVertexAttribdv)(GLuint index, GLenum pname, GLdouble * params);
typedef void  (*PFN_glProgramUniform2ui)(GLuint program, GLint location, GLuint v0, GLuint v1);
typedef void  (*PFN_glMemoryBarrierByRegion)(GLbitfield barriers);
typedef void  (*PFN_glGetSamplerParameterIiv)(GLuint sampler, GLenum pname, GLint * params);
typedef void  (*PFN_glActiveTexture)(GLenum texture);
typedef void  (*PFN_glScissorIndexed)(GLuint index, GLint left, GLint bottom, GLsizei width, GLsizei height);
typedef void  (*PFN_glInvalidateNamedFramebufferSubData)(GLuint framebuffer, GLsizei numAttachments, const GLenum * attachments, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glCopyTextureSubImage2D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glGenTextures)(GLsizei n, GLuint * textures);
typedef void  (*PFN_glUniformMatrix3x4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glFramebufferParameteri)(GLenum target, GLenum pname, GLint param);
typedef void  (*PFN_glUniform2f)(GLint location, GLfloat v0, GLfloat v1);
typedef void  (*PFN_glVertexAttribI2iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glVertexAttribBinding)(GLuint attribindex, GLuint bindingindex);
typedef void  (*PFN_glDepthMask)(GLboolean flag);
typedef void  (*PFN_glMultiTexCoordP4uiv)(GLenum texture, GLenum type, const GLuint * coords);
typedef void  (*PFN_glGetVertexArrayiv)(GLuint vaobj, GLenum pname, GLint * param);
typedef void  (*PFN_glCompressedTextureSubImage2D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniform3iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glVertexAttrib4Nbv)(GLuint index, const GLbyte * v);
typedef void  (*PFN_glGetActiveSubroutineUniformName)(GLuint program, GLenum shadertype, GLuint index, GLsizei bufSize, GLsizei * length, GLchar * name);
typedef void  (*PFN_glGetProgramStageiv)(GLuint program, GLenum shadertype, GLenum pname, GLint * values);
typedef void  (*PFN_glDepthRange)(GLdouble n, GLdouble f);
typedef void  (*PFN_glUniform1i)(GLint location, GLint v0);
typedef void  (*PFN_glVertexAttribDivisor)(GLuint index, GLuint divisor);
typedef void  (*PFN_glProgramUniformMatrix4x2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBindFramebuffer)(GLenum target, GLuint framebuffer);
typedef void  (*PFN_glGetUniformIndices)(GLuint program, GLsizei uniformCount, const GLchar *const* uniformNames, GLuint * uniformIndices);
typedef void  (*PFN_glFinish)();
typedef void  (*PFN_glProgramUniform1iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glProgramUniform2f)(GLuint program, GLint location, GLfloat v0, GLfloat v1);
typedef void  (*PFN_glClearTexSubImage)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glGetObjectPtrLabel)(const void * ptr, GLsizei bufSize, GLsizei * length, GLchar * label);
typedef void  (*PFN_glUniform2uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glGetnMapiv)(GLenum target, GLenum query, GLsizei bufSize, GLint * v);
typedef void  (*PFN_glBlendEquation)(GLenum mode);
typedef void  (*PFN_glVertexAttribI2ui)(GLuint index, GLuint x, GLuint y);
typedef void  (*PFN_glDrawArraysIndirect)(GLenum mode, const void * indirect);
typedef void  (*PFN_glGenTransformFeedbacks)(GLsizei n, GLuint * ids);
typedef void  (*PFN_glProgramUniform3fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttribL1d)(GLuint index, GLdouble x);
typedef void  (*PFN_glVertexAttrib3f)(GLuint index, GLfloat x, GLfloat y, GLfloat z);
typedef void  (*PFN_glEnableVertexArrayAttrib)(GLuint vaobj, GLuint index);
typedef void  (*PFN_glMinSampleShading)(GLfloat value);
typedef void  (*PFN_glInvalidateSubFramebuffer)(GLenum target, GLsizei numAttachments, const GLenum * attachments, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glGetnTexImage)(GLenum target, GLint level, GLenum format, GLenum type, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glLineWidth)(GLfloat width);
typedef void  (*PFN_glPopDebugGroup)();
typedef void  (*PFN_glDrawTransformFeedbackStream)(GLenum mode, GLuint id, GLuint stream);
typedef void  (*PFN_glUniform2fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttrib4Niv)(GLuint index, const GLint * v);
typedef void  (*PFN_glObjectLabel)(GLenum identifier, GLuint name, GLsizei length, const GLchar * label);
typedef void  (*PFN_glDeleteFramebuffers)(GLsizei n, const GLuint * framebuffers);
typedef void  (*PFN_glTransformFeedbackVaryings)(GLuint program, GLsizei count, const GLchar *const* varyings, GLenum bufferMode);
typedef void  (*PFN_glDrawArraysInstanced)(GLenum mode, GLint first, GLsizei count, GLsizei instancecount);
typedef void  (*PFN_glProgramUniform1d)(GLuint program, GLint location, GLdouble v0);
typedef void  (*PFN_glGetNamedRenderbufferParameteriv)(GLuint renderbuffer, GLenum pname, GLint * params);
typedef GLint (*PFN_glGetUniformLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetActiveSubroutineUniformiv)(GLuint program, GLenum shadertype, GLuint index, GLenum pname, GLint * values);
typedef void  (*PFN_glProgramUniformMatrix2x4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glPrimitiveRestartIndex)(GLuint index);
typedef void  (*PFN_glUniform3ui)(GLint location, GLuint v0, GLuint v1, GLuint v2);
typedef void  (*PFN_glUniformMatrix4dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glGetAttachedShaders)(GLuint program, GLsizei maxCount, GLsizei * count, GLuint * shaders);
typedef void  (*PFN_glFramebufferRenderbuffer)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
typedef void  (*PFN_glVertexAttrib4dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glVertexArrayVertexBuffer)(GLuint vaobj, GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride);
typedef void  (*PFN_glDispatchCompute)(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
typedef void  (*PFN_glBlitNamedFramebuffer)(GLuint readFramebuffer, GLuint drawFramebuffer, GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
typedef void  (*PFN_glGetVertexAttribfv)(GLuint index, GLenum pname, GLfloat * params);
typedef void  (*PFN_glColorP3ui)(GLenum type, GLuint color);
typedef void  (*PFN_glDrawTransformFeedbackStreamInstanced)(GLenum mode, GLuint id, GLuint stream, GLsizei instancecount);
typedef void  (*PFN_glCompressedTexSubImage1D)(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glVertexAttribL1dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glGenVertexArrays)(GLsizei n, GLuint * arrays);
typedef void  (*PFN_glGetSamplerParameterIuiv)(GLuint sampler, GLenum pname, GLuint * params);
typedef void  (*PFN_glGetVertexAttribIiv)(GLuint index, GLenum pname, GLint * params);
typedef void  (*PFN_glBindImageTexture)(GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format);
typedef void  (*PFN_glSampleCoverage)(GLfloat value, GLboolean invert);
typedef void  (*PFN_glLinkProgram)(GLuint program);
typedef void  (*PFN_glUniform3d)(GLint location, GLdouble x, GLdouble y, GLdouble z);
typedef void  (*PFN_glDrawElementsInstancedBaseInstance)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount, GLuint baseinstance);
typedef void  (*PFN_glGetnUniformuiv)(GLuint program, GLint location, GLsizei bufSize, GLuint * params);
typedef void  (*PFN_glLogicOp)(GLenum opcode);
typedef void  (*PFN_glNormalP3ui)(GLenum type, GLuint coords);
typedef void  (*PFN_glSecondaryColorP3ui)(GLenum type, GLuint color);
typedef void  (*PFN_glGetDoublei_v)(GLenum target, GLuint index, GLdouble * data);
typedef void  (*PFN_glTexSubImage1D)(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glVertexAttrib4Nsv)(GLuint index, const GLshort * v);
typedef void  (*PFN_glColorP3uiv)(GLenum type, const GLuint * color);
typedef void  (*PFN_glProgramUniform1ui)(GLuint program, GLint location, GLuint v0);
typedef void  (*PFN_glProgramUniform2fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glUniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glVertexAttribI2uiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glQueryCounter)(GLuint id, GLenum target);
typedef GLint (*PFN_glGetAttribLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetnMinmax)(GLenum target, GLboolean reset, GLenum format, GLenum type, GLsizei bufSize, void * values);
typedef void  (*PFN_glGetActiveUniform)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLint * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glInvalidateTexImage)(GLuint texture, GLint level);
typedef void  (*PFN_glDisableVertexArrayAttrib)(GLuint vaobj, GLuint index);
typedef void  (*PFN_glFlush)();
typedef void  (*PFN_glBlendEquationSeparate)(GLenum modeRGB, GLenum modeAlpha);
typedef void  (*PFN_glUniform2i)(GLint location, GLint v0, GLint v1);
typedef void  (*PFN_glProgramUniform3i)(GLuint program, GLint location, GLint v0, GLint v1, GLint v2);
typedef void  (*PFN_glProgramUniformMatrix4x3dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glNormalP3uiv)(GLenum type, const GLuint * coords);
typedef void  (*PFN_glSecondaryColorP3uiv)(GLenum type, const GLuint * color);
typedef void  (*PFN_glProgramUniform1dv)(GLuint program, GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glVertexArrayVertexBuffers)(GLuint vaobj, GLuint first, GLsizei count, const GLuint * buffers, const GLintptr * offsets, const GLsizei * strides);
typedef void  (*PFN_glPatchParameterfv)(GLenum pname, const GLfloat * values);
typedef void  (*PFN_glScissorIndexedv)(GLuint index, const GLint * v);
typedef void  (*PFN_glFlushMappedBufferRange)(GLenum target, GLintptr offset, GLsizeiptr length);
typedef void  (*PFN_glColorP4ui)(GLenum type, GLuint color);
typedef void  (*PFN_glDepthRangeArrayv)(GLuint first, GLsizei count, const GLdouble * v);
typedef void  (*PFN_glCopyTextureSubImage3D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glObjectPtrLabel)(const void * ptr, GLsizei length, const GLchar * label);
typedef void  (*PFN_glUniform3dv)(GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glInvalidateTexSubImage)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth);
typedef void  (*PFN_glGetProgramiv)(GLuint program, GLenum pname, GLint * params);
typedef void  (*PFN_glEnableVertexAttribArray)(GLuint index);
typedef void  (*PFN_glGetUniformSubroutineuiv)(GLenum shadertype, GLint location, GLuint * params);
typedef void  (*PFN_glGenProgramPipelines)(GLsizei n, GLuint * pipelines);
typedef void  (*PFN_glVertexAttribFormat)(GLuint attribindex, GLint size, GLenum type, GLboolean normalized, GLuint relativeoffset);
typedef void  (*PFN_glPatchParameteri)(GLenum pname, GLint value);
typedef void  (*PFN_glGetnUniformdv)(GLuint program, GLint location, GLsizei bufSize, GLdouble * params);
typedef void  (*PFN_glVertexAttrib4Nub)(GLuint index, GLubyte x, GLubyte y, GLubyte z, GLubyte w);
typedef void  (*PFN_glColorP4uiv)(GLenum type, const GLuint * color);
typedef void  (*PFN_glVertexAttrib4f)(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
typedef void  (*PFN_glVertexAttribI3i)(GLuint index, GLint x, GLint y, GLint z);
typedef void  (*PFN_glTexStorage1D)(GLenum target, GLsizei levels, GLenum internalformat, GLsizei width);
typedef void  (*PFN_glGetVertexAttribIuiv)(GLuint index, GLenum pname, GLuint * params);
typedef void  (*PFN_glDepthRangeIndexed)(GLuint index, GLdouble n, GLdouble f);
typedef void  (*PFN_glGetDoublev)(GLenum pname, GLdouble * data);
typedef void  (*PFN_glCompressedTextureSubImage3D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void  (*PFN_glUniform1iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glProgramUniformMatrix3dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glVertexAttrib3fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glFramebufferTextureLayer)(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer);
typedef void  (*PFN_glGetUniformdv)(GLuint program, GLint location, GLdouble * params);
typedef void  (*PFN_glGetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glEnablei)(GLenum target, GLuint index);
typedef void  (*PFN_glGenerateMipmap)(GLenum target);
typedef void  (*PFN_glProgramUniform2i)(GLuint program, GLint location, GLint v0, GLint v1);
typedef void  (*PFN_glGetVertexAttribiv)(GLuint index, GLenum pname, GLint * params);
typedef void  (*PFN_glUniformMatrix4x2dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glDrawArraysInstancedBaseInstance)(GLenum mode, GLint first, GLsizei count, GLsizei instancecount, GLuint baseinstance);
typedef void  (*PFN_glProgramUniform3dv)(GLuint program, GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glGetBooleani_v)(GLenum target, GLuint index, GLboolean * data);
typedef void  (*PFN_glTexParameterIiv)(GLenum target, GLenum pname, const GLint * params);
typedef void  (*PFN_glGetSamplerParameterfv)(GLuint sampler, GLenum pname, GLfloat * params);
typedef void  (*PFN_glProgramUniform1f)(GLuint program, GLint location, GLfloat v0);
typedef void  (*PFN_glGetUniformfv)(GLuint program, GLint location, GLfloat * params);
typedef void  (*PFN_glDrawElementsInstancedBaseVertex)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount, GLint basevertex);
typedef void  (*PFN_glDisableVertexAttribArray)(GLuint index);
typedef void  (*PFN_glProgramUniform3uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glGetnPixelMapfv)(GLenum map, GLsizei bufSize, GLfloat * values);
typedef void  (*PFN_glProgramBinary)(GLuint program, GLenum binaryFormat, const void * binary, GLsizei length);
typedef void  (*PFN_glProgramUniform2uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glProgramUniformMatrix4x3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glBindImageTextures)(GLuint first, GLsizei count, const GLuint * textures);
typedef void  (*PFN_glWaitSync)(GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef void  (*PFN_glGetProgramInterfaceiv)(GLuint program, GLenum programInterface, GLenum pname, GLint * params);
typedef GLboolean (*PFN_glIsBuffer)(GLuint buffer);
typedef void  (*PFN_glCompressedTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void * data);
typedef void  (*PFN_glUniformMatrix4x2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glGetVertexAttribLdv)(GLuint index, GLenum pname, GLdouble * params);
typedef void  (*PFN_glGetnUniformfv)(GLuint program, GLint location, GLsizei bufSize, GLfloat * params);
typedef void  (*PFN_glGetBooleanv)(GLenum pname, GLboolean * data);
typedef void  (*PFN_glUniform1ui)(GLint location, GLuint v0);
typedef void  (*PFN_glGetSamplerParameteriv)(GLuint sampler, GLenum pname, GLint * params);
typedef void  (*PFN_glTexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glVertexAttrib1d)(GLuint index, GLdouble x);
typedef void  (*PFN_glTexStorage2D)(GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glVertexAttribI1i)(GLuint index, GLint x);
typedef void  (*PFN_glGetActiveUniformBlockName)(GLuint program, GLuint uniformBlockIndex, GLsizei bufSize, GLsizei * length, GLchar * uniformBlockName);
typedef void  (*PFN_glVertexAttribI3iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glBlendEquationSeparatei)(GLuint buf, GLenum modeRGB, GLenum modeAlpha);
typedef void  (*PFN_glFlushMappedNamedBufferRange)(GLuint buffer, GLintptr offset, GLsizeiptr length);
typedef void  (*PFN_glGetQueryBufferObjecti64v)(GLuint id, GLuint buffer, GLenum pname, GLintptr offset);
typedef void  (*PFN_glGenQueries)(GLsizei n, GLuint * ids);
typedef void  (*PFN_glUniform3fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glVertexAttrib4Nubv)(GLuint index, const GLubyte * v);
typedef void  (*PFN_glMultiDrawElements)(GLenum mode, const GLsizei * count, GLenum type, const void *const* indices, GLsizei drawcount);
typedef void  (*PFN_glBufferData)(GLenum target, GLsizeiptr size, const void * data, GLenum usage);
typedef void  (*PFN_glDisablei)(GLenum target, GLuint index);
typedef void  (*PFN_glGetBufferParameteri64v)(GLenum target, GLenum pname, GLint64 * params);
typedef GLenum (*PFN_glGetError)();
typedef void  (*PFN_glProgramUniform1fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glProgramUniformMatrix3fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glDrawElementsInstancedBaseVertexBaseInstance)(GLenum mode, GLsizei count, GLenum type, const void * indices, GLsizei instancecount, GLint basevertex, GLuint baseinstance);
typedef void  (*PFN_glGenerateTextureMipmap)(GLuint texture);
typedef void  (*PFN_glDrawElements)(GLenum mode, GLsizei count, GLenum type, const void * indices);
typedef void  (*PFN_glGetnPixelMapuiv)(GLenum map, GLsizei bufSize, GLuint * values);
typedef void  (*PFN_glVertexAttribL2d)(GLuint index, GLdouble x, GLdouble y);
typedef void  (*PFN_glProgramParameteri)(GLuint program, GLenum pname, GLint value);
typedef void  (*PFN_glGetQueryBufferObjectiv)(GLuint id, GLuint buffer, GLenum pname, GLintptr offset);
typedef void  (*PFN_glUniform3uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glReleaseShaderCompiler)();
typedef void  (*PFN_glGetBufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glVertexAttribI3ui)(GLuint index, GLuint x, GLuint y, GLuint z);
typedef void  (*PFN_glGetActiveUniformBlockiv)(GLuint program, GLuint uniformBlockIndex, GLenum pname, GLint * params);
typedef void  (*PFN_glVertexAttribI1iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glMultiDrawElementsBaseVertex)(GLenum mode, const GLsizei * count, GLenum type, const void *const* indices, GLsizei drawcount, const GLint * basevertex);
typedef void  (*PFN_glProgramUniform4d)(GLuint program, GLint location, GLdouble v0, GLdouble v1, GLdouble v2, GLdouble v3);
typedef void  (*PFN_glPixelStoref)(GLenum pname, GLfloat param);
typedef void  (*PFN_glProgramUniform4uiv)(GLuint program, GLint location, GLsizei count, const GLuint * value);
typedef GLenum (*PFN_glCheckNamedFramebufferStatus)(GLuint framebuffer, GLenum target);
typedef void  (*PFN_glSampleMaski)(GLuint maskNumber, GLbitfield mask);
typedef void  (*PFN_glTexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void * pixels);
typedef GLuint (*PFN_glCreateShader)(GLenum type);
typedef void  (*PFN_glVertexAttrib4fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glVertexAttribP3ui)(GLuint index, GLenum type, GLboolean normalized, GLuint value);
typedef void  (*PFN_glUniformMatrix4x3dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glVertexP2uiv)(GLenum type, const GLuint * value);
typedef void  (*PFN_glUniform4iv)(GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glTexBuffer)(GLenum target, GLenum internalformat, GLuint buffer);
typedef void  (*PFN_glPointParameterf)(GLenum pname, GLfloat param);
typedef GLboolean (*PFN_glIsProgram)(GLuint program);
typedef GLenum (*PFN_glClientWaitSync)(GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef GLint (*PFN_glGetSubroutineUniformLocation)(GLuint program, GLenum shadertype, const GLchar * name);
typedef void  (*PFN_glVertexAttrib1dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glGetTextureParameterfv)(GLuint texture, GLenum pname, GLfloat * params);
typedef void  (*PFN_glVertexAttribL4dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glTextureParameterIiv)(GLuint texture, GLenum pname, const GLint * params);
typedef void  (*PFN_glPixelStorei)(GLenum pname, GLint param);
typedef void  (*PFN_glGetQueryBufferObjectui64v)(GLuint id, GLuint buffer, GLenum pname, GLintptr offset);
typedef void  (*PFN_glGetTexImage)(GLenum target, GLint level, GLenum format, GLenum type, void * pixels);
typedef void  (*PFN_glRenderbufferStorage)(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glGetMultisamplefv)(GLenum pname, GLuint index, GLfloat * val);
typedef void  (*PFN_glVertexP3ui)(GLenum type, GLuint value);
typedef void  (*PFN_glDeleteProgram)(GLuint program);
typedef void  (*PFN_glVertexAttribL2dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glTextureSubImage2D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void * pixels);
typedef void * (*PFN_glMapBufferRange)(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access);
typedef void  (*PFN_glHint)(GLenum target, GLenum mode);
typedef void  (*PFN_glGetUniformiv)(GLuint program, GLint location, GLint * params);
typedef void  (*PFN_glUniformMatrix4x3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glVertexAttribP3uiv)(GLuint index, GLenum type, GLboolean normalized, const GLuint * value);
typedef void  (*PFN_glCopyNamedBufferSubData)(GLuint readBuffer, GLuint writeBuffer, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size);
typedef void  (*PFN_glGetCompressedTextureImage)(GLuint texture, GLint level, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glGetSynciv)(GLsync sync, GLenum pname, GLsizei count, GLsizei * length, GLint * values);
typedef void  (*PFN_glUniform4d)(GLint location, GLdouble x, GLdouble y, GLdouble z, GLdouble w);
typedef void  (*PFN_glClampColor)(GLenum target, GLenum clamp);
typedef void  (*PFN_glVertexP3uiv)(GLenum type, const GLuint * value);
typedef void  (*PFN_glNamedRenderbufferStorageMultisample)(GLuint renderbuffer, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glDeleteProgramPipelines)(GLsizei n, const GLuint * pipelines);
typedef void  (*PFN_glVertexAttrib2dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glSamplerParameterIiv)(GLuint sampler, GLenum pname, const GLint * param);
typedef void  (*PFN_glBindAttribLocation)(GLuint program, GLuint index, const GLchar * name);
typedef void  (*PFN_glProgramUniformMatrix3x2dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glGetQueryBufferObjectuiv)(GLuint id, GLuint buffer, GLenum pname, GLintptr offset);
typedef GLuint (*PFN_glCreateShaderProgramv)(GLenum type, GLsizei count, const GLchar *const* strings);
typedef void  (*PFN_glTextureStorage2D)(GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glShaderSource)(GLuint shader, GLsizei count, const GLchar *const* string, const GLint * length);
typedef void  (*PFN_glVertexAttribI3uiv)(GLuint index, const GLuint * v);
typedef void  (*PFN_glGetIntegeri_v)(GLenum target, GLuint index, GLint * data);
typedef void  (*PFN_glUniform4ui)(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void  (*PFN_glGetTexLevelParameterfv)(GLenum target, GLint level, GLenum pname, GLfloat * params);
typedef void  (*PFN_glVertexP4ui)(GLenum type, GLuint value);
typedef GLboolean (*PFN_glIsProgramPipeline)(GLuint pipeline);
typedef void  (*PFN_glVertexAttribP4ui)(GLuint index, GLenum type, GLboolean normalized, GLuint value);
typedef void  (*PFN_glClipControl)(GLenum origin, GLenum depth);
typedef void  (*PFN_glTexImage2DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations);
typedef void  (*PFN_glBlendEquationi)(GLuint buf, GLenum mode);
typedef void  (*PFN_glGetTextureParameteriv)(GLuint texture, GLenum pname, GLint * params);
typedef void  (*PFN_glGetBufferPointerv)(GLenum target, GLenum pname, void ** params);
typedef void  (*PFN_glFramebufferTexture)(GLenum target, GLenum attachment, GLuint texture, GLint level);
typedef void  (*PFN_glGetNamedBufferParameteri64v)(GLuint buffer, GLenum pname, GLint64 * params);
typedef void  (*PFN_glTextureParameterIuiv)(GLuint texture, GLenum pname, const GLuint * params);
typedef void  (*PFN_glUniform4dv)(GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glUniformMatrix2dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glVertexAttrib1f)(GLuint index, GLfloat x);
typedef void  (*PFN_glProgramUniform4dv)(GLuint program, GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glVertexP4uiv)(GLenum type, const GLuint * value);
typedef void  (*PFN_glGetTextureImage)(GLuint texture, GLint level, GLenum format, GLenum type, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glVertexArrayAttribBinding)(GLuint vaobj, GLuint attribindex, GLuint bindingindex);
typedef void  (*PFN_glBindProgramPipeline)(GLuint pipeline);
typedef void  (*PFN_glClear)(GLbitfield mask);
typedef void  (*PFN_glGetQueryIndexediv)(GLenum target, GLuint index, GLenum pname, GLint * params);
typedef void  (*PFN_glNamedFramebufferDrawBuffer)(GLuint framebuffer, GLenum buf);
typedef GLboolean (*PFN_glIsQuery)(GLuint id);
typedef void  (*PFN_glGetFramebufferAttachmentParameteriv)(GLenum target, GLenum attachment, GLenum pname, GLint * params);
typedef void  (*PFN_glRenderbufferStorageMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height);
typedef void  (*PFN_glUniform1dv)(GLint location, GLsizei count, const GLdouble * value);
typedef void  (*PFN_glPointParameterfv)(GLenum pname, const GLfloat * params);
typedef void  (*PFN_glGetTexLevelParameteriv)(GLenum target, GLint level, GLenum pname, GLint * params);
typedef void  (*PFN_glVertexAttribI4bv)(GLuint index, const GLbyte * v);
typedef void  (*PFN_glVertexAttribP4uiv)(GLuint index, GLenum type, GLboolean normalized, const GLuint * value);
typedef void  (*PFN_glGetCompressedTextureSubImage)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glClearDepth)(GLdouble depth);
typedef void  (*PFN_glUniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void  (*PFN_glUniformSubroutinesuiv)(GLenum shadertype, GLsizei count, const GLuint * indices);
typedef void  (*PFN_glGetNamedBufferParameteriv)(GLuint buffer, GLenum pname, GLint * params);
typedef void  (*PFN_glBindBuffer)(GLenum target, GLuint buffer);
typedef void  (*PFN_glFramebufferTexture1D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef void  (*PFN_glBlendFunci)(GLuint buf, GLenum src, GLenum dst);
typedef void  (*PFN_glUniformMatrix2fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glNamedBufferData)(GLuint buffer, GLsizeiptr size, const void * data, GLenum usage);
typedef void  (*PFN_glNamedFramebufferDrawBuffers)(GLuint framebuffer, GLsizei n, const GLenum * bufs);
typedef void  (*PFN_glVertexArrayAttribFormat)(GLuint vaobj, GLuint attribindex, GLint size, GLenum type, GLboolean normalized, GLuint relativeoffset);
typedef void  (*PFN_glBindRenderbuffer)(GLenum target, GLuint renderbuffer);
typedef void  (*PFN_glProgramUniform4iv)(GLuint program, GLint location, GLsizei count, const GLint * value);
typedef void  (*PFN_glGetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glVertexAttrib2f)(GLuint index, GLfloat x, GLfloat y);
typedef void  (*PFN_glTexBufferRange)(GLenum target, GLenum internalformat, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void  (*PFN_glGetQueryObjecti64v)(GLuint id, GLenum pname, GLint64 * params);
typedef void  (*PFN_glBufferStorage)(GLenum target, GLsizeiptr size, const void * data, GLbitfield flags);
typedef void  (*PFN_glShaderStorageBlockBinding)(GLuint program, GLuint storageBlockIndex, GLuint storageBlockBinding);
typedef void  (*PFN_glDeleteQueries)(GLsizei n, const GLuint * ids);
typedef void  (*PFN_glVertexAttrib4iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glSamplerParameterIuiv)(GLuint sampler, GLenum pname, const GLuint * param);
typedef void  (*PFN_glClearDepthf)(GLfloat d);
typedef void  (*PFN_glProgramUniformMatrix3x2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glTextureParameterf)(GLuint texture, GLenum pname, GLfloat param);
typedef void  (*PFN_glCopyTexImage1D)(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLint border);
typedef void  (*PFN_glVertexAttribI4i)(GLuint index, GLint x, GLint y, GLint z, GLint w);
typedef void  (*PFN_glDebugMessageInsert)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar * buf);
typedef void  (*PFN_glNamedFramebufferParameteri)(GLuint framebuffer, GLenum pname, GLint param);
typedef void  (*PFN_glTextureStorage2DMultisample)(GLuint texture, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations);
typedef GLboolean (*PFN_glIsRenderbuffer)(GLuint renderbuffer);
typedef void  (*PFN_glProgramUniform4f)(GLuint program, GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void  (*PFN_glGetFloati_v)(GLenum target, GLuint index, GLfloat * data);
typedef void  (*PFN_glGetBufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, void * data);
typedef void  (*PFN_glBindBufferBase)(GLenum target, GLuint index, GLuint buffer);
typedef void  (*PFN_glVertexAttrib1fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glGetUniformuiv)(GLuint program, GLint location, GLuint * params);
typedef void  (*PFN_glGetShaderPrecisionFormat)(GLenum shadertype, GLenum precisiontype, GLint * range, GLint * precision);
typedef void  (*PFN_glBlendFunc)(GLenum sfactor, GLenum dfactor);
typedef void  (*PFN_glGetIntegerv)(GLenum pname, GLint * data);
typedef void  (*PFN_glVertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void * pointer);
typedef void  (*PFN_glVertexArrayAttribIFormat)(GLuint vaobj, GLuint attribindex, GLint size, GLenum type, GLuint relativeoffset);
typedef void  (*PFN_glVertexAttribL3d)(GLuint index, GLdouble x, GLdouble y, GLdouble z);
typedef void  (*PFN_glCreateTextures)(GLenum target, GLsizei n, GLuint * textures);
typedef void  (*PFN_glTextureSubImage3D)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glTexImage3D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glGetTexParameterIiv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glClearBufferData)(GLenum target, GLenum internalformat, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glVertexAttribLFormat)(GLuint attribindex, GLint size, GLenum type, GLuint relativeoffset);
typedef void  (*PFN_glCopyBufferSubData)(GLenum readTarget, GLenum writeTarget, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size);
typedef void  (*PFN_glGetTextureLevelParameterfv)(GLuint texture, GLint level, GLenum pname, GLfloat * params);
typedef void  (*PFN_glVertexAttrib4s)(GLuint index, GLshort x, GLshort y, GLshort z, GLshort w);
typedef void  (*PFN_glCopyImageSubData)(GLuint srcName, GLenum srcTarget, GLint srcLevel, GLint srcX, GLint srcY, GLint srcZ, GLuint dstName, GLenum dstTarget, GLint dstLevel, GLint dstX, GLint dstY, GLint dstZ, GLsizei srcWidth, GLsizei srcHeight, GLsizei srcDepth);
typedef void  (*PFN_glBindSampler)(GLuint unit, GLuint sampler);
typedef void  (*PFN_glUniformMatrix2x3dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef GLboolean (*PFN_glUnmapBuffer)(GLenum target);
typedef void  (*PFN_glAttachShader)(GLuint program, GLuint shader);
typedef void  (*PFN_glProgramUniform4ui)(GLuint program, GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void  (*PFN_glGetQueryObjectiv)(GLuint id, GLenum pname, GLint * params);
typedef void  (*PFN_glUniform4fv)(GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glPointParameteri)(GLenum pname, GLint param);
typedef void  (*PFN_glGetShaderSource)(GLuint shader, GLsizei bufSize, GLsizei * length, GLchar * source);
typedef void  (*PFN_glGetNamedBufferPointerv)(GLuint buffer, GLenum pname, void ** params);
typedef void  (*PFN_glCreateTransformFeedbacks)(GLsizei n, GLuint * ids);
typedef void  (*PFN_glFramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef void  (*PFN_glBindSamplers)(GLuint first, GLsizei count, const GLuint * samplers);
typedef void  (*PFN_glNamedFramebufferTextureLayer)(GLuint framebuffer, GLenum attachment, GLuint texture, GLint level, GLint layer);
typedef void  (*PFN_glTextureParameterfv)(GLuint texture, GLenum pname, const GLfloat * param);
typedef void  (*PFN_glReadBuffer)(GLenum src);
typedef void  (*PFN_glNamedFramebufferReadBuffer)(GLuint framebuffer, GLenum src);
typedef void  (*PFN_glVertexArrayAttribLFormat)(GLuint vaobj, GLuint attribindex, GLint size, GLenum type, GLuint relativeoffset);
typedef void  (*PFN_glBlendFuncSeparate)(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
typedef void  (*PFN_glCreateBuffers)(GLsizei n, GLuint * buffers);
typedef void  (*PFN_glVertexAttrib2fv)(GLuint index, const GLfloat * v);
typedef void  (*PFN_glClearNamedBufferData)(GLuint buffer, GLenum internalformat, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glGetTextureSubImage)(GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glClearBufferSubData)(GLenum target, GLenum internalformat, GLintptr offset, GLsizeiptr size, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glUniformMatrix2x3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef GLboolean (*PFN_glIsSampler)(GLuint sampler);
typedef void  (*PFN_glCreateVertexArrays)(GLsizei n, GLuint * arrays);
typedef void  (*PFN_glBeginConditionalRender)(GLuint id, GLenum mode);
typedef void  (*PFN_glDeleteRenderbuffers)(GLsizei n, const GLuint * renderbuffers);
typedef void  (*PFN_glSamplerParameterf)(GLuint sampler, GLenum pname, GLfloat param);
typedef void  (*PFN_glProgramUniformMatrix3x4dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glGetProgramPipelineInfoLog)(GLuint pipeline, GLsizei bufSize, GLsizei * length, GLchar * infoLog);
typedef void  (*PFN_glNamedFramebufferRenderbuffer)(GLuint framebuffer, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
typedef void  (*PFN_glGetnColorTable)(GLenum target, GLenum format, GLenum type, GLsizei bufSize, void * table);
typedef void  (*PFN_glFrontFace)(GLenum mode);
typedef GLboolean (*PFN_glIsShader)(GLuint shader);
typedef void  (*PFN_glVertexAttribI4iv)(GLuint index, const GLint * v);
typedef void  (*PFN_glCompileShader)(GLuint shader);
typedef void  (*PFN_glGetInternalformati64v)(GLenum target, GLenum internalformat, GLenum pname, GLsizei count, GLint64 * params);
typedef void  (*PFN_glVertexAttribL3dv)(GLuint index, const GLdouble * v);
typedef void  (*PFN_glCullFace)(GLenum mode);
typedef void  (*PFN_glPointParameteriv)(GLenum pname, const GLint * params);
typedef GLboolean (*PFN_glUnmapNamedBuffer)(GLuint buffer);
typedef void  (*PFN_glVertexAttribLPointer)(GLuint index, GLint size, GLenum type, GLsizei stride, const void * pointer);
typedef void  (*PFN_glUniform4i)(GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
typedef void  (*PFN_glBlitFramebuffer)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
typedef void  (*PFN_glProgramUniform4fv)(GLuint program, GLint location, GLsizei count, const GLfloat * value);
typedef void  (*PFN_glGetNamedBufferSubData)(GLuint buffer, GLintptr offset, GLsizeiptr size, void * data);
typedef void  (*PFN_glCreateFramebuffers)(GLsizei n, GLuint * framebuffers);
typedef void  (*PFN_glTextureStorage3D)(GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth);
typedef void  (*PFN_glSamplerParameterfv)(GLuint sampler, GLenum pname, const GLfloat * param);
typedef void  (*PFN_glCopyTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border);
typedef void  (*PFN_glGetTextureLevelParameteriv)(GLuint texture, GLint level, GLenum pname, GLint * params);
typedef void  (*PFN_glGetShaderiv)(GLuint shader, GLenum pname, GLint * params);
typedef void  (*PFN_glReadnPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLsizei bufSize, void * data);
typedef void  (*PFN_glGetFloatv)(GLenum pname, GLfloat * data);
typedef void  (*PFN_glGetTexParameterIuiv)(GLenum target, GLenum pname, GLuint * params);
typedef void  (*PFN_glTextureParameteri)(GLuint texture, GLenum pname, GLint param);
typedef void  (*PFN_glCompressedTexImage1D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLint border, GLsizei imageSize, const void * data);
typedef void  (*PFN_glClearBufferfi)(GLenum buffer, GLint drawbuffer, GLfloat depth, GLint stencil);
typedef GLboolean (*PFN_glIsSync)(GLsync sync);
typedef void  (*PFN_glGetFramebufferParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glBufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void * data);
typedef void  (*PFN_glValidateProgram)(GLuint program);
typedef void  (*PFN_glVertexAttrib1s)(GLuint index, GLshort x);
typedef void  (*PFN_glProgramUniformMatrix2dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void * pixels);
typedef void  (*PFN_glVertexAttribI4sv)(GLuint index, const GLshort * v);
typedef void  (*PFN_glGetInternalformativ)(GLenum target, GLenum internalformat, GLenum pname, GLsizei count, GLint * params);
typedef void  (*PFN_glBindTexture)(GLenum target, GLuint texture);
typedef void  (*PFN_glUniform4uiv)(GLint location, GLsizei count, const GLuint * value);
typedef void  (*PFN_glSamplerParameteri)(GLuint sampler, GLenum pname, GLint param);
typedef void  (*PFN_glGetQueryObjectui64v)(GLuint id, GLenum pname, GLuint64 * params);
typedef void  (*PFN_glPauseTransformFeedback)();
typedef void  (*PFN_glUniformMatrix2x4dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glClearNamedBufferSubData)(GLuint buffer, GLenum internalformat, GLintptr offset, GLsizeiptr size, GLenum format, GLenum type, const void * data);
typedef void  (*PFN_glVertexArrayBindingDivisor)(GLuint vaobj, GLuint bindingindex, GLuint divisor);
typedef void  (*PFN_glDeleteSamplers)(GLsizei count, const GLuint * samplers);
typedef void  (*PFN_glValidateProgramPipeline)(GLuint pipeline);
typedef GLboolean (*PFN_glIsTexture)(GLuint texture);
typedef GLint (*PFN_glGetFragDataIndex)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetProgramPipelineiv)(GLuint pipeline, GLenum pname, GLint * params);
typedef void  (*PFN_glNamedBufferStorage)(GLuint buffer, GLsizeiptr size, const void * data, GLbitfield flags);
typedef void  (*PFN_glClearBufferfv)(GLenum buffer, GLint drawbuffer, const GLfloat * value);
typedef void  (*PFN_glGetnCompressedTexImage)(GLenum target, GLint lod, GLsizei bufSize, void * pixels);
typedef void  (*PFN_glBindBufferRange)(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void  (*PFN_glSamplerParameteriv)(GLuint sampler, GLenum pname, const GLint * param);
typedef void  (*PFN_glTexCoordP1ui)(GLenum type, GLuint coords);
typedef GLuint (*PFN_glCreateProgram)();
typedef void  (*PFN_glVertexAttrib4sv)(GLuint index, const GLshort * v);
typedef void  (*PFN_glProgramUniformMatrix3x4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glProgramUniform4i)(GLuint program, GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
typedef void  (*PFN_glVertexAttribI4ubv)(GLuint index, const GLubyte * v);
typedef void  (*PFN_glUniformMatrix2x4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glVertexAttribP1ui)(GLuint index, GLenum type, GLboolean normalized, GLuint value);
typedef void  (*PFN_glBindTextureUnit)(GLuint unit, GLuint texture);
typedef void  (*PFN_glTexImage3DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLboolean fixedsamplelocations);
typedef void  (*PFN_glTextureParameteriv)(GLuint texture, GLenum pname, const GLint * param);
typedef void  (*PFN_glDebugMessageCallback)(GLDEBUGPROC callback, const void * userParam);
typedef void  (*PFN_glStencilFunc)(GLenum func, GLint ref, GLuint mask);
typedef void  (*PFN_glClearBufferiv)(GLenum buffer, GLint drawbuffer, const GLint * value);
typedef void  (*PFN_glGetTransformFeedbackVarying)(GLuint program, GLuint index, GLsizei bufSize, GLsizei * length, GLsizei * size, GLenum * type, GLchar * name);
typedef void  (*PFN_glTexCoordP1uiv)(GLenum type, const GLuint * coords);
typedef void  (*PFN_glTextureView)(GLuint texture, GLenum target, GLuint origtexture, GLenum internalformat, GLuint minlevel, GLuint numlevels, GLuint minlayer, GLuint numlayers);
typedef void  (*PFN_glVertexAttrib2s)(GLuint index, GLshort x, GLshort y);
typedef void  (*PFN_glUniformBlockBinding)(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding);
typedef void  (*PFN_glDeleteShader)(GLuint shader);
typedef void  (*PFN_glVertexBindingDivisor)(GLuint bindingindex, GLuint divisor);
typedef void  (*PFN_glGetTextureParameterIiv)(GLuint texture, GLenum pname, GLint * params);
typedef void  (*PFN_glCreateProgramPipelines)(GLsizei n, GLuint * pipelines);
typedef void  (*PFN_glBeginQuery)(GLenum target, GLuint id);
typedef void  (*PFN_glVertexAttrib1sv)(GLuint index, const GLshort * v);
typedef GLenum (*PFN_glGetGraphicsResetStatus)();
typedef void  (*PFN_glCopyTextureSubImage1D)(GLuint texture, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width);
typedef GLint (*PFN_glGetFragDataLocation)(GLuint program, const GLchar * name);
typedef void  (*PFN_glGetQueryObjectuiv)(GLuint id, GLenum pname, GLuint * params);
typedef void  (*PFN_glTexCoordP2ui)(GLenum type, GLuint coords);
typedef void  (*PFN_glTextureStorage3DMultisample)(GLuint texture, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLboolean fixedsamplelocations);
typedef void  (*PFN_glProgramUniformMatrix2fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glUseProgram)(GLuint program);
typedef GLuint (*PFN_glGetProgramResourceIndex)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void  (*PFN_glVertexAttribP1uiv)(GLuint index, GLenum type, GLboolean normalized, const GLuint * value);
typedef void  (*PFN_glStencilFuncSeparate)(GLenum face, GLenum func, GLint ref, GLuint mask);
typedef void  (*PFN_glVertexAttribI4ui)(GLuint index, GLuint x, GLuint y, GLuint z, GLuint w);
typedef void  (*PFN_glClearBufferuiv)(GLenum buffer, GLint drawbuffer, const GLuint * value);
typedef void  (*PFN_glGetNamedFramebufferAttachmentParameteriv)(GLuint framebuffer, GLenum attachment, GLenum pname, GLint * params);
typedef void  (*PFN_glPointSize)(GLfloat size);
typedef void  (*PFN_glCreateQueries)(GLenum target, GLsizei n, GLuint * ids);
typedef void  (*PFN_glViewport)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef void  (*PFN_glTexCoordP2uiv)(GLenum type, const GLuint * coords);
typedef GLboolean (*PFN_glIsTransformFeedback)(GLuint id);
typedef void  (*PFN_glBindTextures)(GLuint first, GLsizei count, const GLuint * textures);
typedef void  (*PFN_glDeleteSync)(GLsync sync);
typedef void  (*PFN_glNamedFramebufferTexture)(GLuint framebuffer, GLenum attachment, GLuint texture, GLint level);
typedef void  (*PFN_glGetnConvolutionFilter)(GLenum target, GLenum format, GLenum type, GLsizei bufSize, void * image);
typedef void  (*PFN_glTextureSubImage1D)(GLuint texture, GLint level, GLint xoffset, GLsizei width, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glShaderBinary)(GLsizei count, const GLuint * shaders, GLenum binaryFormat, const void * binary, GLsizei length);
typedef void  (*PFN_glGetTexParameterfv)(GLenum target, GLenum pname, GLfloat * params);
typedef void  (*PFN_glCompressedTexImage2D)(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void * data);
typedef void  (*PFN_glCopyTexSubImage1D)(GLenum target, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width);
typedef void  (*PFN_glUseProgramStages)(GLuint pipeline, GLbitfield stages, GLuint program);
typedef void  (*PFN_glVertexAttribL4d)(GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w);
typedef GLint (*PFN_glGetProgramResourceLocation)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void  (*PFN_glClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef GLenum (*PFN_glCheckFramebufferStatus)(GLenum target);
typedef void  (*PFN_glTexImage1D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLint border, GLenum format, GLenum type, const void * pixels);
typedef void  (*PFN_glVertexAttribP2ui)(GLuint index, GLenum type, GLboolean normalized, GLuint value);
typedef void  (*PFN_glTexCoordP3ui)(GLenum type, GLuint coords);
typedef GLubyte * (*PFN_glGetString)(GLenum name);
typedef void  (*PFN_glUniformMatrix3dv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glGetInteger64i_v)(GLenum target, GLuint index, GLint64 * data);
typedef void * (*PFN_glMapNamedBuffer)(GLuint buffer, GLenum access);
typedef void  (*PFN_glCreateRenderbuffers)(GLsizei n, GLuint * renderbuffers);
typedef void  (*PFN_glBindTransformFeedback)(GLenum target, GLuint id);
typedef void  (*PFN_glClearNamedFramebufferfi)(GLuint framebuffer, GLenum buffer, GLint drawbuffer, GLfloat depth, GLint stencil);
typedef void  (*PFN_glBlendFuncSeparatei)(GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha);
typedef void  (*PFN_glGetTextureParameterIuiv)(GLuint texture, GLenum pname, GLuint * params);
typedef void  (*PFN_glDeleteTextures)(GLsizei n, const GLuint * textures);
typedef void  (*PFN_glProgramUniformMatrix4dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glBeginQueryIndexed)(GLenum target, GLuint index, GLuint id);
typedef void  (*PFN_glViewportArrayv)(GLuint first, GLsizei count, const GLfloat * v);
typedef void  (*PFN_glVertexArrayElementBuffer)(GLuint vaobj, GLuint buffer);
typedef void  (*PFN_glGetTexParameteriv)(GLenum target, GLenum pname, GLint * params);
typedef GLubyte * (*PFN_glGetStringi)(GLenum name, GLuint index);
typedef void  (*PFN_glTexCoordP3uiv)(GLenum type, const GLuint * coords);
typedef void  (*PFN_glDebugMessageControl)(GLenum source, GLenum type, GLenum severity, GLsizei count, const GLuint * ids, GLboolean enabled);
typedef void  (*PFN_glVertexAttrib2d)(GLuint index, GLdouble x, GLdouble y);
typedef void  (*PFN_glCreateSamplers)(GLsizei n, GLuint * samplers);
typedef GLint (*PFN_glGetProgramResourceLocationIndex)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void  (*PFN_glGetInteger64v)(GLenum pname, GLint64 * data);
typedef void * (*PFN_glMapBuffer)(GLenum target, GLenum access);
typedef void  (*PFN_glVertexAttribP2uiv)(GLuint index, GLenum type, GLboolean normalized, const GLuint * value);
typedef void  (*PFN_glUniformMatrix3fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat * value);
typedef void  (*PFN_glStencilMask)(GLuint mask);
typedef void  (*PFN_glVertexAttrib2sv)(GLuint index, const GLshort * v);
typedef void  (*PFN_glVertexAttrib4ubv)(GLuint index, const GLubyte * v);
typedef GLboolean (*PFN_glIsVertexArray)(GLuint array);
typedef void  (*PFN_glGetCompressedTexImage)(GLenum target, GLint level, void * img);
typedef void  (*PFN_glBeginTransformFeedback)(GLenum primitiveMode);
typedef void  (*PFN_glTexCoordP4ui)(GLenum type, GLuint coords);
typedef void  (*PFN_glNamedRenderbufferStorage)(GLuint renderbuffer, GLenum internalformat, GLsizei width, GLsizei height);
typedef GLuint (*PFN_glGetDebugMessageLog)(GLuint count, GLsizei bufSize, GLenum * sources, GLenum * types, GLuint * ids, GLenum * severities, GLsizei * lengths, GLchar * messageLog);
typedef void  (*PFN_glGetNamedFramebufferParameteriv)(GLuint framebuffer, GLenum pname, GLint * param);
typedef GLuint (*PFN_glGetSubroutineIndex)(GLuint program, GLenum shadertype, const GLchar * name);
typedef void  (*PFN_glBindBuffersBase)(GLenum target, GLuint first, GLsizei count, const GLuint * buffers);
typedef void * (*PFN_glMapNamedBufferRange)(GLuint buffer, GLintptr offset, GLsizeiptr length, GLbitfield access);
typedef void  (*PFN_glGetQueryiv)(GLenum target, GLenum pname, GLint * params);
typedef void  (*PFN_glVertexP2ui)(GLenum type, GLuint value);
typedef void  (*PFN_glClearNamedFramebufferfv)(GLuint framebuffer, GLenum buffer, GLint drawbuffer, const GLfloat * value);
typedef void  (*PFN_glTextureStorage1D)(GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width);
typedef void  (*PFN_glBindVertexArray)(GLuint array);
typedef void  (*PFN_glProgramUniformMatrix2x3dv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLdouble * value);
typedef void  (*PFN_glNamedBufferSubData)(GLuint buffer, GLintptr offset, GLsizeiptr size, const void * data);

extern PFN_glScissor __dbc_gl_glScissor;
extern PFN_glEndConditionalRender __dbc_gl_glEndConditionalRender;
extern PFN_glVertexAttribI4uiv __dbc_gl_glVertexAttribI4uiv;
extern PFN_glDeleteTransformFeedbacks __dbc_gl_glDeleteTransformFeedbacks;
extern PFN_glGetVertexArrayIndexed64iv __dbc_gl_glGetVertexArrayIndexed64iv;
extern PFN_glIsEnabled __dbc_gl_glIsEnabled;
extern PFN_glDrawRangeElements __dbc_gl_glDrawRangeElements;
extern PFN_glProgramUniform3d __dbc_gl_glProgramUniform3d;
extern PFN_glTextureBarrier __dbc_gl_glTextureBarrier;
extern PFN_glVertexAttrib4Nuiv __dbc_gl_glVertexAttrib4Nuiv;
extern PFN_glTexParameterIuiv __dbc_gl_glTexParameterIuiv;
extern PFN_glTexCoordP4uiv __dbc_gl_glTexCoordP4uiv;
extern PFN_glMultiTexCoordP1ui __dbc_gl_glMultiTexCoordP1ui;
extern PFN_glGetnHistogram __dbc_gl_glGetnHistogram;
extern PFN_glDrawElementsBaseVertex __dbc_gl_glDrawElementsBaseVertex;
extern PFN_glUniform2iv __dbc_gl_glUniform2iv;
extern PFN_glGetActiveAtomicCounterBufferiv __dbc_gl_glGetActiveAtomicCounterBufferiv;
extern PFN_glGetObjectLabel __dbc_gl_glGetObjectLabel;
extern PFN_glDepthRangef __dbc_gl_glDepthRangef;
extern PFN_glUniform3i __dbc_gl_glUniform3i;
extern PFN_glStencilMaskSeparate __dbc_gl_glStencilMaskSeparate;
extern PFN_glTextureBuffer __dbc_gl_glTextureBuffer;
extern PFN_glStencilOp __dbc_gl_glStencilOp;
extern PFN_glProgramUniform1uiv __dbc_gl_glProgramUniform1uiv;
extern PFN_glPolygonMode __dbc_gl_glPolygonMode;
extern PFN_glVertexAttrib3s __dbc_gl_glVertexAttrib3s;
extern PFN_glBindBuffersRange __dbc_gl_glBindBuffersRange;
extern PFN_glMultiDrawArrays __dbc_gl_glMultiDrawArrays;
extern PFN_glClearNamedFramebufferiv __dbc_gl_glClearNamedFramebufferiv;
extern PFN_glMultiTexCoordP1uiv __dbc_gl_glMultiTexCoordP1uiv;
extern PFN_glTexStorage2DMultisample __dbc_gl_glTexStorage2DMultisample;
extern PFN_glGetActiveUniformName __dbc_gl_glGetActiveUniformName;
extern PFN_glGetProgramResourceName __dbc_gl_glGetProgramResourceName;
extern PFN_glGetTransformFeedbacki64_v __dbc_gl_glGetTransformFeedbacki64_v;
extern PFN_glScissorArrayv __dbc_gl_glScissorArrayv;
extern PFN_glGetVertexArrayIndexediv __dbc_gl_glGetVertexArrayIndexediv;
extern PFN_glGetnPixelMapusv __dbc_gl_glGetnPixelMapusv;
extern PFN_glCopyTexSubImage2D __dbc_gl_glCopyTexSubImage2D;
extern PFN_glFramebufferTexture3D __dbc_gl_glFramebufferTexture3D;
extern PFN_glVertexAttribI1ui __dbc_gl_glVertexAttribI1ui;
extern PFN_glProgramUniformMatrix4fv __dbc_gl_glProgramUniformMatrix4fv;
extern PFN_glBindVertexBuffer __dbc_gl_glBindVertexBuffer;
extern PFN_glColorMask __dbc_gl_glColorMask;
extern PFN_glVertexAttribI4usv __dbc_gl_glVertexAttribI4usv;
extern PFN_glGenRenderbuffers __dbc_gl_glGenRenderbuffers;
extern PFN_glProgramUniform1i __dbc_gl_glProgramUniform1i;
extern PFN_glViewportIndexedf __dbc_gl_glViewportIndexedf;
extern PFN_glStencilOpSeparate __dbc_gl_glStencilOpSeparate;
extern PFN_glGetActiveAttrib __dbc_gl_glGetActiveAttrib;
extern PFN_glVertexAttrib4Nusv __dbc_gl_glVertexAttrib4Nusv;
extern PFN_glIsEnabledi __dbc_gl_glIsEnabledi;
extern PFN_glDrawRangeElementsBaseVertex __dbc_gl_glDrawRangeElementsBaseVertex;
extern PFN_glVertexAttrib4uiv __dbc_gl_glVertexAttrib4uiv;
extern PFN_glDeleteVertexArrays __dbc_gl_glDeleteVertexArrays;
extern PFN_glUniformMatrix3x2dv __dbc_gl_glUniformMatrix3x2dv;
extern PFN_glVertexAttrib3d __dbc_gl_glVertexAttrib3d;
extern PFN_glGenBuffers __dbc_gl_glGenBuffers;
extern PFN_glMultiTexCoordP2ui __dbc_gl_glMultiTexCoordP2ui;
extern PFN_glUniform1d __dbc_gl_glUniform1d;
extern PFN_glPolygonOffset __dbc_gl_glPolygonOffset;
extern PFN_glCompressedTexImage3D __dbc_gl_glCompressedTexImage3D;
extern PFN_glUniform2ui __dbc_gl_glUniform2ui;
extern PFN_glClearNamedFramebufferuiv __dbc_gl_glClearNamedFramebufferuiv;
extern PFN_glDrawBuffer __dbc_gl_glDrawBuffer;
extern PFN_glBindFragDataLocation __dbc_gl_glBindFragDataLocation;
extern PFN_glGetTransformFeedbacki_v __dbc_gl_glGetTransformFeedbacki_v;
extern PFN_glBindVertexBuffers __dbc_gl_glBindVertexBuffers;
extern PFN_glGetActiveUniformsiv __dbc_gl_glGetActiveUniformsiv;
extern PFN_glTextureBufferRange __dbc_gl_glTextureBufferRange;
extern PFN_glGetRenderbufferParameteriv __dbc_gl_glGetRenderbufferParameteriv;
extern PFN_glProgramUniform3iv __dbc_gl_glProgramUniform3iv;
extern PFN_glEndQuery __dbc_gl_glEndQuery;
extern PFN_glUniform1uiv __dbc_gl_glUniform1uiv;
extern PFN_glProgramUniformMatrix2x3fv __dbc_gl_glProgramUniformMatrix2x3fv;
extern PFN_glTexStorage3D __dbc_gl_glTexStorage3D;
extern PFN_glDrawBuffers __dbc_gl_glDrawBuffers;
extern PFN_glGetVertexAttribPointerv __dbc_gl_glGetVertexAttribPointerv;
extern PFN_glUniformMatrix3x2fv __dbc_gl_glUniformMatrix3x2fv;
extern PFN_glMultiTexCoordP2uiv __dbc_gl_glMultiTexCoordP2uiv;
extern PFN_glCompressedTexSubImage3D __dbc_gl_glCompressedTexSubImage3D;
extern PFN_glVertexAttribI1uiv __dbc_gl_glVertexAttribI1uiv;
extern PFN_glProgramUniform2d __dbc_gl_glProgramUniform2d;
extern PFN_glVertexAttribIFormat __dbc_gl_glVertexAttribIFormat;
extern PFN_glCompressedTextureSubImage1D __dbc_gl_glCompressedTextureSubImage1D;
extern PFN_glVertexAttrib4bv __dbc_gl_glVertexAttrib4bv;
extern PFN_glGetnPolygonStipple __dbc_gl_glGetnPolygonStipple;
extern PFN_glTexParameterf __dbc_gl_glTexParameterf;
extern PFN_glTexSubImage3D __dbc_gl_glTexSubImage3D;
extern PFN_glVertexAttrib4usv __dbc_gl_glVertexAttrib4usv;
extern PFN_glMultiDrawArraysIndirect __dbc_gl_glMultiDrawArraysIndirect;
extern PFN_glGetnMapdv __dbc_gl_glGetnMapdv;
extern PFN_glInvalidateBufferSubData __dbc_gl_glInvalidateBufferSubData;
extern PFN_glProvokingVertex __dbc_gl_glProvokingVertex;
extern PFN_glGetTransformFeedbackiv __dbc_gl_glGetTransformFeedbackiv;
extern PFN_glEnable __dbc_gl_glEnable;
extern PFN_glUniform1f __dbc_gl_glUniform1f;
extern PFN_glGenSamplers __dbc_gl_glGenSamplers;
extern PFN_glProgramUniform2iv __dbc_gl_glProgramUniform2iv;
extern PFN_glMultiTexCoordP3ui __dbc_gl_glMultiTexCoordP3ui;
extern PFN_glDrawTransformFeedback __dbc_gl_glDrawTransformFeedback;
extern PFN_glGetnUniformiv __dbc_gl_glGetnUniformiv;
extern PFN_glDetachShader __dbc_gl_glDetachShader;
extern PFN_glTexParameterfv __dbc_gl_glTexParameterfv;
extern PFN_glBlendColor __dbc_gl_glBlendColor;
extern PFN_glColorMaski __dbc_gl_glColorMaski;
extern PFN_glResumeTransformFeedback __dbc_gl_glResumeTransformFeedback;
extern PFN_glEndQueryIndexed __dbc_gl_glEndQueryIndexed;
extern PFN_glActiveShaderProgram __dbc_gl_glActiveShaderProgram;
extern PFN_glInvalidateFramebuffer __dbc_gl_glInvalidateFramebuffer;
extern PFN_glDeleteBuffers __dbc_gl_glDeleteBuffers;
extern PFN_glBindFragDataLocationIndexed __dbc_gl_glBindFragDataLocationIndexed;
extern PFN_glClearStencil __dbc_gl_glClearStencil;
extern PFN_glVertexAttribI2i __dbc_gl_glVertexAttribI2i;
extern PFN_glProgramUniformMatrix4x2dv __dbc_gl_glProgramUniformMatrix4x2dv;
extern PFN_glVertexAttrib3sv __dbc_gl_glVertexAttrib3sv;
extern PFN_glVertexAttrib4d __dbc_gl_glVertexAttrib4d;
extern PFN_glGetnSeparableFilter __dbc_gl_glGetnSeparableFilter;
extern PFN_glFenceSync __dbc_gl_glFenceSync;
extern PFN_glDrawElementsIndirect __dbc_gl_glDrawElementsIndirect;
extern PFN_glUniform2d __dbc_gl_glUniform2d;
extern PFN_glInvalidateBufferData __dbc_gl_glInvalidateBufferData;
extern PFN_glMultiTexCoordP3uiv __dbc_gl_glMultiTexCoordP3uiv;
extern PFN_glMultiDrawElementsIndirect __dbc_gl_glMultiDrawElementsIndirect;
extern PFN_glTransformFeedbackBufferBase __dbc_gl_glTransformFeedbackBufferBase;
extern PFN_glGetProgramResourceiv __dbc_gl_glGetProgramResourceiv;
extern PFN_glClearTexImage __dbc_gl_glClearTexImage;
extern PFN_glProgramUniform3ui __dbc_gl_glProgramUniform3ui;
extern PFN_glTexParameteri __dbc_gl_glTexParameteri;
extern PFN_glProgramUniform3f __dbc_gl_glProgramUniform3f;
extern PFN_glUniform1fv __dbc_gl_glUniform1fv;
extern PFN_glVertexAttribIPointer __dbc_gl_glVertexAttribIPointer;
extern PFN_glUniformMatrix3x4dv __dbc_gl_glUniformMatrix3x4dv;
extern PFN_glProgramUniform2dv __dbc_gl_glProgramUniform2dv;
extern PFN_glInvalidateNamedFramebufferData __dbc_gl_glInvalidateNamedFramebufferData;
extern PFN_glGenFramebuffers __dbc_gl_glGenFramebuffers;
extern PFN_glGetActiveSubroutineName __dbc_gl_glGetActiveSubroutineName;
extern PFN_glDrawTransformFeedbackInstanced __dbc_gl_glDrawTransformFeedbackInstanced;
extern PFN_glDispatchComputeIndirect __dbc_gl_glDispatchComputeIndirect;
extern PFN_glEndTransformFeedback __dbc_gl_glEndTransformFeedback;
extern PFN_glDrawElementsInstanced __dbc_gl_glDrawElementsInstanced;
extern PFN_glGetProgramBinary __dbc_gl_glGetProgramBinary;
extern PFN_glGetnMapfv __dbc_gl_glGetnMapfv;
extern PFN_glVertexAttrib3dv __dbc_gl_glVertexAttrib3dv;
extern PFN_glUniform2dv __dbc_gl_glUniform2dv;
extern PFN_glCopyTexSubImage3D __dbc_gl_glCopyTexSubImage3D;
extern PFN_glMultiTexCoordP4ui __dbc_gl_glMultiTexCoordP4ui;
extern PFN_glDisable __dbc_gl_glDisable;
extern PFN_glMemoryBarrier __dbc_gl_glMemoryBarrier;
extern PFN_glTransformFeedbackBufferRange __dbc_gl_glTransformFeedbackBufferRange;
extern PFN_glGetUniformBlockIndex __dbc_gl_glGetUniformBlockIndex;
extern PFN_glProgramUniformMatrix2x4dv __dbc_gl_glProgramUniformMatrix2x4dv;
extern PFN_glViewportIndexedfv __dbc_gl_glViewportIndexedfv;
extern PFN_glDrawArrays __dbc_gl_glDrawArrays;
extern PFN_glDepthFunc __dbc_gl_glDepthFunc;
extern PFN_glIsFramebuffer __dbc_gl_glIsFramebuffer;
extern PFN_glTexStorage3DMultisample __dbc_gl_glTexStorage3DMultisample;
extern PFN_glPushDebugGroup __dbc_gl_glPushDebugGroup;
extern PFN_glTexParameteriv __dbc_gl_glTexParameteriv;
extern PFN_glGetVertexAttribdv __dbc_gl_glGetVertexAttribdv;
extern PFN_glProgramUniform2ui __dbc_gl_glProgramUniform2ui;
extern PFN_glMemoryBarrierByRegion __dbc_gl_glMemoryBarrierByRegion;
extern PFN_glGetSamplerParameterIiv __dbc_gl_glGetSamplerParameterIiv;
extern PFN_glActiveTexture __dbc_gl_glActiveTexture;
extern PFN_glScissorIndexed __dbc_gl_glScissorIndexed;
extern PFN_glInvalidateNamedFramebufferSubData __dbc_gl_glInvalidateNamedFramebufferSubData;
extern PFN_glCopyTextureSubImage2D __dbc_gl_glCopyTextureSubImage2D;
extern PFN_glGenTextures __dbc_gl_glGenTextures;
extern PFN_glUniformMatrix3x4fv __dbc_gl_glUniformMatrix3x4fv;
extern PFN_glFramebufferParameteri __dbc_gl_glFramebufferParameteri;
extern PFN_glUniform2f __dbc_gl_glUniform2f;
extern PFN_glVertexAttribI2iv __dbc_gl_glVertexAttribI2iv;
extern PFN_glVertexAttribBinding __dbc_gl_glVertexAttribBinding;
extern PFN_glDepthMask __dbc_gl_glDepthMask;
extern PFN_glMultiTexCoordP4uiv __dbc_gl_glMultiTexCoordP4uiv;
extern PFN_glGetVertexArrayiv __dbc_gl_glGetVertexArrayiv;
extern PFN_glCompressedTextureSubImage2D __dbc_gl_glCompressedTextureSubImage2D;
extern PFN_glUniform3iv __dbc_gl_glUniform3iv;
extern PFN_glVertexAttrib4Nbv __dbc_gl_glVertexAttrib4Nbv;
extern PFN_glGetActiveSubroutineUniformName __dbc_gl_glGetActiveSubroutineUniformName;
extern PFN_glGetProgramStageiv __dbc_gl_glGetProgramStageiv;
extern PFN_glDepthRange __dbc_gl_glDepthRange;
extern PFN_glUniform1i __dbc_gl_glUniform1i;
extern PFN_glVertexAttribDivisor __dbc_gl_glVertexAttribDivisor;
extern PFN_glProgramUniformMatrix4x2fv __dbc_gl_glProgramUniformMatrix4x2fv;
extern PFN_glBindFramebuffer __dbc_gl_glBindFramebuffer;
extern PFN_glGetUniformIndices __dbc_gl_glGetUniformIndices;
extern PFN_glFinish __dbc_gl_glFinish;
extern PFN_glProgramUniform1iv __dbc_gl_glProgramUniform1iv;
extern PFN_glProgramUniform2f __dbc_gl_glProgramUniform2f;
extern PFN_glClearTexSubImage __dbc_gl_glClearTexSubImage;
extern PFN_glGetObjectPtrLabel __dbc_gl_glGetObjectPtrLabel;
extern PFN_glUniform2uiv __dbc_gl_glUniform2uiv;
extern PFN_glGetnMapiv __dbc_gl_glGetnMapiv;
extern PFN_glBlendEquation __dbc_gl_glBlendEquation;
extern PFN_glVertexAttribI2ui __dbc_gl_glVertexAttribI2ui;
extern PFN_glDrawArraysIndirect __dbc_gl_glDrawArraysIndirect;
extern PFN_glGenTransformFeedbacks __dbc_gl_glGenTransformFeedbacks;
extern PFN_glProgramUniform3fv __dbc_gl_glProgramUniform3fv;
extern PFN_glVertexAttribL1d __dbc_gl_glVertexAttribL1d;
extern PFN_glVertexAttrib3f __dbc_gl_glVertexAttrib3f;
extern PFN_glEnableVertexArrayAttrib __dbc_gl_glEnableVertexArrayAttrib;
extern PFN_glMinSampleShading __dbc_gl_glMinSampleShading;
extern PFN_glInvalidateSubFramebuffer __dbc_gl_glInvalidateSubFramebuffer;
extern PFN_glGetnTexImage __dbc_gl_glGetnTexImage;
extern PFN_glLineWidth __dbc_gl_glLineWidth;
extern PFN_glPopDebugGroup __dbc_gl_glPopDebugGroup;
extern PFN_glDrawTransformFeedbackStream __dbc_gl_glDrawTransformFeedbackStream;
extern PFN_glUniform2fv __dbc_gl_glUniform2fv;
extern PFN_glVertexAttrib4Niv __dbc_gl_glVertexAttrib4Niv;
extern PFN_glObjectLabel __dbc_gl_glObjectLabel;
extern PFN_glDeleteFramebuffers __dbc_gl_glDeleteFramebuffers;
extern PFN_glTransformFeedbackVaryings __dbc_gl_glTransformFeedbackVaryings;
extern PFN_glDrawArraysInstanced __dbc_gl_glDrawArraysInstanced;
extern PFN_glProgramUniform1d __dbc_gl_glProgramUniform1d;
extern PFN_glGetNamedRenderbufferParameteriv __dbc_gl_glGetNamedRenderbufferParameteriv;
extern PFN_glGetUniformLocation __dbc_gl_glGetUniformLocation;
extern PFN_glGetActiveSubroutineUniformiv __dbc_gl_glGetActiveSubroutineUniformiv;
extern PFN_glProgramUniformMatrix2x4fv __dbc_gl_glProgramUniformMatrix2x4fv;
extern PFN_glPrimitiveRestartIndex __dbc_gl_glPrimitiveRestartIndex;
extern PFN_glUniform3ui __dbc_gl_glUniform3ui;
extern PFN_glUniformMatrix4dv __dbc_gl_glUniformMatrix4dv;
extern PFN_glGetAttachedShaders __dbc_gl_glGetAttachedShaders;
extern PFN_glFramebufferRenderbuffer __dbc_gl_glFramebufferRenderbuffer;
extern PFN_glVertexAttrib4dv __dbc_gl_glVertexAttrib4dv;
extern PFN_glVertexArrayVertexBuffer __dbc_gl_glVertexArrayVertexBuffer;
extern PFN_glDispatchCompute __dbc_gl_glDispatchCompute;
extern PFN_glBlitNamedFramebuffer __dbc_gl_glBlitNamedFramebuffer;
extern PFN_glGetVertexAttribfv __dbc_gl_glGetVertexAttribfv;
extern PFN_glColorP3ui __dbc_gl_glColorP3ui;
extern PFN_glDrawTransformFeedbackStreamInstanced __dbc_gl_glDrawTransformFeedbackStreamInstanced;
extern PFN_glCompressedTexSubImage1D __dbc_gl_glCompressedTexSubImage1D;
extern PFN_glVertexAttribL1dv __dbc_gl_glVertexAttribL1dv;
extern PFN_glGenVertexArrays __dbc_gl_glGenVertexArrays;
extern PFN_glGetSamplerParameterIuiv __dbc_gl_glGetSamplerParameterIuiv;
extern PFN_glGetVertexAttribIiv __dbc_gl_glGetVertexAttribIiv;
extern PFN_glBindImageTexture __dbc_gl_glBindImageTexture;
extern PFN_glSampleCoverage __dbc_gl_glSampleCoverage;
extern PFN_glLinkProgram __dbc_gl_glLinkProgram;
extern PFN_glUniform3d __dbc_gl_glUniform3d;
extern PFN_glDrawElementsInstancedBaseInstance __dbc_gl_glDrawElementsInstancedBaseInstance;
extern PFN_glGetnUniformuiv __dbc_gl_glGetnUniformuiv;
extern PFN_glLogicOp __dbc_gl_glLogicOp;
extern PFN_glNormalP3ui __dbc_gl_glNormalP3ui;
extern PFN_glSecondaryColorP3ui __dbc_gl_glSecondaryColorP3ui;
extern PFN_glGetDoublei_v __dbc_gl_glGetDoublei_v;
extern PFN_glTexSubImage1D __dbc_gl_glTexSubImage1D;
extern PFN_glVertexAttrib4Nsv __dbc_gl_glVertexAttrib4Nsv;
extern PFN_glColorP3uiv __dbc_gl_glColorP3uiv;
extern PFN_glProgramUniform1ui __dbc_gl_glProgramUniform1ui;
extern PFN_glProgramUniform2fv __dbc_gl_glProgramUniform2fv;
extern PFN_glUniformMatrix4fv __dbc_gl_glUniformMatrix4fv;
extern PFN_glVertexAttribI2uiv __dbc_gl_glVertexAttribI2uiv;
extern PFN_glQueryCounter __dbc_gl_glQueryCounter;
extern PFN_glGetAttribLocation __dbc_gl_glGetAttribLocation;
extern PFN_glGetnMinmax __dbc_gl_glGetnMinmax;
extern PFN_glGetActiveUniform __dbc_gl_glGetActiveUniform;
extern PFN_glInvalidateTexImage __dbc_gl_glInvalidateTexImage;
extern PFN_glDisableVertexArrayAttrib __dbc_gl_glDisableVertexArrayAttrib;
extern PFN_glFlush __dbc_gl_glFlush;
extern PFN_glBlendEquationSeparate __dbc_gl_glBlendEquationSeparate;
extern PFN_glUniform2i __dbc_gl_glUniform2i;
extern PFN_glProgramUniform3i __dbc_gl_glProgramUniform3i;
extern PFN_glProgramUniformMatrix4x3dv __dbc_gl_glProgramUniformMatrix4x3dv;
extern PFN_glNormalP3uiv __dbc_gl_glNormalP3uiv;
extern PFN_glSecondaryColorP3uiv __dbc_gl_glSecondaryColorP3uiv;
extern PFN_glProgramUniform1dv __dbc_gl_glProgramUniform1dv;
extern PFN_glVertexArrayVertexBuffers __dbc_gl_glVertexArrayVertexBuffers;
extern PFN_glPatchParameterfv __dbc_gl_glPatchParameterfv;
extern PFN_glScissorIndexedv __dbc_gl_glScissorIndexedv;
extern PFN_glFlushMappedBufferRange __dbc_gl_glFlushMappedBufferRange;
extern PFN_glColorP4ui __dbc_gl_glColorP4ui;
extern PFN_glDepthRangeArrayv __dbc_gl_glDepthRangeArrayv;
extern PFN_glCopyTextureSubImage3D __dbc_gl_glCopyTextureSubImage3D;
extern PFN_glObjectPtrLabel __dbc_gl_glObjectPtrLabel;
extern PFN_glUniform3dv __dbc_gl_glUniform3dv;
extern PFN_glInvalidateTexSubImage __dbc_gl_glInvalidateTexSubImage;
extern PFN_glGetProgramiv __dbc_gl_glGetProgramiv;
extern PFN_glEnableVertexAttribArray __dbc_gl_glEnableVertexAttribArray;
extern PFN_glGetUniformSubroutineuiv __dbc_gl_glGetUniformSubroutineuiv;
extern PFN_glGenProgramPipelines __dbc_gl_glGenProgramPipelines;
extern PFN_glVertexAttribFormat __dbc_gl_glVertexAttribFormat;
extern PFN_glPatchParameteri __dbc_gl_glPatchParameteri;
extern PFN_glGetnUniformdv __dbc_gl_glGetnUniformdv;
extern PFN_glVertexAttrib4Nub __dbc_gl_glVertexAttrib4Nub;
extern PFN_glColorP4uiv __dbc_gl_glColorP4uiv;
extern PFN_glVertexAttrib4f __dbc_gl_glVertexAttrib4f;
extern PFN_glVertexAttribI3i __dbc_gl_glVertexAttribI3i;
extern PFN_glTexStorage1D __dbc_gl_glTexStorage1D;
extern PFN_glGetVertexAttribIuiv __dbc_gl_glGetVertexAttribIuiv;
extern PFN_glDepthRangeIndexed __dbc_gl_glDepthRangeIndexed;
extern PFN_glGetDoublev __dbc_gl_glGetDoublev;
extern PFN_glCompressedTextureSubImage3D __dbc_gl_glCompressedTextureSubImage3D;
extern PFN_glUniform3f __dbc_gl_glUniform3f;
extern PFN_glUniform1iv __dbc_gl_glUniform1iv;
extern PFN_glProgramUniformMatrix3dv __dbc_gl_glProgramUniformMatrix3dv;
extern PFN_glVertexAttrib3fv __dbc_gl_glVertexAttrib3fv;
extern PFN_glFramebufferTextureLayer __dbc_gl_glFramebufferTextureLayer;
extern PFN_glGetUniformdv __dbc_gl_glGetUniformdv;
extern PFN_glGetProgramInfoLog __dbc_gl_glGetProgramInfoLog;
extern PFN_glEnablei __dbc_gl_glEnablei;
extern PFN_glGenerateMipmap __dbc_gl_glGenerateMipmap;
extern PFN_glProgramUniform2i __dbc_gl_glProgramUniform2i;
extern PFN_glGetVertexAttribiv __dbc_gl_glGetVertexAttribiv;
extern PFN_glUniformMatrix4x2dv __dbc_gl_glUniformMatrix4x2dv;
extern PFN_glDrawArraysInstancedBaseInstance __dbc_gl_glDrawArraysInstancedBaseInstance;
extern PFN_glProgramUniform3dv __dbc_gl_glProgramUniform3dv;
extern PFN_glGetBooleani_v __dbc_gl_glGetBooleani_v;
extern PFN_glTexParameterIiv __dbc_gl_glTexParameterIiv;
extern PFN_glGetSamplerParameterfv __dbc_gl_glGetSamplerParameterfv;
extern PFN_glProgramUniform1f __dbc_gl_glProgramUniform1f;
extern PFN_glGetUniformfv __dbc_gl_glGetUniformfv;
extern PFN_glDrawElementsInstancedBaseVertex __dbc_gl_glDrawElementsInstancedBaseVertex;
extern PFN_glDisableVertexAttribArray __dbc_gl_glDisableVertexAttribArray;
extern PFN_glProgramUniform3uiv __dbc_gl_glProgramUniform3uiv;
extern PFN_glGetnPixelMapfv __dbc_gl_glGetnPixelMapfv;
extern PFN_glProgramBinary __dbc_gl_glProgramBinary;
extern PFN_glProgramUniform2uiv __dbc_gl_glProgramUniform2uiv;
extern PFN_glProgramUniformMatrix4x3fv __dbc_gl_glProgramUniformMatrix4x3fv;
extern PFN_glBindImageTextures __dbc_gl_glBindImageTextures;
extern PFN_glWaitSync __dbc_gl_glWaitSync;
extern PFN_glGetProgramInterfaceiv __dbc_gl_glGetProgramInterfaceiv;
extern PFN_glIsBuffer __dbc_gl_glIsBuffer;
extern PFN_glCompressedTexSubImage2D __dbc_gl_glCompressedTexSubImage2D;
extern PFN_glUniformMatrix4x2fv __dbc_gl_glUniformMatrix4x2fv;
extern PFN_glGetVertexAttribLdv __dbc_gl_glGetVertexAttribLdv;
extern PFN_glGetnUniformfv __dbc_gl_glGetnUniformfv;
extern PFN_glGetBooleanv __dbc_gl_glGetBooleanv;
extern PFN_glUniform1ui __dbc_gl_glUniform1ui;
extern PFN_glGetSamplerParameteriv __dbc_gl_glGetSamplerParameteriv;
extern PFN_glTexSubImage2D __dbc_gl_glTexSubImage2D;
extern PFN_glVertexAttrib1d __dbc_gl_glVertexAttrib1d;
extern PFN_glTexStorage2D __dbc_gl_glTexStorage2D;
extern PFN_glVertexAttribI1i __dbc_gl_glVertexAttribI1i;
extern PFN_glGetActiveUniformBlockName __dbc_gl_glGetActiveUniformBlockName;
extern PFN_glVertexAttribI3iv __dbc_gl_glVertexAttribI3iv;
extern PFN_glBlendEquationSeparatei __dbc_gl_glBlendEquationSeparatei;
extern PFN_glFlushMappedNamedBufferRange __dbc_gl_glFlushMappedNamedBufferRange;
extern PFN_glGetQueryBufferObjecti64v __dbc_gl_glGetQueryBufferObjecti64v;
extern PFN_glGenQueries __dbc_gl_glGenQueries;
extern PFN_glUniform3fv __dbc_gl_glUniform3fv;
extern PFN_glVertexAttrib4Nubv __dbc_gl_glVertexAttrib4Nubv;
extern PFN_glMultiDrawElements __dbc_gl_glMultiDrawElements;
extern PFN_glBufferData __dbc_gl_glBufferData;
extern PFN_glDisablei __dbc_gl_glDisablei;
extern PFN_glGetBufferParameteri64v __dbc_gl_glGetBufferParameteri64v;
extern PFN_glGetError __dbc_gl_glGetError;
extern PFN_glProgramUniform1fv __dbc_gl_glProgramUniform1fv;
extern PFN_glProgramUniformMatrix3fv __dbc_gl_glProgramUniformMatrix3fv;
extern PFN_glDrawElementsInstancedBaseVertexBaseInstance __dbc_gl_glDrawElementsInstancedBaseVertexBaseInstance;
extern PFN_glGenerateTextureMipmap __dbc_gl_glGenerateTextureMipmap;
extern PFN_glDrawElements __dbc_gl_glDrawElements;
extern PFN_glGetnPixelMapuiv __dbc_gl_glGetnPixelMapuiv;
extern PFN_glVertexAttribL2d __dbc_gl_glVertexAttribL2d;
extern PFN_glProgramParameteri __dbc_gl_glProgramParameteri;
extern PFN_glGetQueryBufferObjectiv __dbc_gl_glGetQueryBufferObjectiv;
extern PFN_glUniform3uiv __dbc_gl_glUniform3uiv;
extern PFN_glReleaseShaderCompiler __dbc_gl_glReleaseShaderCompiler;
extern PFN_glGetBufferParameteriv __dbc_gl_glGetBufferParameteriv;
extern PFN_glVertexAttribI3ui __dbc_gl_glVertexAttribI3ui;
extern PFN_glGetActiveUniformBlockiv __dbc_gl_glGetActiveUniformBlockiv;
extern PFN_glVertexAttribI1iv __dbc_gl_glVertexAttribI1iv;
extern PFN_glMultiDrawElementsBaseVertex __dbc_gl_glMultiDrawElementsBaseVertex;
extern PFN_glProgramUniform4d __dbc_gl_glProgramUniform4d;
extern PFN_glPixelStoref __dbc_gl_glPixelStoref;
extern PFN_glProgramUniform4uiv __dbc_gl_glProgramUniform4uiv;
extern PFN_glCheckNamedFramebufferStatus __dbc_gl_glCheckNamedFramebufferStatus;
extern PFN_glSampleMaski __dbc_gl_glSampleMaski;
extern PFN_glTexImage2D __dbc_gl_glTexImage2D;
extern PFN_glCreateShader __dbc_gl_glCreateShader;
extern PFN_glVertexAttrib4fv __dbc_gl_glVertexAttrib4fv;
extern PFN_glVertexAttribP3ui __dbc_gl_glVertexAttribP3ui;
extern PFN_glUniformMatrix4x3dv __dbc_gl_glUniformMatrix4x3dv;
extern PFN_glVertexP2uiv __dbc_gl_glVertexP2uiv;
extern PFN_glUniform4iv __dbc_gl_glUniform4iv;
extern PFN_glTexBuffer __dbc_gl_glTexBuffer;
extern PFN_glPointParameterf __dbc_gl_glPointParameterf;
extern PFN_glIsProgram __dbc_gl_glIsProgram;
extern PFN_glClientWaitSync __dbc_gl_glClientWaitSync;
extern PFN_glGetSubroutineUniformLocation __dbc_gl_glGetSubroutineUniformLocation;
extern PFN_glVertexAttrib1dv __dbc_gl_glVertexAttrib1dv;
extern PFN_glGetTextureParameterfv __dbc_gl_glGetTextureParameterfv;
extern PFN_glVertexAttribL4dv __dbc_gl_glVertexAttribL4dv;
extern PFN_glTextureParameterIiv __dbc_gl_glTextureParameterIiv;
extern PFN_glPixelStorei __dbc_gl_glPixelStorei;
extern PFN_glGetQueryBufferObjectui64v __dbc_gl_glGetQueryBufferObjectui64v;
extern PFN_glGetTexImage __dbc_gl_glGetTexImage;
extern PFN_glRenderbufferStorage __dbc_gl_glRenderbufferStorage;
extern PFN_glGetMultisamplefv __dbc_gl_glGetMultisamplefv;
extern PFN_glVertexP3ui __dbc_gl_glVertexP3ui;
extern PFN_glDeleteProgram __dbc_gl_glDeleteProgram;
extern PFN_glVertexAttribL2dv __dbc_gl_glVertexAttribL2dv;
extern PFN_glTextureSubImage2D __dbc_gl_glTextureSubImage2D;
extern PFN_glMapBufferRange __dbc_gl_glMapBufferRange;
extern PFN_glHint __dbc_gl_glHint;
extern PFN_glGetUniformiv __dbc_gl_glGetUniformiv;
extern PFN_glUniformMatrix4x3fv __dbc_gl_glUniformMatrix4x3fv;
extern PFN_glVertexAttribP3uiv __dbc_gl_glVertexAttribP3uiv;
extern PFN_glCopyNamedBufferSubData __dbc_gl_glCopyNamedBufferSubData;
extern PFN_glGetCompressedTextureImage __dbc_gl_glGetCompressedTextureImage;
extern PFN_glGetSynciv __dbc_gl_glGetSynciv;
extern PFN_glUniform4d __dbc_gl_glUniform4d;
extern PFN_glClampColor __dbc_gl_glClampColor;
extern PFN_glVertexP3uiv __dbc_gl_glVertexP3uiv;
extern PFN_glNamedRenderbufferStorageMultisample __dbc_gl_glNamedRenderbufferStorageMultisample;
extern PFN_glDeleteProgramPipelines __dbc_gl_glDeleteProgramPipelines;
extern PFN_glVertexAttrib2dv __dbc_gl_glVertexAttrib2dv;
extern PFN_glSamplerParameterIiv __dbc_gl_glSamplerParameterIiv;
extern PFN_glBindAttribLocation __dbc_gl_glBindAttribLocation;
extern PFN_glProgramUniformMatrix3x2dv __dbc_gl_glProgramUniformMatrix3x2dv;
extern PFN_glGetQueryBufferObjectuiv __dbc_gl_glGetQueryBufferObjectuiv;
extern PFN_glCreateShaderProgramv __dbc_gl_glCreateShaderProgramv;
extern PFN_glTextureStorage2D __dbc_gl_glTextureStorage2D;
extern PFN_glShaderSource __dbc_gl_glShaderSource;
extern PFN_glVertexAttribI3uiv __dbc_gl_glVertexAttribI3uiv;
extern PFN_glGetIntegeri_v __dbc_gl_glGetIntegeri_v;
extern PFN_glUniform4ui __dbc_gl_glUniform4ui;
extern PFN_glGetTexLevelParameterfv __dbc_gl_glGetTexLevelParameterfv;
extern PFN_glVertexP4ui __dbc_gl_glVertexP4ui;
extern PFN_glIsProgramPipeline __dbc_gl_glIsProgramPipeline;
extern PFN_glVertexAttribP4ui __dbc_gl_glVertexAttribP4ui;
extern PFN_glClipControl __dbc_gl_glClipControl;
extern PFN_glTexImage2DMultisample __dbc_gl_glTexImage2DMultisample;
extern PFN_glBlendEquationi __dbc_gl_glBlendEquationi;
extern PFN_glGetTextureParameteriv __dbc_gl_glGetTextureParameteriv;
extern PFN_glGetBufferPointerv __dbc_gl_glGetBufferPointerv;
extern PFN_glFramebufferTexture __dbc_gl_glFramebufferTexture;
extern PFN_glGetNamedBufferParameteri64v __dbc_gl_glGetNamedBufferParameteri64v;
extern PFN_glTextureParameterIuiv __dbc_gl_glTextureParameterIuiv;
extern PFN_glUniform4dv __dbc_gl_glUniform4dv;
extern PFN_glUniformMatrix2dv __dbc_gl_glUniformMatrix2dv;
extern PFN_glVertexAttrib1f __dbc_gl_glVertexAttrib1f;
extern PFN_glProgramUniform4dv __dbc_gl_glProgramUniform4dv;
extern PFN_glVertexP4uiv __dbc_gl_glVertexP4uiv;
extern PFN_glGetTextureImage __dbc_gl_glGetTextureImage;
extern PFN_glVertexArrayAttribBinding __dbc_gl_glVertexArrayAttribBinding;
extern PFN_glBindProgramPipeline __dbc_gl_glBindProgramPipeline;
extern PFN_glClear __dbc_gl_glClear;
extern PFN_glGetQueryIndexediv __dbc_gl_glGetQueryIndexediv;
extern PFN_glNamedFramebufferDrawBuffer __dbc_gl_glNamedFramebufferDrawBuffer;
extern PFN_glIsQuery __dbc_gl_glIsQuery;
extern PFN_glGetFramebufferAttachmentParameteriv __dbc_gl_glGetFramebufferAttachmentParameteriv;
extern PFN_glRenderbufferStorageMultisample __dbc_gl_glRenderbufferStorageMultisample;
extern PFN_glUniform1dv __dbc_gl_glUniform1dv;
extern PFN_glPointParameterfv __dbc_gl_glPointParameterfv;
extern PFN_glGetTexLevelParameteriv __dbc_gl_glGetTexLevelParameteriv;
extern PFN_glVertexAttribI4bv __dbc_gl_glVertexAttribI4bv;
extern PFN_glVertexAttribP4uiv __dbc_gl_glVertexAttribP4uiv;
extern PFN_glGetCompressedTextureSubImage __dbc_gl_glGetCompressedTextureSubImage;
extern PFN_glClearDepth __dbc_gl_glClearDepth;
extern PFN_glUniform4f __dbc_gl_glUniform4f;
extern PFN_glUniformSubroutinesuiv __dbc_gl_glUniformSubroutinesuiv;
extern PFN_glGetNamedBufferParameteriv __dbc_gl_glGetNamedBufferParameteriv;
extern PFN_glBindBuffer __dbc_gl_glBindBuffer;
extern PFN_glFramebufferTexture1D __dbc_gl_glFramebufferTexture1D;
extern PFN_glBlendFunci __dbc_gl_glBlendFunci;
extern PFN_glUniformMatrix2fv __dbc_gl_glUniformMatrix2fv;
extern PFN_glNamedBufferData __dbc_gl_glNamedBufferData;
extern PFN_glNamedFramebufferDrawBuffers __dbc_gl_glNamedFramebufferDrawBuffers;
extern PFN_glVertexArrayAttribFormat __dbc_gl_glVertexArrayAttribFormat;
extern PFN_glBindRenderbuffer __dbc_gl_glBindRenderbuffer;
extern PFN_glProgramUniform4iv __dbc_gl_glProgramUniform4iv;
extern PFN_glGetShaderInfoLog __dbc_gl_glGetShaderInfoLog;
extern PFN_glVertexAttrib2f __dbc_gl_glVertexAttrib2f;
extern PFN_glTexBufferRange __dbc_gl_glTexBufferRange;
extern PFN_glGetQueryObjecti64v __dbc_gl_glGetQueryObjecti64v;
extern PFN_glBufferStorage __dbc_gl_glBufferStorage;
extern PFN_glShaderStorageBlockBinding __dbc_gl_glShaderStorageBlockBinding;
extern PFN_glDeleteQueries __dbc_gl_glDeleteQueries;
extern PFN_glVertexAttrib4iv __dbc_gl_glVertexAttrib4iv;
extern PFN_glSamplerParameterIuiv __dbc_gl_glSamplerParameterIuiv;
extern PFN_glClearDepthf __dbc_gl_glClearDepthf;
extern PFN_glProgramUniformMatrix3x2fv __dbc_gl_glProgramUniformMatrix3x2fv;
extern PFN_glTextureParameterf __dbc_gl_glTextureParameterf;
extern PFN_glCopyTexImage1D __dbc_gl_glCopyTexImage1D;
extern PFN_glVertexAttribI4i __dbc_gl_glVertexAttribI4i;
extern PFN_glDebugMessageInsert __dbc_gl_glDebugMessageInsert;
extern PFN_glNamedFramebufferParameteri __dbc_gl_glNamedFramebufferParameteri;
extern PFN_glTextureStorage2DMultisample __dbc_gl_glTextureStorage2DMultisample;
extern PFN_glIsRenderbuffer __dbc_gl_glIsRenderbuffer;
extern PFN_glProgramUniform4f __dbc_gl_glProgramUniform4f;
extern PFN_glGetFloati_v __dbc_gl_glGetFloati_v;
extern PFN_glGetBufferSubData __dbc_gl_glGetBufferSubData;
extern PFN_glBindBufferBase __dbc_gl_glBindBufferBase;
extern PFN_glVertexAttrib1fv __dbc_gl_glVertexAttrib1fv;
extern PFN_glGetUniformuiv __dbc_gl_glGetUniformuiv;
extern PFN_glGetShaderPrecisionFormat __dbc_gl_glGetShaderPrecisionFormat;
extern PFN_glBlendFunc __dbc_gl_glBlendFunc;
extern PFN_glGetIntegerv __dbc_gl_glGetIntegerv;
extern PFN_glVertexAttribPointer __dbc_gl_glVertexAttribPointer;
extern PFN_glVertexArrayAttribIFormat __dbc_gl_glVertexArrayAttribIFormat;
extern PFN_glVertexAttribL3d __dbc_gl_glVertexAttribL3d;
extern PFN_glCreateTextures __dbc_gl_glCreateTextures;
extern PFN_glTextureSubImage3D __dbc_gl_glTextureSubImage3D;
extern PFN_glTexImage3D __dbc_gl_glTexImage3D;
extern PFN_glGetTexParameterIiv __dbc_gl_glGetTexParameterIiv;
extern PFN_glClearBufferData __dbc_gl_glClearBufferData;
extern PFN_glVertexAttribLFormat __dbc_gl_glVertexAttribLFormat;
extern PFN_glCopyBufferSubData __dbc_gl_glCopyBufferSubData;
extern PFN_glGetTextureLevelParameterfv __dbc_gl_glGetTextureLevelParameterfv;
extern PFN_glVertexAttrib4s __dbc_gl_glVertexAttrib4s;
extern PFN_glCopyImageSubData __dbc_gl_glCopyImageSubData;
extern PFN_glBindSampler __dbc_gl_glBindSampler;
extern PFN_glUniformMatrix2x3dv __dbc_gl_glUniformMatrix2x3dv;
extern PFN_glUnmapBuffer __dbc_gl_glUnmapBuffer;
extern PFN_glAttachShader __dbc_gl_glAttachShader;
extern PFN_glProgramUniform4ui __dbc_gl_glProgramUniform4ui;
extern PFN_glGetQueryObjectiv __dbc_gl_glGetQueryObjectiv;
extern PFN_glUniform4fv __dbc_gl_glUniform4fv;
extern PFN_glPointParameteri __dbc_gl_glPointParameteri;
extern PFN_glGetShaderSource __dbc_gl_glGetShaderSource;
extern PFN_glGetNamedBufferPointerv __dbc_gl_glGetNamedBufferPointerv;
extern PFN_glCreateTransformFeedbacks __dbc_gl_glCreateTransformFeedbacks;
extern PFN_glFramebufferTexture2D __dbc_gl_glFramebufferTexture2D;
extern PFN_glBindSamplers __dbc_gl_glBindSamplers;
extern PFN_glNamedFramebufferTextureLayer __dbc_gl_glNamedFramebufferTextureLayer;
extern PFN_glTextureParameterfv __dbc_gl_glTextureParameterfv;
extern PFN_glReadBuffer __dbc_gl_glReadBuffer;
extern PFN_glNamedFramebufferReadBuffer __dbc_gl_glNamedFramebufferReadBuffer;
extern PFN_glVertexArrayAttribLFormat __dbc_gl_glVertexArrayAttribLFormat;
extern PFN_glBlendFuncSeparate __dbc_gl_glBlendFuncSeparate;
extern PFN_glCreateBuffers __dbc_gl_glCreateBuffers;
extern PFN_glVertexAttrib2fv __dbc_gl_glVertexAttrib2fv;
extern PFN_glClearNamedBufferData __dbc_gl_glClearNamedBufferData;
extern PFN_glGetTextureSubImage __dbc_gl_glGetTextureSubImage;
extern PFN_glClearBufferSubData __dbc_gl_glClearBufferSubData;
extern PFN_glUniformMatrix2x3fv __dbc_gl_glUniformMatrix2x3fv;
extern PFN_glIsSampler __dbc_gl_glIsSampler;
extern PFN_glCreateVertexArrays __dbc_gl_glCreateVertexArrays;
extern PFN_glBeginConditionalRender __dbc_gl_glBeginConditionalRender;
extern PFN_glDeleteRenderbuffers __dbc_gl_glDeleteRenderbuffers;
extern PFN_glSamplerParameterf __dbc_gl_glSamplerParameterf;
extern PFN_glProgramUniformMatrix3x4dv __dbc_gl_glProgramUniformMatrix3x4dv;
extern PFN_glGetProgramPipelineInfoLog __dbc_gl_glGetProgramPipelineInfoLog;
extern PFN_glNamedFramebufferRenderbuffer __dbc_gl_glNamedFramebufferRenderbuffer;
extern PFN_glGetnColorTable __dbc_gl_glGetnColorTable;
extern PFN_glFrontFace __dbc_gl_glFrontFace;
extern PFN_glIsShader __dbc_gl_glIsShader;
extern PFN_glVertexAttribI4iv __dbc_gl_glVertexAttribI4iv;
extern PFN_glCompileShader __dbc_gl_glCompileShader;
extern PFN_glGetInternalformati64v __dbc_gl_glGetInternalformati64v;
extern PFN_glVertexAttribL3dv __dbc_gl_glVertexAttribL3dv;
extern PFN_glCullFace __dbc_gl_glCullFace;
extern PFN_glPointParameteriv __dbc_gl_glPointParameteriv;
extern PFN_glUnmapNamedBuffer __dbc_gl_glUnmapNamedBuffer;
extern PFN_glVertexAttribLPointer __dbc_gl_glVertexAttribLPointer;
extern PFN_glUniform4i __dbc_gl_glUniform4i;
extern PFN_glBlitFramebuffer __dbc_gl_glBlitFramebuffer;
extern PFN_glProgramUniform4fv __dbc_gl_glProgramUniform4fv;
extern PFN_glGetNamedBufferSubData __dbc_gl_glGetNamedBufferSubData;
extern PFN_glCreateFramebuffers __dbc_gl_glCreateFramebuffers;
extern PFN_glTextureStorage3D __dbc_gl_glTextureStorage3D;
extern PFN_glSamplerParameterfv __dbc_gl_glSamplerParameterfv;
extern PFN_glCopyTexImage2D __dbc_gl_glCopyTexImage2D;
extern PFN_glGetTextureLevelParameteriv __dbc_gl_glGetTextureLevelParameteriv;
extern PFN_glGetShaderiv __dbc_gl_glGetShaderiv;
extern PFN_glReadnPixels __dbc_gl_glReadnPixels;
extern PFN_glGetFloatv __dbc_gl_glGetFloatv;
extern PFN_glGetTexParameterIuiv __dbc_gl_glGetTexParameterIuiv;
extern PFN_glTextureParameteri __dbc_gl_glTextureParameteri;
extern PFN_glCompressedTexImage1D __dbc_gl_glCompressedTexImage1D;
extern PFN_glClearBufferfi __dbc_gl_glClearBufferfi;
extern PFN_glIsSync __dbc_gl_glIsSync;
extern PFN_glGetFramebufferParameteriv __dbc_gl_glGetFramebufferParameteriv;
extern PFN_glBufferSubData __dbc_gl_glBufferSubData;
extern PFN_glValidateProgram __dbc_gl_glValidateProgram;
extern PFN_glVertexAttrib1s __dbc_gl_glVertexAttrib1s;
extern PFN_glProgramUniformMatrix2dv __dbc_gl_glProgramUniformMatrix2dv;
extern PFN_glReadPixels __dbc_gl_glReadPixels;
extern PFN_glVertexAttribI4sv __dbc_gl_glVertexAttribI4sv;
extern PFN_glGetInternalformativ __dbc_gl_glGetInternalformativ;
extern PFN_glBindTexture __dbc_gl_glBindTexture;
extern PFN_glUniform4uiv __dbc_gl_glUniform4uiv;
extern PFN_glSamplerParameteri __dbc_gl_glSamplerParameteri;
extern PFN_glGetQueryObjectui64v __dbc_gl_glGetQueryObjectui64v;
extern PFN_glPauseTransformFeedback __dbc_gl_glPauseTransformFeedback;
extern PFN_glUniformMatrix2x4dv __dbc_gl_glUniformMatrix2x4dv;
extern PFN_glClearNamedBufferSubData __dbc_gl_glClearNamedBufferSubData;
extern PFN_glVertexArrayBindingDivisor __dbc_gl_glVertexArrayBindingDivisor;
extern PFN_glDeleteSamplers __dbc_gl_glDeleteSamplers;
extern PFN_glValidateProgramPipeline __dbc_gl_glValidateProgramPipeline;
extern PFN_glIsTexture __dbc_gl_glIsTexture;
extern PFN_glGetFragDataIndex __dbc_gl_glGetFragDataIndex;
extern PFN_glGetProgramPipelineiv __dbc_gl_glGetProgramPipelineiv;
extern PFN_glNamedBufferStorage __dbc_gl_glNamedBufferStorage;
extern PFN_glClearBufferfv __dbc_gl_glClearBufferfv;
extern PFN_glGetnCompressedTexImage __dbc_gl_glGetnCompressedTexImage;
extern PFN_glBindBufferRange __dbc_gl_glBindBufferRange;
extern PFN_glSamplerParameteriv __dbc_gl_glSamplerParameteriv;
extern PFN_glTexCoordP1ui __dbc_gl_glTexCoordP1ui;
extern PFN_glCreateProgram __dbc_gl_glCreateProgram;
extern PFN_glVertexAttrib4sv __dbc_gl_glVertexAttrib4sv;
extern PFN_glProgramUniformMatrix3x4fv __dbc_gl_glProgramUniformMatrix3x4fv;
extern PFN_glProgramUniform4i __dbc_gl_glProgramUniform4i;
extern PFN_glVertexAttribI4ubv __dbc_gl_glVertexAttribI4ubv;
extern PFN_glUniformMatrix2x4fv __dbc_gl_glUniformMatrix2x4fv;
extern PFN_glVertexAttribP1ui __dbc_gl_glVertexAttribP1ui;
extern PFN_glBindTextureUnit __dbc_gl_glBindTextureUnit;
extern PFN_glTexImage3DMultisample __dbc_gl_glTexImage3DMultisample;
extern PFN_glTextureParameteriv __dbc_gl_glTextureParameteriv;
extern PFN_glDebugMessageCallback __dbc_gl_glDebugMessageCallback;
extern PFN_glStencilFunc __dbc_gl_glStencilFunc;
extern PFN_glClearBufferiv __dbc_gl_glClearBufferiv;
extern PFN_glGetTransformFeedbackVarying __dbc_gl_glGetTransformFeedbackVarying;
extern PFN_glTexCoordP1uiv __dbc_gl_glTexCoordP1uiv;
extern PFN_glTextureView __dbc_gl_glTextureView;
extern PFN_glVertexAttrib2s __dbc_gl_glVertexAttrib2s;
extern PFN_glUniformBlockBinding __dbc_gl_glUniformBlockBinding;
extern PFN_glDeleteShader __dbc_gl_glDeleteShader;
extern PFN_glVertexBindingDivisor __dbc_gl_glVertexBindingDivisor;
extern PFN_glGetTextureParameterIiv __dbc_gl_glGetTextureParameterIiv;
extern PFN_glCreateProgramPipelines __dbc_gl_glCreateProgramPipelines;
extern PFN_glBeginQuery __dbc_gl_glBeginQuery;
extern PFN_glVertexAttrib1sv __dbc_gl_glVertexAttrib1sv;
extern PFN_glGetGraphicsResetStatus __dbc_gl_glGetGraphicsResetStatus;
extern PFN_glCopyTextureSubImage1D __dbc_gl_glCopyTextureSubImage1D;
extern PFN_glGetFragDataLocation __dbc_gl_glGetFragDataLocation;
extern PFN_glGetQueryObjectuiv __dbc_gl_glGetQueryObjectuiv;
extern PFN_glTexCoordP2ui __dbc_gl_glTexCoordP2ui;
extern PFN_glTextureStorage3DMultisample __dbc_gl_glTextureStorage3DMultisample;
extern PFN_glProgramUniformMatrix2fv __dbc_gl_glProgramUniformMatrix2fv;
extern PFN_glUseProgram __dbc_gl_glUseProgram;
extern PFN_glGetProgramResourceIndex __dbc_gl_glGetProgramResourceIndex;
extern PFN_glVertexAttribP1uiv __dbc_gl_glVertexAttribP1uiv;
extern PFN_glStencilFuncSeparate __dbc_gl_glStencilFuncSeparate;
extern PFN_glVertexAttribI4ui __dbc_gl_glVertexAttribI4ui;
extern PFN_glClearBufferuiv __dbc_gl_glClearBufferuiv;
extern PFN_glGetNamedFramebufferAttachmentParameteriv __dbc_gl_glGetNamedFramebufferAttachmentParameteriv;
extern PFN_glPointSize __dbc_gl_glPointSize;
extern PFN_glCreateQueries __dbc_gl_glCreateQueries;
extern PFN_glViewport __dbc_gl_glViewport;
extern PFN_glTexCoordP2uiv __dbc_gl_glTexCoordP2uiv;
extern PFN_glIsTransformFeedback __dbc_gl_glIsTransformFeedback;
extern PFN_glBindTextures __dbc_gl_glBindTextures;
extern PFN_glDeleteSync __dbc_gl_glDeleteSync;
extern PFN_glNamedFramebufferTexture __dbc_gl_glNamedFramebufferTexture;
extern PFN_glGetnConvolutionFilter __dbc_gl_glGetnConvolutionFilter;
extern PFN_glTextureSubImage1D __dbc_gl_glTextureSubImage1D;
extern PFN_glShaderBinary __dbc_gl_glShaderBinary;
extern PFN_glGetTexParameterfv __dbc_gl_glGetTexParameterfv;
extern PFN_glCompressedTexImage2D __dbc_gl_glCompressedTexImage2D;
extern PFN_glCopyTexSubImage1D __dbc_gl_glCopyTexSubImage1D;
extern PFN_glUseProgramStages __dbc_gl_glUseProgramStages;
extern PFN_glVertexAttribL4d __dbc_gl_glVertexAttribL4d;
extern PFN_glGetProgramResourceLocation __dbc_gl_glGetProgramResourceLocation;
extern PFN_glClearColor __dbc_gl_glClearColor;
extern PFN_glCheckFramebufferStatus __dbc_gl_glCheckFramebufferStatus;
extern PFN_glTexImage1D __dbc_gl_glTexImage1D;
extern PFN_glVertexAttribP2ui __dbc_gl_glVertexAttribP2ui;
extern PFN_glTexCoordP3ui __dbc_gl_glTexCoordP3ui;
extern PFN_glGetString __dbc_gl_glGetString;
extern PFN_glUniformMatrix3dv __dbc_gl_glUniformMatrix3dv;
extern PFN_glGetInteger64i_v __dbc_gl_glGetInteger64i_v;
extern PFN_glMapNamedBuffer __dbc_gl_glMapNamedBuffer;
extern PFN_glCreateRenderbuffers __dbc_gl_glCreateRenderbuffers;
extern PFN_glBindTransformFeedback __dbc_gl_glBindTransformFeedback;
extern PFN_glClearNamedFramebufferfi __dbc_gl_glClearNamedFramebufferfi;
extern PFN_glBlendFuncSeparatei __dbc_gl_glBlendFuncSeparatei;
extern PFN_glGetTextureParameterIuiv __dbc_gl_glGetTextureParameterIuiv;
extern PFN_glDeleteTextures __dbc_gl_glDeleteTextures;
extern PFN_glProgramUniformMatrix4dv __dbc_gl_glProgramUniformMatrix4dv;
extern PFN_glBeginQueryIndexed __dbc_gl_glBeginQueryIndexed;
extern PFN_glViewportArrayv __dbc_gl_glViewportArrayv;
extern PFN_glVertexArrayElementBuffer __dbc_gl_glVertexArrayElementBuffer;
extern PFN_glGetTexParameteriv __dbc_gl_glGetTexParameteriv;
extern PFN_glGetStringi __dbc_gl_glGetStringi;
extern PFN_glTexCoordP3uiv __dbc_gl_glTexCoordP3uiv;
extern PFN_glDebugMessageControl __dbc_gl_glDebugMessageControl;
extern PFN_glVertexAttrib2d __dbc_gl_glVertexAttrib2d;
extern PFN_glCreateSamplers __dbc_gl_glCreateSamplers;
extern PFN_glGetProgramResourceLocationIndex __dbc_gl_glGetProgramResourceLocationIndex;
extern PFN_glGetInteger64v __dbc_gl_glGetInteger64v;
extern PFN_glMapBuffer __dbc_gl_glMapBuffer;
extern PFN_glVertexAttribP2uiv __dbc_gl_glVertexAttribP2uiv;
extern PFN_glUniformMatrix3fv __dbc_gl_glUniformMatrix3fv;
extern PFN_glStencilMask __dbc_gl_glStencilMask;
extern PFN_glVertexAttrib2sv __dbc_gl_glVertexAttrib2sv;
extern PFN_glVertexAttrib4ubv __dbc_gl_glVertexAttrib4ubv;
extern PFN_glIsVertexArray __dbc_gl_glIsVertexArray;
extern PFN_glGetCompressedTexImage __dbc_gl_glGetCompressedTexImage;
extern PFN_glBeginTransformFeedback __dbc_gl_glBeginTransformFeedback;
extern PFN_glTexCoordP4ui __dbc_gl_glTexCoordP4ui;
extern PFN_glNamedRenderbufferStorage __dbc_gl_glNamedRenderbufferStorage;
extern PFN_glGetDebugMessageLog __dbc_gl_glGetDebugMessageLog;
extern PFN_glGetNamedFramebufferParameteriv __dbc_gl_glGetNamedFramebufferParameteriv;
extern PFN_glGetSubroutineIndex __dbc_gl_glGetSubroutineIndex;
extern PFN_glBindBuffersBase __dbc_gl_glBindBuffersBase;
extern PFN_glMapNamedBufferRange __dbc_gl_glMapNamedBufferRange;
extern PFN_glGetQueryiv __dbc_gl_glGetQueryiv;
extern PFN_glVertexP2ui __dbc_gl_glVertexP2ui;
extern PFN_glClearNamedFramebufferfv __dbc_gl_glClearNamedFramebufferfv;
extern PFN_glTextureStorage1D __dbc_gl_glTextureStorage1D;
extern PFN_glBindVertexArray __dbc_gl_glBindVertexArray;
extern PFN_glProgramUniformMatrix2x3dv __dbc_gl_glProgramUniformMatrix2x3dv;
extern PFN_glNamedBufferSubData __dbc_gl_glNamedBufferSubData;

#define glScissor(x, y, width, height) __dbc_gl_glScissor(x, y, width, height)
#define glEndConditionalRender() __dbc_gl_glEndConditionalRender()
#define glVertexAttribI4uiv(index, v) __dbc_gl_glVertexAttribI4uiv(index, v)
#define glDeleteTransformFeedbacks(n, ids) __dbc_gl_glDeleteTransformFeedbacks(n, ids)
#define glGetVertexArrayIndexed64iv(vaobj, index, pname, param) __dbc_gl_glGetVertexArrayIndexed64iv(vaobj, index, pname, param)
#define glIsEnabled(cap) __dbc_gl_glIsEnabled(cap)
#define glDrawRangeElements(mode, start, end, count, type, indices) __dbc_gl_glDrawRangeElements(mode, start, end, count, type, indices)
#define glProgramUniform3d(program, location, v0, v1, v2) __dbc_gl_glProgramUniform3d(program, location, v0, v1, v2)
#define glTextureBarrier() __dbc_gl_glTextureBarrier()
#define glVertexAttrib4Nuiv(index, v) __dbc_gl_glVertexAttrib4Nuiv(index, v)
#define glTexParameterIuiv(target, pname, params) __dbc_gl_glTexParameterIuiv(target, pname, params)
#define glTexCoordP4uiv(type, coords) __dbc_gl_glTexCoordP4uiv(type, coords)
#define glMultiTexCoordP1ui(texture, type, coords) __dbc_gl_glMultiTexCoordP1ui(texture, type, coords)
#define glGetnHistogram(target, reset, format, type, bufSize, values) __dbc_gl_glGetnHistogram(target, reset, format, type, bufSize, values)
#define glDrawElementsBaseVertex(mode, count, type, indices, basevertex) __dbc_gl_glDrawElementsBaseVertex(mode, count, type, indices, basevertex)
#define glUniform2iv(location, count, value) __dbc_gl_glUniform2iv(location, count, value)
#define glGetActiveAtomicCounterBufferiv(program, bufferIndex, pname, params) __dbc_gl_glGetActiveAtomicCounterBufferiv(program, bufferIndex, pname, params)
#define glGetObjectLabel(identifier, name, bufSize, length, label) __dbc_gl_glGetObjectLabel(identifier, name, bufSize, length, label)
#define glDepthRangef(n, f) __dbc_gl_glDepthRangef(n, f)
#define glUniform3i(location, v0, v1, v2) __dbc_gl_glUniform3i(location, v0, v1, v2)
#define glStencilMaskSeparate(face, mask) __dbc_gl_glStencilMaskSeparate(face, mask)
#define glTextureBuffer(texture, internalformat, buffer) __dbc_gl_glTextureBuffer(texture, internalformat, buffer)
#define glStencilOp(fail, zfail, zpass) __dbc_gl_glStencilOp(fail, zfail, zpass)
#define glProgramUniform1uiv(program, location, count, value) __dbc_gl_glProgramUniform1uiv(program, location, count, value)
#define glPolygonMode(face, mode) __dbc_gl_glPolygonMode(face, mode)
#define glVertexAttrib3s(index, x, y, z) __dbc_gl_glVertexAttrib3s(index, x, y, z)
#define glBindBuffersRange(target, first, count, buffers, offsets, sizes) __dbc_gl_glBindBuffersRange(target, first, count, buffers, offsets, sizes)
#define glMultiDrawArrays(mode, first, count, drawcount) __dbc_gl_glMultiDrawArrays(mode, first, count, drawcount)
#define glClearNamedFramebufferiv(framebuffer, buffer, drawbuffer, value) __dbc_gl_glClearNamedFramebufferiv(framebuffer, buffer, drawbuffer, value)
#define glMultiTexCoordP1uiv(texture, type, coords) __dbc_gl_glMultiTexCoordP1uiv(texture, type, coords)
#define glTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations) __dbc_gl_glTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations)
#define glGetActiveUniformName(program, uniformIndex, bufSize, length, uniformName) __dbc_gl_glGetActiveUniformName(program, uniformIndex, bufSize, length, uniformName)
#define glGetProgramResourceName(program, programInterface, index, bufSize, length, name) __dbc_gl_glGetProgramResourceName(program, programInterface, index, bufSize, length, name)
#define glGetTransformFeedbacki64_v(xfb, pname, index, param) __dbc_gl_glGetTransformFeedbacki64_v(xfb, pname, index, param)
#define glScissorArrayv(first, count, v) __dbc_gl_glScissorArrayv(first, count, v)
#define glGetVertexArrayIndexediv(vaobj, index, pname, param) __dbc_gl_glGetVertexArrayIndexediv(vaobj, index, pname, param)
#define glGetnPixelMapusv(map, bufSize, values) __dbc_gl_glGetnPixelMapusv(map, bufSize, values)
#define glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height) __dbc_gl_glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height)
#define glFramebufferTexture3D(target, attachment, textarget, texture, level, zoffset) __dbc_gl_glFramebufferTexture3D(target, attachment, textarget, texture, level, zoffset)
#define glVertexAttribI1ui(index, x) __dbc_gl_glVertexAttribI1ui(index, x)
#define glProgramUniformMatrix4fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4fv(program, location, count, transpose, value)
#define glBindVertexBuffer(bindingindex, buffer, offset, stride) __dbc_gl_glBindVertexBuffer(bindingindex, buffer, offset, stride)
#define glColorMask(red, green, blue, alpha) __dbc_gl_glColorMask(red, green, blue, alpha)
#define glVertexAttribI4usv(index, v) __dbc_gl_glVertexAttribI4usv(index, v)
#define glGenRenderbuffers(n, renderbuffers) __dbc_gl_glGenRenderbuffers(n, renderbuffers)
#define glProgramUniform1i(program, location, v0) __dbc_gl_glProgramUniform1i(program, location, v0)
#define glViewportIndexedf(index, x, y, w, h) __dbc_gl_glViewportIndexedf(index, x, y, w, h)
#define glStencilOpSeparate(face, sfail, dpfail, dppass) __dbc_gl_glStencilOpSeparate(face, sfail, dpfail, dppass)
#define glGetActiveAttrib(program, index, bufSize, length, size, type, name) __dbc_gl_glGetActiveAttrib(program, index, bufSize, length, size, type, name)
#define glVertexAttrib4Nusv(index, v) __dbc_gl_glVertexAttrib4Nusv(index, v)
#define glIsEnabledi(target, index) __dbc_gl_glIsEnabledi(target, index)
#define glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex) __dbc_gl_glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex)
#define glVertexAttrib4uiv(index, v) __dbc_gl_glVertexAttrib4uiv(index, v)
#define glDeleteVertexArrays(n, arrays) __dbc_gl_glDeleteVertexArrays(n, arrays)
#define glUniformMatrix3x2dv(location, count, transpose, value) __dbc_gl_glUniformMatrix3x2dv(location, count, transpose, value)
#define glVertexAttrib3d(index, x, y, z) __dbc_gl_glVertexAttrib3d(index, x, y, z)
#define glGenBuffers(n, buffers) __dbc_gl_glGenBuffers(n, buffers)
#define glMultiTexCoordP2ui(texture, type, coords) __dbc_gl_glMultiTexCoordP2ui(texture, type, coords)
#define glUniform1d(location, x) __dbc_gl_glUniform1d(location, x)
#define glPolygonOffset(factor, units) __dbc_gl_glPolygonOffset(factor, units)
#define glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, data) __dbc_gl_glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, data)
#define glUniform2ui(location, v0, v1) __dbc_gl_glUniform2ui(location, v0, v1)
#define glClearNamedFramebufferuiv(framebuffer, buffer, drawbuffer, value) __dbc_gl_glClearNamedFramebufferuiv(framebuffer, buffer, drawbuffer, value)
#define glDrawBuffer(buf) __dbc_gl_glDrawBuffer(buf)
#define glBindFragDataLocation(program, color, name) __dbc_gl_glBindFragDataLocation(program, color, name)
#define glGetTransformFeedbacki_v(xfb, pname, index, param) __dbc_gl_glGetTransformFeedbacki_v(xfb, pname, index, param)
#define glBindVertexBuffers(first, count, buffers, offsets, strides) __dbc_gl_glBindVertexBuffers(first, count, buffers, offsets, strides)
#define glGetActiveUniformsiv(program, uniformCount, uniformIndices, pname, params) __dbc_gl_glGetActiveUniformsiv(program, uniformCount, uniformIndices, pname, params)
#define glTextureBufferRange(texture, internalformat, buffer, offset, size) __dbc_gl_glTextureBufferRange(texture, internalformat, buffer, offset, size)
#define glGetRenderbufferParameteriv(target, pname, params) __dbc_gl_glGetRenderbufferParameteriv(target, pname, params)
#define glProgramUniform3iv(program, location, count, value) __dbc_gl_glProgramUniform3iv(program, location, count, value)
#define glEndQuery(target) __dbc_gl_glEndQuery(target)
#define glUniform1uiv(location, count, value) __dbc_gl_glUniform1uiv(location, count, value)
#define glProgramUniformMatrix2x3fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2x3fv(program, location, count, transpose, value)
#define glTexStorage3D(target, levels, internalformat, width, height, depth) __dbc_gl_glTexStorage3D(target, levels, internalformat, width, height, depth)
#define glDrawBuffers(n, bufs) __dbc_gl_glDrawBuffers(n, bufs)
#define glGetVertexAttribPointerv(index, pname, pointer) __dbc_gl_glGetVertexAttribPointerv(index, pname, pointer)
#define glUniformMatrix3x2fv(location, count, transpose, value) __dbc_gl_glUniformMatrix3x2fv(location, count, transpose, value)
#define glMultiTexCoordP2uiv(texture, type, coords) __dbc_gl_glMultiTexCoordP2uiv(texture, type, coords)
#define glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data) __dbc_gl_glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data)
#define glVertexAttribI1uiv(index, v) __dbc_gl_glVertexAttribI1uiv(index, v)
#define glProgramUniform2d(program, location, v0, v1) __dbc_gl_glProgramUniform2d(program, location, v0, v1)
#define glVertexAttribIFormat(attribindex, size, type, relativeoffset) __dbc_gl_glVertexAttribIFormat(attribindex, size, type, relativeoffset)
#define glCompressedTextureSubImage1D(texture, level, xoffset, width, format, imageSize, data) __dbc_gl_glCompressedTextureSubImage1D(texture, level, xoffset, width, format, imageSize, data)
#define glVertexAttrib4bv(index, v) __dbc_gl_glVertexAttrib4bv(index, v)
#define glGetnPolygonStipple(bufSize, pattern) __dbc_gl_glGetnPolygonStipple(bufSize, pattern)
#define glTexParameterf(target, pname, param) __dbc_gl_glTexParameterf(target, pname, param)
#define glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels) __dbc_gl_glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels)
#define glVertexAttrib4usv(index, v) __dbc_gl_glVertexAttrib4usv(index, v)
#define glMultiDrawArraysIndirect(mode, indirect, drawcount, stride) __dbc_gl_glMultiDrawArraysIndirect(mode, indirect, drawcount, stride)
#define glGetnMapdv(target, query, bufSize, v) __dbc_gl_glGetnMapdv(target, query, bufSize, v)
#define glInvalidateBufferSubData(buffer, offset, length) __dbc_gl_glInvalidateBufferSubData(buffer, offset, length)
#define glProvokingVertex(mode) __dbc_gl_glProvokingVertex(mode)
#define glGetTransformFeedbackiv(xfb, pname, param) __dbc_gl_glGetTransformFeedbackiv(xfb, pname, param)
#define glEnable(cap) __dbc_gl_glEnable(cap)
#define glUniform1f(location, v0) __dbc_gl_glUniform1f(location, v0)
#define glGenSamplers(count, samplers) __dbc_gl_glGenSamplers(count, samplers)
#define glProgramUniform2iv(program, location, count, value) __dbc_gl_glProgramUniform2iv(program, location, count, value)
#define glMultiTexCoordP3ui(texture, type, coords) __dbc_gl_glMultiTexCoordP3ui(texture, type, coords)
#define glDrawTransformFeedback(mode, id) __dbc_gl_glDrawTransformFeedback(mode, id)
#define glGetnUniformiv(program, location, bufSize, params) __dbc_gl_glGetnUniformiv(program, location, bufSize, params)
#define glDetachShader(program, shader) __dbc_gl_glDetachShader(program, shader)
#define glTexParameterfv(target, pname, params) __dbc_gl_glTexParameterfv(target, pname, params)
#define glBlendColor(red, green, blue, alpha) __dbc_gl_glBlendColor(red, green, blue, alpha)
#define glColorMaski(index, r, g, b, a) __dbc_gl_glColorMaski(index, r, g, b, a)
#define glResumeTransformFeedback() __dbc_gl_glResumeTransformFeedback()
#define glEndQueryIndexed(target, index) __dbc_gl_glEndQueryIndexed(target, index)
#define glActiveShaderProgram(pipeline, program) __dbc_gl_glActiveShaderProgram(pipeline, program)
#define glInvalidateFramebuffer(target, numAttachments, attachments) __dbc_gl_glInvalidateFramebuffer(target, numAttachments, attachments)
#define glDeleteBuffers(n, buffers) __dbc_gl_glDeleteBuffers(n, buffers)
#define glBindFragDataLocationIndexed(program, colorNumber, index, name) __dbc_gl_glBindFragDataLocationIndexed(program, colorNumber, index, name)
#define glClearStencil(s) __dbc_gl_glClearStencil(s)
#define glVertexAttribI2i(index, x, y) __dbc_gl_glVertexAttribI2i(index, x, y)
#define glProgramUniformMatrix4x2dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4x2dv(program, location, count, transpose, value)
#define glVertexAttrib3sv(index, v) __dbc_gl_glVertexAttrib3sv(index, v)
#define glVertexAttrib4d(index, x, y, z, w) __dbc_gl_glVertexAttrib4d(index, x, y, z, w)
#define glGetnSeparableFilter(target, format, type, rowBufSize, row, columnBufSize, column, span) __dbc_gl_glGetnSeparableFilter(target, format, type, rowBufSize, row, columnBufSize, column, span)
#define glFenceSync(condition, flags) __dbc_gl_glFenceSync(condition, flags)
#define glDrawElementsIndirect(mode, type, indirect) __dbc_gl_glDrawElementsIndirect(mode, type, indirect)
#define glUniform2d(location, x, y) __dbc_gl_glUniform2d(location, x, y)
#define glInvalidateBufferData(buffer) __dbc_gl_glInvalidateBufferData(buffer)
#define glMultiTexCoordP3uiv(texture, type, coords) __dbc_gl_glMultiTexCoordP3uiv(texture, type, coords)
#define glMultiDrawElementsIndirect(mode, type, indirect, drawcount, stride) __dbc_gl_glMultiDrawElementsIndirect(mode, type, indirect, drawcount, stride)
#define glTransformFeedbackBufferBase(xfb, index, buffer) __dbc_gl_glTransformFeedbackBufferBase(xfb, index, buffer)
#define glGetProgramResourceiv(program, programInterface, index, propCount, props, count, length, params) __dbc_gl_glGetProgramResourceiv(program, programInterface, index, propCount, props, count, length, params)
#define glClearTexImage(texture, level, format, type, data) __dbc_gl_glClearTexImage(texture, level, format, type, data)
#define glProgramUniform3ui(program, location, v0, v1, v2) __dbc_gl_glProgramUniform3ui(program, location, v0, v1, v2)
#define glTexParameteri(target, pname, param) __dbc_gl_glTexParameteri(target, pname, param)
#define glProgramUniform3f(program, location, v0, v1, v2) __dbc_gl_glProgramUniform3f(program, location, v0, v1, v2)
#define glUniform1fv(location, count, value) __dbc_gl_glUniform1fv(location, count, value)
#define glVertexAttribIPointer(index, size, type, stride, pointer) __dbc_gl_glVertexAttribIPointer(index, size, type, stride, pointer)
#define glUniformMatrix3x4dv(location, count, transpose, value) __dbc_gl_glUniformMatrix3x4dv(location, count, transpose, value)
#define glProgramUniform2dv(program, location, count, value) __dbc_gl_glProgramUniform2dv(program, location, count, value)
#define glInvalidateNamedFramebufferData(framebuffer, numAttachments, attachments) __dbc_gl_glInvalidateNamedFramebufferData(framebuffer, numAttachments, attachments)
#define glGenFramebuffers(n, framebuffers) __dbc_gl_glGenFramebuffers(n, framebuffers)
#define glGetActiveSubroutineName(program, shadertype, index, bufSize, length, name) __dbc_gl_glGetActiveSubroutineName(program, shadertype, index, bufSize, length, name)
#define glDrawTransformFeedbackInstanced(mode, id, instancecount) __dbc_gl_glDrawTransformFeedbackInstanced(mode, id, instancecount)
#define glDispatchComputeIndirect(indirect) __dbc_gl_glDispatchComputeIndirect(indirect)
#define glEndTransformFeedback() __dbc_gl_glEndTransformFeedback()
#define glDrawElementsInstanced(mode, count, type, indices, instancecount) __dbc_gl_glDrawElementsInstanced(mode, count, type, indices, instancecount)
#define glGetProgramBinary(program, bufSize, length, binaryFormat, binary) __dbc_gl_glGetProgramBinary(program, bufSize, length, binaryFormat, binary)
#define glGetnMapfv(target, query, bufSize, v) __dbc_gl_glGetnMapfv(target, query, bufSize, v)
#define glVertexAttrib3dv(index, v) __dbc_gl_glVertexAttrib3dv(index, v)
#define glUniform2dv(location, count, value) __dbc_gl_glUniform2dv(location, count, value)
#define glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height) __dbc_gl_glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height)
#define glMultiTexCoordP4ui(texture, type, coords) __dbc_gl_glMultiTexCoordP4ui(texture, type, coords)
#define glDisable(cap) __dbc_gl_glDisable(cap)
#define glMemoryBarrier(barriers) __dbc_gl_glMemoryBarrier(barriers)
#define glTransformFeedbackBufferRange(xfb, index, buffer, offset, size) __dbc_gl_glTransformFeedbackBufferRange(xfb, index, buffer, offset, size)
#define glGetUniformBlockIndex(program, uniformBlockName) __dbc_gl_glGetUniformBlockIndex(program, uniformBlockName)
#define glProgramUniformMatrix2x4dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2x4dv(program, location, count, transpose, value)
#define glViewportIndexedfv(index, v) __dbc_gl_glViewportIndexedfv(index, v)
#define glDrawArrays(mode, first, count) __dbc_gl_glDrawArrays(mode, first, count)
#define glDepthFunc(func) __dbc_gl_glDepthFunc(func)
#define glIsFramebuffer(framebuffer) __dbc_gl_glIsFramebuffer(framebuffer)
#define glTexStorage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations) __dbc_gl_glTexStorage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations)
#define glPushDebugGroup(source, id, length, message) __dbc_gl_glPushDebugGroup(source, id, length, message)
#define glTexParameteriv(target, pname, params) __dbc_gl_glTexParameteriv(target, pname, params)
#define glGetVertexAttribdv(index, pname, params) __dbc_gl_glGetVertexAttribdv(index, pname, params)
#define glProgramUniform2ui(program, location, v0, v1) __dbc_gl_glProgramUniform2ui(program, location, v0, v1)
#define glMemoryBarrierByRegion(barriers) __dbc_gl_glMemoryBarrierByRegion(barriers)
#define glGetSamplerParameterIiv(sampler, pname, params) __dbc_gl_glGetSamplerParameterIiv(sampler, pname, params)
#define glActiveTexture(texture) __dbc_gl_glActiveTexture(texture)
#define glScissorIndexed(index, left, bottom, width, height) __dbc_gl_glScissorIndexed(index, left, bottom, width, height)
#define glInvalidateNamedFramebufferSubData(framebuffer, numAttachments, attachments, x, y, width, height) __dbc_gl_glInvalidateNamedFramebufferSubData(framebuffer, numAttachments, attachments, x, y, width, height)
#define glCopyTextureSubImage2D(texture, level, xoffset, yoffset, x, y, width, height) __dbc_gl_glCopyTextureSubImage2D(texture, level, xoffset, yoffset, x, y, width, height)
#define glGenTextures(n, textures) __dbc_gl_glGenTextures(n, textures)
#define glUniformMatrix3x4fv(location, count, transpose, value) __dbc_gl_glUniformMatrix3x4fv(location, count, transpose, value)
#define glFramebufferParameteri(target, pname, param) __dbc_gl_glFramebufferParameteri(target, pname, param)
#define glUniform2f(location, v0, v1) __dbc_gl_glUniform2f(location, v0, v1)
#define glVertexAttribI2iv(index, v) __dbc_gl_glVertexAttribI2iv(index, v)
#define glVertexAttribBinding(attribindex, bindingindex) __dbc_gl_glVertexAttribBinding(attribindex, bindingindex)
#define glDepthMask(flag) __dbc_gl_glDepthMask(flag)
#define glMultiTexCoordP4uiv(texture, type, coords) __dbc_gl_glMultiTexCoordP4uiv(texture, type, coords)
#define glGetVertexArrayiv(vaobj, pname, param) __dbc_gl_glGetVertexArrayiv(vaobj, pname, param)
#define glCompressedTextureSubImage2D(texture, level, xoffset, yoffset, width, height, format, imageSize, data) __dbc_gl_glCompressedTextureSubImage2D(texture, level, xoffset, yoffset, width, height, format, imageSize, data)
#define glUniform3iv(location, count, value) __dbc_gl_glUniform3iv(location, count, value)
#define glVertexAttrib4Nbv(index, v) __dbc_gl_glVertexAttrib4Nbv(index, v)
#define glGetActiveSubroutineUniformName(program, shadertype, index, bufSize, length, name) __dbc_gl_glGetActiveSubroutineUniformName(program, shadertype, index, bufSize, length, name)
#define glGetProgramStageiv(program, shadertype, pname, values) __dbc_gl_glGetProgramStageiv(program, shadertype, pname, values)
#define glDepthRange(n, f) __dbc_gl_glDepthRange(n, f)
#define glUniform1i(location, v0) __dbc_gl_glUniform1i(location, v0)
#define glVertexAttribDivisor(index, divisor) __dbc_gl_glVertexAttribDivisor(index, divisor)
#define glProgramUniformMatrix4x2fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4x2fv(program, location, count, transpose, value)
#define glBindFramebuffer(target, framebuffer) __dbc_gl_glBindFramebuffer(target, framebuffer)
#define glGetUniformIndices(program, uniformCount, uniformNames, uniformIndices) __dbc_gl_glGetUniformIndices(program, uniformCount, uniformNames, uniformIndices)
#define glFinish() __dbc_gl_glFinish()
#define glProgramUniform1iv(program, location, count, value) __dbc_gl_glProgramUniform1iv(program, location, count, value)
#define glProgramUniform2f(program, location, v0, v1) __dbc_gl_glProgramUniform2f(program, location, v0, v1)
#define glClearTexSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data) __dbc_gl_glClearTexSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, data)
#define glGetObjectPtrLabel(ptr, bufSize, length, label) __dbc_gl_glGetObjectPtrLabel(ptr, bufSize, length, label)
#define glUniform2uiv(location, count, value) __dbc_gl_glUniform2uiv(location, count, value)
#define glGetnMapiv(target, query, bufSize, v) __dbc_gl_glGetnMapiv(target, query, bufSize, v)
#define glBlendEquation(mode) __dbc_gl_glBlendEquation(mode)
#define glVertexAttribI2ui(index, x, y) __dbc_gl_glVertexAttribI2ui(index, x, y)
#define glDrawArraysIndirect(mode, indirect) __dbc_gl_glDrawArraysIndirect(mode, indirect)
#define glGenTransformFeedbacks(n, ids) __dbc_gl_glGenTransformFeedbacks(n, ids)
#define glProgramUniform3fv(program, location, count, value) __dbc_gl_glProgramUniform3fv(program, location, count, value)
#define glVertexAttribL1d(index, x) __dbc_gl_glVertexAttribL1d(index, x)
#define glVertexAttrib3f(index, x, y, z) __dbc_gl_glVertexAttrib3f(index, x, y, z)
#define glEnableVertexArrayAttrib(vaobj, index) __dbc_gl_glEnableVertexArrayAttrib(vaobj, index)
#define glMinSampleShading(value) __dbc_gl_glMinSampleShading(value)
#define glInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height) __dbc_gl_glInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height)
#define glGetnTexImage(target, level, format, type, bufSize, pixels) __dbc_gl_glGetnTexImage(target, level, format, type, bufSize, pixels)
#define glLineWidth(width) __dbc_gl_glLineWidth(width)
#define glPopDebugGroup() __dbc_gl_glPopDebugGroup()
#define glDrawTransformFeedbackStream(mode, id, stream) __dbc_gl_glDrawTransformFeedbackStream(mode, id, stream)
#define glUniform2fv(location, count, value) __dbc_gl_glUniform2fv(location, count, value)
#define glVertexAttrib4Niv(index, v) __dbc_gl_glVertexAttrib4Niv(index, v)
#define glObjectLabel(identifier, name, length, label) __dbc_gl_glObjectLabel(identifier, name, length, label)
#define glDeleteFramebuffers(n, framebuffers) __dbc_gl_glDeleteFramebuffers(n, framebuffers)
#define glTransformFeedbackVaryings(program, count, varyings, bufferMode) __dbc_gl_glTransformFeedbackVaryings(program, count, varyings, bufferMode)
#define glDrawArraysInstanced(mode, first, count, instancecount) __dbc_gl_glDrawArraysInstanced(mode, first, count, instancecount)
#define glProgramUniform1d(program, location, v0) __dbc_gl_glProgramUniform1d(program, location, v0)
#define glGetNamedRenderbufferParameteriv(renderbuffer, pname, params) __dbc_gl_glGetNamedRenderbufferParameteriv(renderbuffer, pname, params)
#define glGetUniformLocation(program, name) __dbc_gl_glGetUniformLocation(program, name)
#define glGetActiveSubroutineUniformiv(program, shadertype, index, pname, values) __dbc_gl_glGetActiveSubroutineUniformiv(program, shadertype, index, pname, values)
#define glProgramUniformMatrix2x4fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2x4fv(program, location, count, transpose, value)
#define glPrimitiveRestartIndex(index) __dbc_gl_glPrimitiveRestartIndex(index)
#define glUniform3ui(location, v0, v1, v2) __dbc_gl_glUniform3ui(location, v0, v1, v2)
#define glUniformMatrix4dv(location, count, transpose, value) __dbc_gl_glUniformMatrix4dv(location, count, transpose, value)
#define glGetAttachedShaders(program, maxCount, count, shaders) __dbc_gl_glGetAttachedShaders(program, maxCount, count, shaders)
#define glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer) __dbc_gl_glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer)
#define glVertexAttrib4dv(index, v) __dbc_gl_glVertexAttrib4dv(index, v)
#define glVertexArrayVertexBuffer(vaobj, bindingindex, buffer, offset, stride) __dbc_gl_glVertexArrayVertexBuffer(vaobj, bindingindex, buffer, offset, stride)
#define glDispatchCompute(num_groups_x, num_groups_y, num_groups_z) __dbc_gl_glDispatchCompute(num_groups_x, num_groups_y, num_groups_z)
#define glBlitNamedFramebuffer(readFramebuffer, drawFramebuffer, srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter) __dbc_gl_glBlitNamedFramebuffer(readFramebuffer, drawFramebuffer, srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter)
#define glGetVertexAttribfv(index, pname, params) __dbc_gl_glGetVertexAttribfv(index, pname, params)
#define glColorP3ui(type, color) __dbc_gl_glColorP3ui(type, color)
#define glDrawTransformFeedbackStreamInstanced(mode, id, stream, instancecount) __dbc_gl_glDrawTransformFeedbackStreamInstanced(mode, id, stream, instancecount)
#define glCompressedTexSubImage1D(target, level, xoffset, width, format, imageSize, data) __dbc_gl_glCompressedTexSubImage1D(target, level, xoffset, width, format, imageSize, data)
#define glVertexAttribL1dv(index, v) __dbc_gl_glVertexAttribL1dv(index, v)
#define glGenVertexArrays(n, arrays) __dbc_gl_glGenVertexArrays(n, arrays)
#define glGetSamplerParameterIuiv(sampler, pname, params) __dbc_gl_glGetSamplerParameterIuiv(sampler, pname, params)
#define glGetVertexAttribIiv(index, pname, params) __dbc_gl_glGetVertexAttribIiv(index, pname, params)
#define glBindImageTexture(unit, texture, level, layered, layer, access, format) __dbc_gl_glBindImageTexture(unit, texture, level, layered, layer, access, format)
#define glSampleCoverage(value, invert) __dbc_gl_glSampleCoverage(value, invert)
#define glLinkProgram(program) __dbc_gl_glLinkProgram(program)
#define glUniform3d(location, x, y, z) __dbc_gl_glUniform3d(location, x, y, z)
#define glDrawElementsInstancedBaseInstance(mode, count, type, indices, instancecount, baseinstance) __dbc_gl_glDrawElementsInstancedBaseInstance(mode, count, type, indices, instancecount, baseinstance)
#define glGetnUniformuiv(program, location, bufSize, params) __dbc_gl_glGetnUniformuiv(program, location, bufSize, params)
#define glLogicOp(opcode) __dbc_gl_glLogicOp(opcode)
#define glNormalP3ui(type, coords) __dbc_gl_glNormalP3ui(type, coords)
#define glSecondaryColorP3ui(type, color) __dbc_gl_glSecondaryColorP3ui(type, color)
#define glGetDoublei_v(target, index, data) __dbc_gl_glGetDoublei_v(target, index, data)
#define glTexSubImage1D(target, level, xoffset, width, format, type, pixels) __dbc_gl_glTexSubImage1D(target, level, xoffset, width, format, type, pixels)
#define glVertexAttrib4Nsv(index, v) __dbc_gl_glVertexAttrib4Nsv(index, v)
#define glColorP3uiv(type, color) __dbc_gl_glColorP3uiv(type, color)
#define glProgramUniform1ui(program, location, v0) __dbc_gl_glProgramUniform1ui(program, location, v0)
#define glProgramUniform2fv(program, location, count, value) __dbc_gl_glProgramUniform2fv(program, location, count, value)
#define glUniformMatrix4fv(location, count, transpose, value) __dbc_gl_glUniformMatrix4fv(location, count, transpose, value)
#define glVertexAttribI2uiv(index, v) __dbc_gl_glVertexAttribI2uiv(index, v)
#define glQueryCounter(id, target) __dbc_gl_glQueryCounter(id, target)
#define glGetAttribLocation(program, name) __dbc_gl_glGetAttribLocation(program, name)
#define glGetnMinmax(target, reset, format, type, bufSize, values) __dbc_gl_glGetnMinmax(target, reset, format, type, bufSize, values)
#define glGetActiveUniform(program, index, bufSize, length, size, type, name) __dbc_gl_glGetActiveUniform(program, index, bufSize, length, size, type, name)
#define glInvalidateTexImage(texture, level) __dbc_gl_glInvalidateTexImage(texture, level)
#define glDisableVertexArrayAttrib(vaobj, index) __dbc_gl_glDisableVertexArrayAttrib(vaobj, index)
#define glFlush() __dbc_gl_glFlush()
#define glBlendEquationSeparate(modeRGB, modeAlpha) __dbc_gl_glBlendEquationSeparate(modeRGB, modeAlpha)
#define glUniform2i(location, v0, v1) __dbc_gl_glUniform2i(location, v0, v1)
#define glProgramUniform3i(program, location, v0, v1, v2) __dbc_gl_glProgramUniform3i(program, location, v0, v1, v2)
#define glProgramUniformMatrix4x3dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4x3dv(program, location, count, transpose, value)
#define glNormalP3uiv(type, coords) __dbc_gl_glNormalP3uiv(type, coords)
#define glSecondaryColorP3uiv(type, color) __dbc_gl_glSecondaryColorP3uiv(type, color)
#define glProgramUniform1dv(program, location, count, value) __dbc_gl_glProgramUniform1dv(program, location, count, value)
#define glVertexArrayVertexBuffers(vaobj, first, count, buffers, offsets, strides) __dbc_gl_glVertexArrayVertexBuffers(vaobj, first, count, buffers, offsets, strides)
#define glPatchParameterfv(pname, values) __dbc_gl_glPatchParameterfv(pname, values)
#define glScissorIndexedv(index, v) __dbc_gl_glScissorIndexedv(index, v)
#define glFlushMappedBufferRange(target, offset, length) __dbc_gl_glFlushMappedBufferRange(target, offset, length)
#define glColorP4ui(type, color) __dbc_gl_glColorP4ui(type, color)
#define glDepthRangeArrayv(first, count, v) __dbc_gl_glDepthRangeArrayv(first, count, v)
#define glCopyTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, x, y, width, height) __dbc_gl_glCopyTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, x, y, width, height)
#define glObjectPtrLabel(ptr, length, label) __dbc_gl_glObjectPtrLabel(ptr, length, label)
#define glUniform3dv(location, count, value) __dbc_gl_glUniform3dv(location, count, value)
#define glInvalidateTexSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth) __dbc_gl_glInvalidateTexSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth)
#define glGetProgramiv(program, pname, params) __dbc_gl_glGetProgramiv(program, pname, params)
#define glEnableVertexAttribArray(index) __dbc_gl_glEnableVertexAttribArray(index)
#define glGetUniformSubroutineuiv(shadertype, location, params) __dbc_gl_glGetUniformSubroutineuiv(shadertype, location, params)
#define glGenProgramPipelines(n, pipelines) __dbc_gl_glGenProgramPipelines(n, pipelines)
#define glVertexAttribFormat(attribindex, size, type, normalized, relativeoffset) __dbc_gl_glVertexAttribFormat(attribindex, size, type, normalized, relativeoffset)
#define glPatchParameteri(pname, value) __dbc_gl_glPatchParameteri(pname, value)
#define glGetnUniformdv(program, location, bufSize, params) __dbc_gl_glGetnUniformdv(program, location, bufSize, params)
#define glVertexAttrib4Nub(index, x, y, z, w) __dbc_gl_glVertexAttrib4Nub(index, x, y, z, w)
#define glColorP4uiv(type, color) __dbc_gl_glColorP4uiv(type, color)
#define glVertexAttrib4f(index, x, y, z, w) __dbc_gl_glVertexAttrib4f(index, x, y, z, w)
#define glVertexAttribI3i(index, x, y, z) __dbc_gl_glVertexAttribI3i(index, x, y, z)
#define glTexStorage1D(target, levels, internalformat, width) __dbc_gl_glTexStorage1D(target, levels, internalformat, width)
#define glGetVertexAttribIuiv(index, pname, params) __dbc_gl_glGetVertexAttribIuiv(index, pname, params)
#define glDepthRangeIndexed(index, n, f) __dbc_gl_glDepthRangeIndexed(index, n, f)
#define glGetDoublev(pname, data) __dbc_gl_glGetDoublev(pname, data)
#define glCompressedTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data) __dbc_gl_glCompressedTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data)
#define glUniform3f(location, v0, v1, v2) __dbc_gl_glUniform3f(location, v0, v1, v2)
#define glUniform1iv(location, count, value) __dbc_gl_glUniform1iv(location, count, value)
#define glProgramUniformMatrix3dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3dv(program, location, count, transpose, value)
#define glVertexAttrib3fv(index, v) __dbc_gl_glVertexAttrib3fv(index, v)
#define glFramebufferTextureLayer(target, attachment, texture, level, layer) __dbc_gl_glFramebufferTextureLayer(target, attachment, texture, level, layer)
#define glGetUniformdv(program, location, params) __dbc_gl_glGetUniformdv(program, location, params)
#define glGetProgramInfoLog(program, bufSize, length, infoLog) __dbc_gl_glGetProgramInfoLog(program, bufSize, length, infoLog)
#define glEnablei(target, index) __dbc_gl_glEnablei(target, index)
#define glGenerateMipmap(target) __dbc_gl_glGenerateMipmap(target)
#define glProgramUniform2i(program, location, v0, v1) __dbc_gl_glProgramUniform2i(program, location, v0, v1)
#define glGetVertexAttribiv(index, pname, params) __dbc_gl_glGetVertexAttribiv(index, pname, params)
#define glUniformMatrix4x2dv(location, count, transpose, value) __dbc_gl_glUniformMatrix4x2dv(location, count, transpose, value)
#define glDrawArraysInstancedBaseInstance(mode, first, count, instancecount, baseinstance) __dbc_gl_glDrawArraysInstancedBaseInstance(mode, first, count, instancecount, baseinstance)
#define glProgramUniform3dv(program, location, count, value) __dbc_gl_glProgramUniform3dv(program, location, count, value)
#define glGetBooleani_v(target, index, data) __dbc_gl_glGetBooleani_v(target, index, data)
#define glTexParameterIiv(target, pname, params) __dbc_gl_glTexParameterIiv(target, pname, params)
#define glGetSamplerParameterfv(sampler, pname, params) __dbc_gl_glGetSamplerParameterfv(sampler, pname, params)
#define glProgramUniform1f(program, location, v0) __dbc_gl_glProgramUniform1f(program, location, v0)
#define glGetUniformfv(program, location, params) __dbc_gl_glGetUniformfv(program, location, params)
#define glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex) __dbc_gl_glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex)
#define glDisableVertexAttribArray(index) __dbc_gl_glDisableVertexAttribArray(index)
#define glProgramUniform3uiv(program, location, count, value) __dbc_gl_glProgramUniform3uiv(program, location, count, value)
#define glGetnPixelMapfv(map, bufSize, values) __dbc_gl_glGetnPixelMapfv(map, bufSize, values)
#define glProgramBinary(program, binaryFormat, binary, length) __dbc_gl_glProgramBinary(program, binaryFormat, binary, length)
#define glProgramUniform2uiv(program, location, count, value) __dbc_gl_glProgramUniform2uiv(program, location, count, value)
#define glProgramUniformMatrix4x3fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4x3fv(program, location, count, transpose, value)
#define glBindImageTextures(first, count, textures) __dbc_gl_glBindImageTextures(first, count, textures)
#define glWaitSync(sync, flags, timeout) __dbc_gl_glWaitSync(sync, flags, timeout)
#define glGetProgramInterfaceiv(program, programInterface, pname, params) __dbc_gl_glGetProgramInterfaceiv(program, programInterface, pname, params)
#define glIsBuffer(buffer) __dbc_gl_glIsBuffer(buffer)
#define glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data) __dbc_gl_glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data)
#define glUniformMatrix4x2fv(location, count, transpose, value) __dbc_gl_glUniformMatrix4x2fv(location, count, transpose, value)
#define glGetVertexAttribLdv(index, pname, params) __dbc_gl_glGetVertexAttribLdv(index, pname, params)
#define glGetnUniformfv(program, location, bufSize, params) __dbc_gl_glGetnUniformfv(program, location, bufSize, params)
#define glGetBooleanv(pname, data) __dbc_gl_glGetBooleanv(pname, data)
#define glUniform1ui(location, v0) __dbc_gl_glUniform1ui(location, v0)
#define glGetSamplerParameteriv(sampler, pname, params) __dbc_gl_glGetSamplerParameteriv(sampler, pname, params)
#define glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels) __dbc_gl_glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels)
#define glVertexAttrib1d(index, x) __dbc_gl_glVertexAttrib1d(index, x)
#define glTexStorage2D(target, levels, internalformat, width, height) __dbc_gl_glTexStorage2D(target, levels, internalformat, width, height)
#define glVertexAttribI1i(index, x) __dbc_gl_glVertexAttribI1i(index, x)
#define glGetActiveUniformBlockName(program, uniformBlockIndex, bufSize, length, uniformBlockName) __dbc_gl_glGetActiveUniformBlockName(program, uniformBlockIndex, bufSize, length, uniformBlockName)
#define glVertexAttribI3iv(index, v) __dbc_gl_glVertexAttribI3iv(index, v)
#define glBlendEquationSeparatei(buf, modeRGB, modeAlpha) __dbc_gl_glBlendEquationSeparatei(buf, modeRGB, modeAlpha)
#define glFlushMappedNamedBufferRange(buffer, offset, length) __dbc_gl_glFlushMappedNamedBufferRange(buffer, offset, length)
#define glGetQueryBufferObjecti64v(id, buffer, pname, offset) __dbc_gl_glGetQueryBufferObjecti64v(id, buffer, pname, offset)
#define glGenQueries(n, ids) __dbc_gl_glGenQueries(n, ids)
#define glUniform3fv(location, count, value) __dbc_gl_glUniform3fv(location, count, value)
#define glVertexAttrib4Nubv(index, v) __dbc_gl_glVertexAttrib4Nubv(index, v)
#define glMultiDrawElements(mode, count, type, indices, drawcount) __dbc_gl_glMultiDrawElements(mode, count, type, indices, drawcount)
#define glBufferData(target, size, data, usage) __dbc_gl_glBufferData(target, size, data, usage)
#define glDisablei(target, index) __dbc_gl_glDisablei(target, index)
#define glGetBufferParameteri64v(target, pname, params) __dbc_gl_glGetBufferParameteri64v(target, pname, params)
#define glGetError() __dbc_gl_glGetError()
#define glProgramUniform1fv(program, location, count, value) __dbc_gl_glProgramUniform1fv(program, location, count, value)
#define glProgramUniformMatrix3fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3fv(program, location, count, transpose, value)
#define glDrawElementsInstancedBaseVertexBaseInstance(mode, count, type, indices, instancecount, basevertex, baseinstance) __dbc_gl_glDrawElementsInstancedBaseVertexBaseInstance(mode, count, type, indices, instancecount, basevertex, baseinstance)
#define glGenerateTextureMipmap(texture) __dbc_gl_glGenerateTextureMipmap(texture)
#define glDrawElements(mode, count, type, indices) __dbc_gl_glDrawElements(mode, count, type, indices)
#define glGetnPixelMapuiv(map, bufSize, values) __dbc_gl_glGetnPixelMapuiv(map, bufSize, values)
#define glVertexAttribL2d(index, x, y) __dbc_gl_glVertexAttribL2d(index, x, y)
#define glProgramParameteri(program, pname, value) __dbc_gl_glProgramParameteri(program, pname, value)
#define glGetQueryBufferObjectiv(id, buffer, pname, offset) __dbc_gl_glGetQueryBufferObjectiv(id, buffer, pname, offset)
#define glUniform3uiv(location, count, value) __dbc_gl_glUniform3uiv(location, count, value)
#define glReleaseShaderCompiler() __dbc_gl_glReleaseShaderCompiler()
#define glGetBufferParameteriv(target, pname, params) __dbc_gl_glGetBufferParameteriv(target, pname, params)
#define glVertexAttribI3ui(index, x, y, z) __dbc_gl_glVertexAttribI3ui(index, x, y, z)
#define glGetActiveUniformBlockiv(program, uniformBlockIndex, pname, params) __dbc_gl_glGetActiveUniformBlockiv(program, uniformBlockIndex, pname, params)
#define glVertexAttribI1iv(index, v) __dbc_gl_glVertexAttribI1iv(index, v)
#define glMultiDrawElementsBaseVertex(mode, count, type, indices, drawcount, basevertex) __dbc_gl_glMultiDrawElementsBaseVertex(mode, count, type, indices, drawcount, basevertex)
#define glProgramUniform4d(program, location, v0, v1, v2, v3) __dbc_gl_glProgramUniform4d(program, location, v0, v1, v2, v3)
#define glPixelStoref(pname, param) __dbc_gl_glPixelStoref(pname, param)
#define glProgramUniform4uiv(program, location, count, value) __dbc_gl_glProgramUniform4uiv(program, location, count, value)
#define glCheckNamedFramebufferStatus(framebuffer, target) __dbc_gl_glCheckNamedFramebufferStatus(framebuffer, target)
#define glSampleMaski(maskNumber, mask) __dbc_gl_glSampleMaski(maskNumber, mask)
#define glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels) __dbc_gl_glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels)
#define glCreateShader(type) __dbc_gl_glCreateShader(type)
#define glVertexAttrib4fv(index, v) __dbc_gl_glVertexAttrib4fv(index, v)
#define glVertexAttribP3ui(index, type, normalized, value) __dbc_gl_glVertexAttribP3ui(index, type, normalized, value)
#define glUniformMatrix4x3dv(location, count, transpose, value) __dbc_gl_glUniformMatrix4x3dv(location, count, transpose, value)
#define glVertexP2uiv(type, value) __dbc_gl_glVertexP2uiv(type, value)
#define glUniform4iv(location, count, value) __dbc_gl_glUniform4iv(location, count, value)
#define glTexBuffer(target, internalformat, buffer) __dbc_gl_glTexBuffer(target, internalformat, buffer)
#define glPointParameterf(pname, param) __dbc_gl_glPointParameterf(pname, param)
#define glIsProgram(program) __dbc_gl_glIsProgram(program)
#define glClientWaitSync(sync, flags, timeout) __dbc_gl_glClientWaitSync(sync, flags, timeout)
#define glGetSubroutineUniformLocation(program, shadertype, name) __dbc_gl_glGetSubroutineUniformLocation(program, shadertype, name)
#define glVertexAttrib1dv(index, v) __dbc_gl_glVertexAttrib1dv(index, v)
#define glGetTextureParameterfv(texture, pname, params) __dbc_gl_glGetTextureParameterfv(texture, pname, params)
#define glVertexAttribL4dv(index, v) __dbc_gl_glVertexAttribL4dv(index, v)
#define glTextureParameterIiv(texture, pname, params) __dbc_gl_glTextureParameterIiv(texture, pname, params)
#define glPixelStorei(pname, param) __dbc_gl_glPixelStorei(pname, param)
#define glGetQueryBufferObjectui64v(id, buffer, pname, offset) __dbc_gl_glGetQueryBufferObjectui64v(id, buffer, pname, offset)
#define glGetTexImage(target, level, format, type, pixels) __dbc_gl_glGetTexImage(target, level, format, type, pixels)
#define glRenderbufferStorage(target, internalformat, width, height) __dbc_gl_glRenderbufferStorage(target, internalformat, width, height)
#define glGetMultisamplefv(pname, index, val) __dbc_gl_glGetMultisamplefv(pname, index, val)
#define glVertexP3ui(type, value) __dbc_gl_glVertexP3ui(type, value)
#define glDeleteProgram(program) __dbc_gl_glDeleteProgram(program)
#define glVertexAttribL2dv(index, v) __dbc_gl_glVertexAttribL2dv(index, v)
#define glTextureSubImage2D(texture, level, xoffset, yoffset, width, height, format, type, pixels) __dbc_gl_glTextureSubImage2D(texture, level, xoffset, yoffset, width, height, format, type, pixels)
#define glMapBufferRange(target, offset, length, access) __dbc_gl_glMapBufferRange(target, offset, length, access)
#define glHint(target, mode) __dbc_gl_glHint(target, mode)
#define glGetUniformiv(program, location, params) __dbc_gl_glGetUniformiv(program, location, params)
#define glUniformMatrix4x3fv(location, count, transpose, value) __dbc_gl_glUniformMatrix4x3fv(location, count, transpose, value)
#define glVertexAttribP3uiv(index, type, normalized, value) __dbc_gl_glVertexAttribP3uiv(index, type, normalized, value)
#define glCopyNamedBufferSubData(readBuffer, writeBuffer, readOffset, writeOffset, size) __dbc_gl_glCopyNamedBufferSubData(readBuffer, writeBuffer, readOffset, writeOffset, size)
#define glGetCompressedTextureImage(texture, level, bufSize, pixels) __dbc_gl_glGetCompressedTextureImage(texture, level, bufSize, pixels)
#define glGetSynciv(sync, pname, count, length, values) __dbc_gl_glGetSynciv(sync, pname, count, length, values)
#define glUniform4d(location, x, y, z, w) __dbc_gl_glUniform4d(location, x, y, z, w)
#define glClampColor(target, clamp) __dbc_gl_glClampColor(target, clamp)
#define glVertexP3uiv(type, value) __dbc_gl_glVertexP3uiv(type, value)
#define glNamedRenderbufferStorageMultisample(renderbuffer, samples, internalformat, width, height) __dbc_gl_glNamedRenderbufferStorageMultisample(renderbuffer, samples, internalformat, width, height)
#define glDeleteProgramPipelines(n, pipelines) __dbc_gl_glDeleteProgramPipelines(n, pipelines)
#define glVertexAttrib2dv(index, v) __dbc_gl_glVertexAttrib2dv(index, v)
#define glSamplerParameterIiv(sampler, pname, param) __dbc_gl_glSamplerParameterIiv(sampler, pname, param)
#define glBindAttribLocation(program, index, name) __dbc_gl_glBindAttribLocation(program, index, name)
#define glProgramUniformMatrix3x2dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3x2dv(program, location, count, transpose, value)
#define glGetQueryBufferObjectuiv(id, buffer, pname, offset) __dbc_gl_glGetQueryBufferObjectuiv(id, buffer, pname, offset)
#define glCreateShaderProgramv(type, count, strings) __dbc_gl_glCreateShaderProgramv(type, count, strings)
#define glTextureStorage2D(texture, levels, internalformat, width, height) __dbc_gl_glTextureStorage2D(texture, levels, internalformat, width, height)
#define glShaderSource(shader, count, string, length) __dbc_gl_glShaderSource(shader, count, string, length)
#define glVertexAttribI3uiv(index, v) __dbc_gl_glVertexAttribI3uiv(index, v)
#define glGetIntegeri_v(target, index, data) __dbc_gl_glGetIntegeri_v(target, index, data)
#define glUniform4ui(location, v0, v1, v2, v3) __dbc_gl_glUniform4ui(location, v0, v1, v2, v3)
#define glGetTexLevelParameterfv(target, level, pname, params) __dbc_gl_glGetTexLevelParameterfv(target, level, pname, params)
#define glVertexP4ui(type, value) __dbc_gl_glVertexP4ui(type, value)
#define glIsProgramPipeline(pipeline) __dbc_gl_glIsProgramPipeline(pipeline)
#define glVertexAttribP4ui(index, type, normalized, value) __dbc_gl_glVertexAttribP4ui(index, type, normalized, value)
#define glClipControl(origin, depth) __dbc_gl_glClipControl(origin, depth)
#define glTexImage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations) __dbc_gl_glTexImage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations)
#define glBlendEquationi(buf, mode) __dbc_gl_glBlendEquationi(buf, mode)
#define glGetTextureParameteriv(texture, pname, params) __dbc_gl_glGetTextureParameteriv(texture, pname, params)
#define glGetBufferPointerv(target, pname, params) __dbc_gl_glGetBufferPointerv(target, pname, params)
#define glFramebufferTexture(target, attachment, texture, level) __dbc_gl_glFramebufferTexture(target, attachment, texture, level)
#define glGetNamedBufferParameteri64v(buffer, pname, params) __dbc_gl_glGetNamedBufferParameteri64v(buffer, pname, params)
#define glTextureParameterIuiv(texture, pname, params) __dbc_gl_glTextureParameterIuiv(texture, pname, params)
#define glUniform4dv(location, count, value) __dbc_gl_glUniform4dv(location, count, value)
#define glUniformMatrix2dv(location, count, transpose, value) __dbc_gl_glUniformMatrix2dv(location, count, transpose, value)
#define glVertexAttrib1f(index, x) __dbc_gl_glVertexAttrib1f(index, x)
#define glProgramUniform4dv(program, location, count, value) __dbc_gl_glProgramUniform4dv(program, location, count, value)
#define glVertexP4uiv(type, value) __dbc_gl_glVertexP4uiv(type, value)
#define glGetTextureImage(texture, level, format, type, bufSize, pixels) __dbc_gl_glGetTextureImage(texture, level, format, type, bufSize, pixels)
#define glVertexArrayAttribBinding(vaobj, attribindex, bindingindex) __dbc_gl_glVertexArrayAttribBinding(vaobj, attribindex, bindingindex)
#define glBindProgramPipeline(pipeline) __dbc_gl_glBindProgramPipeline(pipeline)
#define glClear(mask) __dbc_gl_glClear(mask)
#define glGetQueryIndexediv(target, index, pname, params) __dbc_gl_glGetQueryIndexediv(target, index, pname, params)
#define glNamedFramebufferDrawBuffer(framebuffer, buf) __dbc_gl_glNamedFramebufferDrawBuffer(framebuffer, buf)
#define glIsQuery(id) __dbc_gl_glIsQuery(id)
#define glGetFramebufferAttachmentParameteriv(target, attachment, pname, params) __dbc_gl_glGetFramebufferAttachmentParameteriv(target, attachment, pname, params)
#define glRenderbufferStorageMultisample(target, samples, internalformat, width, height) __dbc_gl_glRenderbufferStorageMultisample(target, samples, internalformat, width, height)
#define glUniform1dv(location, count, value) __dbc_gl_glUniform1dv(location, count, value)
#define glPointParameterfv(pname, params) __dbc_gl_glPointParameterfv(pname, params)
#define glGetTexLevelParameteriv(target, level, pname, params) __dbc_gl_glGetTexLevelParameteriv(target, level, pname, params)
#define glVertexAttribI4bv(index, v) __dbc_gl_glVertexAttribI4bv(index, v)
#define glVertexAttribP4uiv(index, type, normalized, value) __dbc_gl_glVertexAttribP4uiv(index, type, normalized, value)
#define glGetCompressedTextureSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, bufSize, pixels) __dbc_gl_glGetCompressedTextureSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, bufSize, pixels)
#define glClearDepth(depth) __dbc_gl_glClearDepth(depth)
#define glUniform4f(location, v0, v1, v2, v3) __dbc_gl_glUniform4f(location, v0, v1, v2, v3)
#define glUniformSubroutinesuiv(shadertype, count, indices) __dbc_gl_glUniformSubroutinesuiv(shadertype, count, indices)
#define glGetNamedBufferParameteriv(buffer, pname, params) __dbc_gl_glGetNamedBufferParameteriv(buffer, pname, params)
#define glBindBuffer(target, buffer) __dbc_gl_glBindBuffer(target, buffer)
#define glFramebufferTexture1D(target, attachment, textarget, texture, level) __dbc_gl_glFramebufferTexture1D(target, attachment, textarget, texture, level)
#define glBlendFunci(buf, src, dst) __dbc_gl_glBlendFunci(buf, src, dst)
#define glUniformMatrix2fv(location, count, transpose, value) __dbc_gl_glUniformMatrix2fv(location, count, transpose, value)
#define glNamedBufferData(buffer, size, data, usage) __dbc_gl_glNamedBufferData(buffer, size, data, usage)
#define glNamedFramebufferDrawBuffers(framebuffer, n, bufs) __dbc_gl_glNamedFramebufferDrawBuffers(framebuffer, n, bufs)
#define glVertexArrayAttribFormat(vaobj, attribindex, size, type, normalized, relativeoffset) __dbc_gl_glVertexArrayAttribFormat(vaobj, attribindex, size, type, normalized, relativeoffset)
#define glBindRenderbuffer(target, renderbuffer) __dbc_gl_glBindRenderbuffer(target, renderbuffer)
#define glProgramUniform4iv(program, location, count, value) __dbc_gl_glProgramUniform4iv(program, location, count, value)
#define glGetShaderInfoLog(shader, bufSize, length, infoLog) __dbc_gl_glGetShaderInfoLog(shader, bufSize, length, infoLog)
#define glVertexAttrib2f(index, x, y) __dbc_gl_glVertexAttrib2f(index, x, y)
#define glTexBufferRange(target, internalformat, buffer, offset, size) __dbc_gl_glTexBufferRange(target, internalformat, buffer, offset, size)
#define glGetQueryObjecti64v(id, pname, params) __dbc_gl_glGetQueryObjecti64v(id, pname, params)
#define glBufferStorage(target, size, data, flags) __dbc_gl_glBufferStorage(target, size, data, flags)
#define glShaderStorageBlockBinding(program, storageBlockIndex, storageBlockBinding) __dbc_gl_glShaderStorageBlockBinding(program, storageBlockIndex, storageBlockBinding)
#define glDeleteQueries(n, ids) __dbc_gl_glDeleteQueries(n, ids)
#define glVertexAttrib4iv(index, v) __dbc_gl_glVertexAttrib4iv(index, v)
#define glSamplerParameterIuiv(sampler, pname, param) __dbc_gl_glSamplerParameterIuiv(sampler, pname, param)
#define glClearDepthf(d) __dbc_gl_glClearDepthf(d)
#define glProgramUniformMatrix3x2fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3x2fv(program, location, count, transpose, value)
#define glTextureParameterf(texture, pname, param) __dbc_gl_glTextureParameterf(texture, pname, param)
#define glCopyTexImage1D(target, level, internalformat, x, y, width, border) __dbc_gl_glCopyTexImage1D(target, level, internalformat, x, y, width, border)
#define glVertexAttribI4i(index, x, y, z, w) __dbc_gl_glVertexAttribI4i(index, x, y, z, w)
#define glDebugMessageInsert(source, type, id, severity, length, buf) __dbc_gl_glDebugMessageInsert(source, type, id, severity, length, buf)
#define glNamedFramebufferParameteri(framebuffer, pname, param) __dbc_gl_glNamedFramebufferParameteri(framebuffer, pname, param)
#define glTextureStorage2DMultisample(texture, samples, internalformat, width, height, fixedsamplelocations) __dbc_gl_glTextureStorage2DMultisample(texture, samples, internalformat, width, height, fixedsamplelocations)
#define glIsRenderbuffer(renderbuffer) __dbc_gl_glIsRenderbuffer(renderbuffer)
#define glProgramUniform4f(program, location, v0, v1, v2, v3) __dbc_gl_glProgramUniform4f(program, location, v0, v1, v2, v3)
#define glGetFloati_v(target, index, data) __dbc_gl_glGetFloati_v(target, index, data)
#define glGetBufferSubData(target, offset, size, data) __dbc_gl_glGetBufferSubData(target, offset, size, data)
#define glBindBufferBase(target, index, buffer) __dbc_gl_glBindBufferBase(target, index, buffer)
#define glVertexAttrib1fv(index, v) __dbc_gl_glVertexAttrib1fv(index, v)
#define glGetUniformuiv(program, location, params) __dbc_gl_glGetUniformuiv(program, location, params)
#define glGetShaderPrecisionFormat(shadertype, precisiontype, range, precision) __dbc_gl_glGetShaderPrecisionFormat(shadertype, precisiontype, range, precision)
#define glBlendFunc(sfactor, dfactor) __dbc_gl_glBlendFunc(sfactor, dfactor)
#define glGetIntegerv(pname, data) __dbc_gl_glGetIntegerv(pname, data)
#define glVertexAttribPointer(index, size, type, normalized, stride, pointer) __dbc_gl_glVertexAttribPointer(index, size, type, normalized, stride, pointer)
#define glVertexArrayAttribIFormat(vaobj, attribindex, size, type, relativeoffset) __dbc_gl_glVertexArrayAttribIFormat(vaobj, attribindex, size, type, relativeoffset)
#define glVertexAttribL3d(index, x, y, z) __dbc_gl_glVertexAttribL3d(index, x, y, z)
#define glCreateTextures(target, n, textures) __dbc_gl_glCreateTextures(target, n, textures)
#define glTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels) __dbc_gl_glTextureSubImage3D(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels)
#define glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels) __dbc_gl_glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels)
#define glGetTexParameterIiv(target, pname, params) __dbc_gl_glGetTexParameterIiv(target, pname, params)
#define glClearBufferData(target, internalformat, format, type, data) __dbc_gl_glClearBufferData(target, internalformat, format, type, data)
#define glVertexAttribLFormat(attribindex, size, type, relativeoffset) __dbc_gl_glVertexAttribLFormat(attribindex, size, type, relativeoffset)
#define glCopyBufferSubData(readTarget, writeTarget, readOffset, writeOffset, size) __dbc_gl_glCopyBufferSubData(readTarget, writeTarget, readOffset, writeOffset, size)
#define glGetTextureLevelParameterfv(texture, level, pname, params) __dbc_gl_glGetTextureLevelParameterfv(texture, level, pname, params)
#define glVertexAttrib4s(index, x, y, z, w) __dbc_gl_glVertexAttrib4s(index, x, y, z, w)
#define glCopyImageSubData(srcName, srcTarget, srcLevel, srcX, srcY, srcZ, dstName, dstTarget, dstLevel, dstX, dstY, dstZ, srcWidth, srcHeight, srcDepth) __dbc_gl_glCopyImageSubData(srcName, srcTarget, srcLevel, srcX, srcY, srcZ, dstName, dstTarget, dstLevel, dstX, dstY, dstZ, srcWidth, srcHeight, srcDepth)
#define glBindSampler(unit, sampler) __dbc_gl_glBindSampler(unit, sampler)
#define glUniformMatrix2x3dv(location, count, transpose, value) __dbc_gl_glUniformMatrix2x3dv(location, count, transpose, value)
#define glUnmapBuffer(target) __dbc_gl_glUnmapBuffer(target)
#define glAttachShader(program, shader) __dbc_gl_glAttachShader(program, shader)
#define glProgramUniform4ui(program, location, v0, v1, v2, v3) __dbc_gl_glProgramUniform4ui(program, location, v0, v1, v2, v3)
#define glGetQueryObjectiv(id, pname, params) __dbc_gl_glGetQueryObjectiv(id, pname, params)
#define glUniform4fv(location, count, value) __dbc_gl_glUniform4fv(location, count, value)
#define glPointParameteri(pname, param) __dbc_gl_glPointParameteri(pname, param)
#define glGetShaderSource(shader, bufSize, length, source) __dbc_gl_glGetShaderSource(shader, bufSize, length, source)
#define glGetNamedBufferPointerv(buffer, pname, params) __dbc_gl_glGetNamedBufferPointerv(buffer, pname, params)
#define glCreateTransformFeedbacks(n, ids) __dbc_gl_glCreateTransformFeedbacks(n, ids)
#define glFramebufferTexture2D(target, attachment, textarget, texture, level) __dbc_gl_glFramebufferTexture2D(target, attachment, textarget, texture, level)
#define glBindSamplers(first, count, samplers) __dbc_gl_glBindSamplers(first, count, samplers)
#define glNamedFramebufferTextureLayer(framebuffer, attachment, texture, level, layer) __dbc_gl_glNamedFramebufferTextureLayer(framebuffer, attachment, texture, level, layer)
#define glTextureParameterfv(texture, pname, param) __dbc_gl_glTextureParameterfv(texture, pname, param)
#define glReadBuffer(src) __dbc_gl_glReadBuffer(src)
#define glNamedFramebufferReadBuffer(framebuffer, src) __dbc_gl_glNamedFramebufferReadBuffer(framebuffer, src)
#define glVertexArrayAttribLFormat(vaobj, attribindex, size, type, relativeoffset) __dbc_gl_glVertexArrayAttribLFormat(vaobj, attribindex, size, type, relativeoffset)
#define glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha) __dbc_gl_glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha)
#define glCreateBuffers(n, buffers) __dbc_gl_glCreateBuffers(n, buffers)
#define glVertexAttrib2fv(index, v) __dbc_gl_glVertexAttrib2fv(index, v)
#define glClearNamedBufferData(buffer, internalformat, format, type, data) __dbc_gl_glClearNamedBufferData(buffer, internalformat, format, type, data)
#define glGetTextureSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, bufSize, pixels) __dbc_gl_glGetTextureSubImage(texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, bufSize, pixels)
#define glClearBufferSubData(target, internalformat, offset, size, format, type, data) __dbc_gl_glClearBufferSubData(target, internalformat, offset, size, format, type, data)
#define glUniformMatrix2x3fv(location, count, transpose, value) __dbc_gl_glUniformMatrix2x3fv(location, count, transpose, value)
#define glIsSampler(sampler) __dbc_gl_glIsSampler(sampler)
#define glCreateVertexArrays(n, arrays) __dbc_gl_glCreateVertexArrays(n, arrays)
#define glBeginConditionalRender(id, mode) __dbc_gl_glBeginConditionalRender(id, mode)
#define glDeleteRenderbuffers(n, renderbuffers) __dbc_gl_glDeleteRenderbuffers(n, renderbuffers)
#define glSamplerParameterf(sampler, pname, param) __dbc_gl_glSamplerParameterf(sampler, pname, param)
#define glProgramUniformMatrix3x4dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3x4dv(program, location, count, transpose, value)
#define glGetProgramPipelineInfoLog(pipeline, bufSize, length, infoLog) __dbc_gl_glGetProgramPipelineInfoLog(pipeline, bufSize, length, infoLog)
#define glNamedFramebufferRenderbuffer(framebuffer, attachment, renderbuffertarget, renderbuffer) __dbc_gl_glNamedFramebufferRenderbuffer(framebuffer, attachment, renderbuffertarget, renderbuffer)
#define glGetnColorTable(target, format, type, bufSize, table) __dbc_gl_glGetnColorTable(target, format, type, bufSize, table)
#define glFrontFace(mode) __dbc_gl_glFrontFace(mode)
#define glIsShader(shader) __dbc_gl_glIsShader(shader)
#define glVertexAttribI4iv(index, v) __dbc_gl_glVertexAttribI4iv(index, v)
#define glCompileShader(shader) __dbc_gl_glCompileShader(shader)
#define glGetInternalformati64v(target, internalformat, pname, count, params) __dbc_gl_glGetInternalformati64v(target, internalformat, pname, count, params)
#define glVertexAttribL3dv(index, v) __dbc_gl_glVertexAttribL3dv(index, v)
#define glCullFace(mode) __dbc_gl_glCullFace(mode)
#define glPointParameteriv(pname, params) __dbc_gl_glPointParameteriv(pname, params)
#define glUnmapNamedBuffer(buffer) __dbc_gl_glUnmapNamedBuffer(buffer)
#define glVertexAttribLPointer(index, size, type, stride, pointer) __dbc_gl_glVertexAttribLPointer(index, size, type, stride, pointer)
#define glUniform4i(location, v0, v1, v2, v3) __dbc_gl_glUniform4i(location, v0, v1, v2, v3)
#define glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter) __dbc_gl_glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter)
#define glProgramUniform4fv(program, location, count, value) __dbc_gl_glProgramUniform4fv(program, location, count, value)
#define glGetNamedBufferSubData(buffer, offset, size, data) __dbc_gl_glGetNamedBufferSubData(buffer, offset, size, data)
#define glCreateFramebuffers(n, framebuffers) __dbc_gl_glCreateFramebuffers(n, framebuffers)
#define glTextureStorage3D(texture, levels, internalformat, width, height, depth) __dbc_gl_glTextureStorage3D(texture, levels, internalformat, width, height, depth)
#define glSamplerParameterfv(sampler, pname, param) __dbc_gl_glSamplerParameterfv(sampler, pname, param)
#define glCopyTexImage2D(target, level, internalformat, x, y, width, height, border) __dbc_gl_glCopyTexImage2D(target, level, internalformat, x, y, width, height, border)
#define glGetTextureLevelParameteriv(texture, level, pname, params) __dbc_gl_glGetTextureLevelParameteriv(texture, level, pname, params)
#define glGetShaderiv(shader, pname, params) __dbc_gl_glGetShaderiv(shader, pname, params)
#define glReadnPixels(x, y, width, height, format, type, bufSize, data) __dbc_gl_glReadnPixels(x, y, width, height, format, type, bufSize, data)
#define glGetFloatv(pname, data) __dbc_gl_glGetFloatv(pname, data)
#define glGetTexParameterIuiv(target, pname, params) __dbc_gl_glGetTexParameterIuiv(target, pname, params)
#define glTextureParameteri(texture, pname, param) __dbc_gl_glTextureParameteri(texture, pname, param)
#define glCompressedTexImage1D(target, level, internalformat, width, border, imageSize, data) __dbc_gl_glCompressedTexImage1D(target, level, internalformat, width, border, imageSize, data)
#define glClearBufferfi(buffer, drawbuffer, depth, stencil) __dbc_gl_glClearBufferfi(buffer, drawbuffer, depth, stencil)
#define glIsSync(sync) __dbc_gl_glIsSync(sync)
#define glGetFramebufferParameteriv(target, pname, params) __dbc_gl_glGetFramebufferParameteriv(target, pname, params)
#define glBufferSubData(target, offset, size, data) __dbc_gl_glBufferSubData(target, offset, size, data)
#define glValidateProgram(program) __dbc_gl_glValidateProgram(program)
#define glVertexAttrib1s(index, x) __dbc_gl_glVertexAttrib1s(index, x)
#define glProgramUniformMatrix2dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2dv(program, location, count, transpose, value)
#define glReadPixels(x, y, width, height, format, type, pixels) __dbc_gl_glReadPixels(x, y, width, height, format, type, pixels)
#define glVertexAttribI4sv(index, v) __dbc_gl_glVertexAttribI4sv(index, v)
#define glGetInternalformativ(target, internalformat, pname, count, params) __dbc_gl_glGetInternalformativ(target, internalformat, pname, count, params)
#define glBindTexture(target, texture) __dbc_gl_glBindTexture(target, texture)
#define glUniform4uiv(location, count, value) __dbc_gl_glUniform4uiv(location, count, value)
#define glSamplerParameteri(sampler, pname, param) __dbc_gl_glSamplerParameteri(sampler, pname, param)
#define glGetQueryObjectui64v(id, pname, params) __dbc_gl_glGetQueryObjectui64v(id, pname, params)
#define glPauseTransformFeedback() __dbc_gl_glPauseTransformFeedback()
#define glUniformMatrix2x4dv(location, count, transpose, value) __dbc_gl_glUniformMatrix2x4dv(location, count, transpose, value)
#define glClearNamedBufferSubData(buffer, internalformat, offset, size, format, type, data) __dbc_gl_glClearNamedBufferSubData(buffer, internalformat, offset, size, format, type, data)
#define glVertexArrayBindingDivisor(vaobj, bindingindex, divisor) __dbc_gl_glVertexArrayBindingDivisor(vaobj, bindingindex, divisor)
#define glDeleteSamplers(count, samplers) __dbc_gl_glDeleteSamplers(count, samplers)
#define glValidateProgramPipeline(pipeline) __dbc_gl_glValidateProgramPipeline(pipeline)
#define glIsTexture(texture) __dbc_gl_glIsTexture(texture)
#define glGetFragDataIndex(program, name) __dbc_gl_glGetFragDataIndex(program, name)
#define glGetProgramPipelineiv(pipeline, pname, params) __dbc_gl_glGetProgramPipelineiv(pipeline, pname, params)
#define glNamedBufferStorage(buffer, size, data, flags) __dbc_gl_glNamedBufferStorage(buffer, size, data, flags)
#define glClearBufferfv(buffer, drawbuffer, value) __dbc_gl_glClearBufferfv(buffer, drawbuffer, value)
#define glGetnCompressedTexImage(target, lod, bufSize, pixels) __dbc_gl_glGetnCompressedTexImage(target, lod, bufSize, pixels)
#define glBindBufferRange(target, index, buffer, offset, size) __dbc_gl_glBindBufferRange(target, index, buffer, offset, size)
#define glSamplerParameteriv(sampler, pname, param) __dbc_gl_glSamplerParameteriv(sampler, pname, param)
#define glTexCoordP1ui(type, coords) __dbc_gl_glTexCoordP1ui(type, coords)
#define glCreateProgram() __dbc_gl_glCreateProgram()
#define glVertexAttrib4sv(index, v) __dbc_gl_glVertexAttrib4sv(index, v)
#define glProgramUniformMatrix3x4fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix3x4fv(program, location, count, transpose, value)
#define glProgramUniform4i(program, location, v0, v1, v2, v3) __dbc_gl_glProgramUniform4i(program, location, v0, v1, v2, v3)
#define glVertexAttribI4ubv(index, v) __dbc_gl_glVertexAttribI4ubv(index, v)
#define glUniformMatrix2x4fv(location, count, transpose, value) __dbc_gl_glUniformMatrix2x4fv(location, count, transpose, value)
#define glVertexAttribP1ui(index, type, normalized, value) __dbc_gl_glVertexAttribP1ui(index, type, normalized, value)
#define glBindTextureUnit(unit, texture) __dbc_gl_glBindTextureUnit(unit, texture)
#define glTexImage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations) __dbc_gl_glTexImage3DMultisample(target, samples, internalformat, width, height, depth, fixedsamplelocations)
#define glTextureParameteriv(texture, pname, param) __dbc_gl_glTextureParameteriv(texture, pname, param)
#define glDebugMessageCallback(callback, userParam) __dbc_gl_glDebugMessageCallback(callback, userParam)
#define glStencilFunc(func, ref, mask) __dbc_gl_glStencilFunc(func, ref, mask)
#define glClearBufferiv(buffer, drawbuffer, value) __dbc_gl_glClearBufferiv(buffer, drawbuffer, value)
#define glGetTransformFeedbackVarying(program, index, bufSize, length, size, type, name) __dbc_gl_glGetTransformFeedbackVarying(program, index, bufSize, length, size, type, name)
#define glTexCoordP1uiv(type, coords) __dbc_gl_glTexCoordP1uiv(type, coords)
#define glTextureView(texture, target, origtexture, internalformat, minlevel, numlevels, minlayer, numlayers) __dbc_gl_glTextureView(texture, target, origtexture, internalformat, minlevel, numlevels, minlayer, numlayers)
#define glVertexAttrib2s(index, x, y) __dbc_gl_glVertexAttrib2s(index, x, y)
#define glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding) __dbc_gl_glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding)
#define glDeleteShader(shader) __dbc_gl_glDeleteShader(shader)
#define glVertexBindingDivisor(bindingindex, divisor) __dbc_gl_glVertexBindingDivisor(bindingindex, divisor)
#define glGetTextureParameterIiv(texture, pname, params) __dbc_gl_glGetTextureParameterIiv(texture, pname, params)
#define glCreateProgramPipelines(n, pipelines) __dbc_gl_glCreateProgramPipelines(n, pipelines)
#define glBeginQuery(target, id) __dbc_gl_glBeginQuery(target, id)
#define glVertexAttrib1sv(index, v) __dbc_gl_glVertexAttrib1sv(index, v)
#define glGetGraphicsResetStatus() __dbc_gl_glGetGraphicsResetStatus()
#define glCopyTextureSubImage1D(texture, level, xoffset, x, y, width) __dbc_gl_glCopyTextureSubImage1D(texture, level, xoffset, x, y, width)
#define glGetFragDataLocation(program, name) __dbc_gl_glGetFragDataLocation(program, name)
#define glGetQueryObjectuiv(id, pname, params) __dbc_gl_glGetQueryObjectuiv(id, pname, params)
#define glTexCoordP2ui(type, coords) __dbc_gl_glTexCoordP2ui(type, coords)
#define glTextureStorage3DMultisample(texture, samples, internalformat, width, height, depth, fixedsamplelocations) __dbc_gl_glTextureStorage3DMultisample(texture, samples, internalformat, width, height, depth, fixedsamplelocations)
#define glProgramUniformMatrix2fv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2fv(program, location, count, transpose, value)
#define glUseProgram(program) __dbc_gl_glUseProgram(program)
#define glGetProgramResourceIndex(program, programInterface, name) __dbc_gl_glGetProgramResourceIndex(program, programInterface, name)
#define glVertexAttribP1uiv(index, type, normalized, value) __dbc_gl_glVertexAttribP1uiv(index, type, normalized, value)
#define glStencilFuncSeparate(face, func, ref, mask) __dbc_gl_glStencilFuncSeparate(face, func, ref, mask)
#define glVertexAttribI4ui(index, x, y, z, w) __dbc_gl_glVertexAttribI4ui(index, x, y, z, w)
#define glClearBufferuiv(buffer, drawbuffer, value) __dbc_gl_glClearBufferuiv(buffer, drawbuffer, value)
#define glGetNamedFramebufferAttachmentParameteriv(framebuffer, attachment, pname, params) __dbc_gl_glGetNamedFramebufferAttachmentParameteriv(framebuffer, attachment, pname, params)
#define glPointSize(size) __dbc_gl_glPointSize(size)
#define glCreateQueries(target, n, ids) __dbc_gl_glCreateQueries(target, n, ids)
#define glViewport(x, y, width, height) __dbc_gl_glViewport(x, y, width, height)
#define glTexCoordP2uiv(type, coords) __dbc_gl_glTexCoordP2uiv(type, coords)
#define glIsTransformFeedback(id) __dbc_gl_glIsTransformFeedback(id)
#define glBindTextures(first, count, textures) __dbc_gl_glBindTextures(first, count, textures)
#define glDeleteSync(sync) __dbc_gl_glDeleteSync(sync)
#define glNamedFramebufferTexture(framebuffer, attachment, texture, level) __dbc_gl_glNamedFramebufferTexture(framebuffer, attachment, texture, level)
#define glGetnConvolutionFilter(target, format, type, bufSize, image) __dbc_gl_glGetnConvolutionFilter(target, format, type, bufSize, image)
#define glTextureSubImage1D(texture, level, xoffset, width, format, type, pixels) __dbc_gl_glTextureSubImage1D(texture, level, xoffset, width, format, type, pixels)
#define glShaderBinary(count, shaders, binaryFormat, binary, length) __dbc_gl_glShaderBinary(count, shaders, binaryFormat, binary, length)
#define glGetTexParameterfv(target, pname, params) __dbc_gl_glGetTexParameterfv(target, pname, params)
#define glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data) __dbc_gl_glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data)
#define glCopyTexSubImage1D(target, level, xoffset, x, y, width) __dbc_gl_glCopyTexSubImage1D(target, level, xoffset, x, y, width)
#define glUseProgramStages(pipeline, stages, program) __dbc_gl_glUseProgramStages(pipeline, stages, program)
#define glVertexAttribL4d(index, x, y, z, w) __dbc_gl_glVertexAttribL4d(index, x, y, z, w)
#define glGetProgramResourceLocation(program, programInterface, name) __dbc_gl_glGetProgramResourceLocation(program, programInterface, name)
#define glClearColor(red, green, blue, alpha) __dbc_gl_glClearColor(red, green, blue, alpha)
#define glCheckFramebufferStatus(target) __dbc_gl_glCheckFramebufferStatus(target)
#define glTexImage1D(target, level, internalformat, width, border, format, type, pixels) __dbc_gl_glTexImage1D(target, level, internalformat, width, border, format, type, pixels)
#define glVertexAttribP2ui(index, type, normalized, value) __dbc_gl_glVertexAttribP2ui(index, type, normalized, value)
#define glTexCoordP3ui(type, coords) __dbc_gl_glTexCoordP3ui(type, coords)
#define glGetString(name) __dbc_gl_glGetString(name)
#define glUniformMatrix3dv(location, count, transpose, value) __dbc_gl_glUniformMatrix3dv(location, count, transpose, value)
#define glGetInteger64i_v(target, index, data) __dbc_gl_glGetInteger64i_v(target, index, data)
#define glMapNamedBuffer(buffer, access) __dbc_gl_glMapNamedBuffer(buffer, access)
#define glCreateRenderbuffers(n, renderbuffers) __dbc_gl_glCreateRenderbuffers(n, renderbuffers)
#define glBindTransformFeedback(target, id) __dbc_gl_glBindTransformFeedback(target, id)
#define glClearNamedFramebufferfi(framebuffer, buffer, drawbuffer, depth, stencil) __dbc_gl_glClearNamedFramebufferfi(framebuffer, buffer, drawbuffer, depth, stencil)
#define glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha) __dbc_gl_glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha)
#define glGetTextureParameterIuiv(texture, pname, params) __dbc_gl_glGetTextureParameterIuiv(texture, pname, params)
#define glDeleteTextures(n, textures) __dbc_gl_glDeleteTextures(n, textures)
#define glProgramUniformMatrix4dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix4dv(program, location, count, transpose, value)
#define glBeginQueryIndexed(target, index, id) __dbc_gl_glBeginQueryIndexed(target, index, id)
#define glViewportArrayv(first, count, v) __dbc_gl_glViewportArrayv(first, count, v)
#define glVertexArrayElementBuffer(vaobj, buffer) __dbc_gl_glVertexArrayElementBuffer(vaobj, buffer)
#define glGetTexParameteriv(target, pname, params) __dbc_gl_glGetTexParameteriv(target, pname, params)
#define glGetStringi(name, index) __dbc_gl_glGetStringi(name, index)
#define glTexCoordP3uiv(type, coords) __dbc_gl_glTexCoordP3uiv(type, coords)
#define glDebugMessageControl(source, type, severity, count, ids, enabled) __dbc_gl_glDebugMessageControl(source, type, severity, count, ids, enabled)
#define glVertexAttrib2d(index, x, y) __dbc_gl_glVertexAttrib2d(index, x, y)
#define glCreateSamplers(n, samplers) __dbc_gl_glCreateSamplers(n, samplers)
#define glGetProgramResourceLocationIndex(program, programInterface, name) __dbc_gl_glGetProgramResourceLocationIndex(program, programInterface, name)
#define glGetInteger64v(pname, data) __dbc_gl_glGetInteger64v(pname, data)
#define glMapBuffer(target, access) __dbc_gl_glMapBuffer(target, access)
#define glVertexAttribP2uiv(index, type, normalized, value) __dbc_gl_glVertexAttribP2uiv(index, type, normalized, value)
#define glUniformMatrix3fv(location, count, transpose, value) __dbc_gl_glUniformMatrix3fv(location, count, transpose, value)
#define glStencilMask(mask) __dbc_gl_glStencilMask(mask)
#define glVertexAttrib2sv(index, v) __dbc_gl_glVertexAttrib2sv(index, v)
#define glVertexAttrib4ubv(index, v) __dbc_gl_glVertexAttrib4ubv(index, v)
#define glIsVertexArray(array) __dbc_gl_glIsVertexArray(array)
#define glGetCompressedTexImage(target, level, img) __dbc_gl_glGetCompressedTexImage(target, level, img)
#define glBeginTransformFeedback(primitiveMode) __dbc_gl_glBeginTransformFeedback(primitiveMode)
#define glTexCoordP4ui(type, coords) __dbc_gl_glTexCoordP4ui(type, coords)
#define glNamedRenderbufferStorage(renderbuffer, internalformat, width, height) __dbc_gl_glNamedRenderbufferStorage(renderbuffer, internalformat, width, height)
#define glGetDebugMessageLog(count, bufSize, sources, types, ids, severities, lengths, messageLog) __dbc_gl_glGetDebugMessageLog(count, bufSize, sources, types, ids, severities, lengths, messageLog)
#define glGetNamedFramebufferParameteriv(framebuffer, pname, param) __dbc_gl_glGetNamedFramebufferParameteriv(framebuffer, pname, param)
#define glGetSubroutineIndex(program, shadertype, name) __dbc_gl_glGetSubroutineIndex(program, shadertype, name)
#define glBindBuffersBase(target, first, count, buffers) __dbc_gl_glBindBuffersBase(target, first, count, buffers)
#define glMapNamedBufferRange(buffer, offset, length, access) __dbc_gl_glMapNamedBufferRange(buffer, offset, length, access)
#define glGetQueryiv(target, pname, params) __dbc_gl_glGetQueryiv(target, pname, params)
#define glVertexP2ui(type, value) __dbc_gl_glVertexP2ui(type, value)
#define glClearNamedFramebufferfv(framebuffer, buffer, drawbuffer, value) __dbc_gl_glClearNamedFramebufferfv(framebuffer, buffer, drawbuffer, value)
#define glTextureStorage1D(texture, levels, internalformat, width) __dbc_gl_glTextureStorage1D(texture, levels, internalformat, width)
#define glBindVertexArray(array) __dbc_gl_glBindVertexArray(array)
#define glProgramUniformMatrix2x3dv(program, location, count, transpose, value) __dbc_gl_glProgramUniformMatrix2x3dv(program, location, count, transpose, value)
#define glNamedBufferSubData(buffer, offset, size, data) __dbc_gl_glNamedBufferSubData(buffer, offset, size, data)

#endif //DBC_LIBRARY_GL_STATIC
//end block 0

#endif //DBC_LIBRARY_GL_PRESENT

ErrorCode dbc_libLoadGL(DBCLoaderFunc nullable loadfunc);
void dbc_libUnloadGL(void);
bool dbc_libIsLoadedGL(void);
bool dbc_libIsAvailableGL(void);
DBCLibrary* dbc_libGetRawGL(void);

#endif //DBC_LIBRARY_GL_H
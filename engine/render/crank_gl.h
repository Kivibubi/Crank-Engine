// ============================================================
//  CRANK ENGINE - GL yukleyici (OpenGL 3.3 core)
//  Fonksiyon isaretcileri glXGetProcAddressARB ile cozulur.
// ============================================================
#pragma once
#include "crank_core.h"

namespace ckgl {

typedef unsigned GLenum; typedef unsigned GLuint; typedef unsigned GLbitfield;
typedef int GLint; typedef int GLsizei; typedef float GLfloat; typedef float GLclampf;
typedef unsigned char GLboolean; typedef unsigned char GLubyte; typedef char GLchar;
typedef ptrdiff_t GLsizeiptr; typedef ptrdiff_t GLintptr; typedef void GLvoid;

// --- sabitler (stabil ABI degerleri) ---
const GLenum GL_FALSE = 0, GL_TRUE = 1, GL_NONE = 0;
const GLenum GL_NO_ERROR = 0, GL_INVALID_ENUM = 0x0502, GL_INVALID_OPERATION = 0x0502 - 1;
const GLenum GL_BLEND = 0x0BE2, GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303;
const GLenum GL_ONE = 1, GL_ZERO = 0;
const GLenum GL_DEPTH_TEST = 0x0B71, GL_LEQUAL = 0x0203, GL_LESS = 0x0201;
const GLenum GL_CULL_FACE = 0x0B44, GL_BACK = 0x0405, GL_FRONT = 0x0404;
const GLenum GL_TRIANGLES = 0x0004, GL_TRIANGLE_STRIP = 0x0005, GL_LINES = 0x0001, GL_LINE_LOOP = 0x0002;
const GLenum GL_RGBA = 0x1908, GL_RGB = 0x1907, GL_BGRA = 0x80E1;
const GLenum GL_UNSIGNED_BYTE = 0x1401, GL_FLOAT = 0x1406, GL_UNSIGNED_SHORT = 0x1403, GL_UNSIGNED_INT = 0x1405;
const GLenum GL_TEXTURE_2D = 0x0DE1, GL_TEXTURE0 = 0x84C0, GL_TEXTURE1 = 0x84C1;
const GLenum GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800;
const GLenum GL_NEAREST = 0x2600, GL_LINEAR = 0x2601;
const GLenum GL_NEAREST_MIPMAP_NEAREST = 0x2700, GL_NEAREST_MIPMAP_LINEAR = 0x2702, GL_LINEAR_MIPMAP_LINEAR = 0x2703;
const GLenum GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803;
const GLenum GL_CLAMP_TO_EDGE = 0x812F, GL_REPEAT = 0x2901;
const GLenum GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER = 0x8893;
const GLenum GL_STATIC_DRAW = 0x88E4, GL_DYNAMIC_DRAW = 0x88E8, GL_STREAM_DRAW = 0x88E0;
const GLenum GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER = 0x8B31;
const GLenum GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82;
const GLenum GL_COLOR_BUFFER_BIT = 0x4000, GL_DEPTH_BUFFER_BIT = 0x0100;
const GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
const GLenum GL_SCISSOR_TEST = 0x0C11;
const GLenum GL_MULTISAMPLE = 0x809D;
const GLenum GL_FRONT_AND_BACK = 0x0408, GL_LINE = 0x1B01, GL_FILL = 0x1B02;
const GLenum GL_RGBA8 = 0x8058;
const GLenum GL_MAJOR_VERSION = 0x821B, GL_MINOR_VERSION = 0x821C;
const GLenum GL_CONTEXT_CORE_PROFILE_BIT = 0x00000001;
const GLenum GL_ACTIVE_TEXTURE = 0x84E0;

// --- fonksiyon isaretcileri ---
#define CK_GL_PF(ret, name, params) extern ret (*name) params
CK_GL_PF(void, glViewport, (GLint x, GLint y, GLsizei w, GLsizei h));
CK_GL_PF(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a));
CK_GL_PF(void, glClear, (GLbitfield bits));
CK_GL_PF(void, glEnable, (GLenum cap));
CK_GL_PF(void, glDisable, (GLenum cap));
CK_GL_PF(void, glBlendFunc, (GLenum s, GLenum d));
CK_GL_PF(void, glDepthFunc, (GLenum f));
CK_GL_PF(void, glDepthMask, (GLboolean f));
CK_GL_PF(void, glCullFace, (GLenum f));
CK_GL_PF(void, glFrontFace, (GLenum f));
CK_GL_PF(void, glPolygonMode, (GLenum face, GLenum mode));
CK_GL_PF(void, glLineWidth, (GLfloat w));
CK_GL_PF(void, glScissor, (GLint x, GLint y, GLsizei w, GLsizei h));
CK_GL_PF(const GLubyte*, glGetString, (GLenum name));
CK_GL_PF(GLenum, glGetError, ());
CK_GL_PF(void, glReadPixels, (GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void* data));
CK_GL_PF(void, glPixelStorei, (GLenum name, GLint v));
CK_GL_PF(void, glGetIntegerv, (GLenum name, GLint* v));
CK_GL_PF(void, glGenVertexArrays, (GLsizei n, GLuint* ids));
CK_GL_PF(void, glDeleteVertexArrays, (GLsizei n, const GLuint* ids));
CK_GL_PF(void, glBindVertexArray, (GLuint id));
CK_GL_PF(void, glGenBuffers, (GLsizei n, GLuint* ids));
CK_GL_PF(void, glDeleteBuffers, (GLsizei n, const GLuint* ids));
CK_GL_PF(void, glBindBuffer, (GLenum target, GLuint id));
CK_GL_PF(void, glBufferData, (GLenum target, GLsizeiptr size, const void* data, GLenum usage));
CK_GL_PF(void, glBufferSubData, (GLenum target, GLintptr offset, GLsizeiptr size, const void* data));
CK_GL_PF(void, glVertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void* ptr));
CK_GL_PF(void, glEnableVertexAttribArray, (GLuint index));
CK_GL_PF(GLuint, glCreateShader, (GLenum type));
CK_GL_PF(void, glShaderSource, (GLuint sh, GLsizei n, const GLchar** src, const GLint* len));
CK_GL_PF(void, glCompileShader, (GLuint sh));
CK_GL_PF(void, glGetShaderiv, (GLuint sh, GLenum name, GLint* v));
CK_GL_PF(void, glGetShaderInfoLog, (GLuint sh, GLsizei max, GLsizei* len, GLchar* log));
CK_GL_PF(void, glDeleteShader, (GLuint sh));
CK_GL_PF(GLuint, glCreateProgram, ());
CK_GL_PF(void, glAttachShader, (GLuint prg, GLuint sh));
CK_GL_PF(void, glLinkProgram, (GLuint prg));
CK_GL_PF(void, glGetProgramiv, (GLuint prg, GLenum name, GLint* v));
CK_GL_PF(void, glGetProgramInfoLog, (GLuint prg, GLsizei max, GLsizei* len, GLchar* log));
CK_GL_PF(void, glDeleteProgram, (GLuint prg));
CK_GL_PF(void, glUseProgram, (GLuint prg));
CK_GL_PF(GLint, glGetUniformLocation, (GLuint prg, const GLchar* name));
CK_GL_PF(void, glUniform1f, (GLint loc, GLfloat v));
CK_GL_PF(void, glUniform2f, (GLint loc, GLfloat a, GLfloat b));
CK_GL_PF(void, glUniform3f, (GLint loc, GLfloat a, GLfloat b, GLfloat c));
CK_GL_PF(void, glUniform4f, (GLint loc, GLfloat a, GLfloat b, GLfloat c, GLfloat d));
CK_GL_PF(void, glUniform1i, (GLint loc, GLint v));
CK_GL_PF(void, glUniform3fv, (GLint loc, GLsizei n, const GLfloat* v));
CK_GL_PF(void, glUniform4fv, (GLint loc, GLsizei n, const GLfloat* v));
CK_GL_PF(void, glUniformMatrix4fv, (GLint loc, GLsizei n, GLboolean trans, const GLfloat* v));
CK_GL_PF(void, glGenTextures, (GLsizei n, GLuint* ids));
CK_GL_PF(void, glDeleteTextures, (GLsizei n, const GLuint* ids));
CK_GL_PF(void, glBindTexture, (GLenum target, GLuint id));
CK_GL_PF(void, glTexImage2D, (GLenum target, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void* data));
CK_GL_PF(void, glTexSubImage2D, (GLenum target, GLint level, GLint xo, GLint yo, GLsizei w, GLsizei h, GLenum fmt, GLenum type, const void* data));
CK_GL_PF(void, glTexParameteri, (GLenum target, GLenum name, GLint v));
CK_GL_PF(void, glActiveTexture, (GLenum unit));
CK_GL_PF(void, glGenerateMipmap, (GLenum target));
CK_GL_PF(void, glGetTexImage, (GLenum target, GLint level, GLenum fmt, GLenum type, void* data));
CK_GL_PF(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count));
CK_GL_PF(void, glDrawElements, (GLenum mode, GLsizei count, GLenum type, const void* indices));
#undef CK_GL_PF

// proc: glXGetProcAddressARB benzeri cozucu; fallback: nullptr (dlsym kullanilir)
bool glLoad(void* (*proc)(const char*));
std::string glVersionString();

} // namespace ckgl

#ifndef __glad_h_
#define __glad_h_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#define NOGDI
#define __gl_h_
#define __gl_h
#endif

#include <KHR/khrplatform.h>
#include <stddef.h>

#ifdef _WIN32
#undef NOGDI
#endif

#ifndef GLAD_GL_VERSION_3_3
#define GLAD_GL_VERSION_3_3
#endif

#define GLAD_VERSION_MAJOR(version) (version >> 16)
#define GLAD_VERSION_MINOR(version) (version & 0xFFFF)

typedef void* (*GLADloadproc)(const char *name);

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef signed char GLbyte;
typedef short GLshort;
typedef int GLint;
typedef unsigned char GLubyte;
typedef unsigned short GLushort;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef float GLfloat;
typedef float GLclampf;
typedef double GLdouble;
typedef double GLclampd;
typedef char GLchar;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_STENCIL_BUFFER_BIT 0x00000400

#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_TRIANGLE_FAN 0x0006
#define GL_LINES 0x0001
#define GL_LINE_STRIP 0x0003
#define GL_POINTS 0x0000

#define GL_FLOAT 0x1406
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_SHORT 0x1403
#define GL_UNSIGNED_INT 0x1405
#define GL_BYTE 0x1400
#define GL_SHORT 0x1402
#define GL_INT 0x1404

#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_STREAM_DRAW 0x88E0

#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_VERSION 0x1F02
#define GL_MAJOR_VERSION 0x821B
#define GL_MINOR_VERSION 0x821C

typedef GLvoid (APIENTRY *GLAD_GL_PFNGLVIEWPORTPROC)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLCLEARCOLORPROC)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLCLEARPROC)(GLbitfield mask);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDRAWARRAYSPROC)(GLenum mode, GLint first, GLsizei count);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDRAWELEMENTSPROC)(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGENVERTEXARRAYSPROC)(GLsizei n, GLuint *arrays);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLBINDVERTEXARRAYPROC)(GLuint array);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDELETEVERTEXARRAYSPROC)(GLsizei n, const GLuint *arrays);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGENBUFFERSPROC)(GLsizei n, GLuint *buffers);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLBINDBUFFERPROC)(GLenum target, GLuint buffer);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDELETEBUFFERSPROC)(GLsizei n, const GLuint *buffers);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLBUFFERDATAPROC)(GLenum target, GLsizeiptr size, const GLvoid *data, GLenum usage);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLVERTEXATTRIBPOINTERPROC)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const GLvoid *pointer);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint index);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDISABLEVERTEXATTRIBARRAYPROC)(GLuint index);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUSEPROGRAMPROC)(GLuint program);
typedef GLuint (APIENTRY *GLAD_GL_PFNGLCREATEPROGRAMPROC)(void);
typedef GLuint (APIENTRY *GLAD_GL_PFNGLCREATESHADERPROC)(GLenum type);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLSHADERSOURCEPROC)(GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLCOMPILESHADERPROC)(GLuint shader);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLATTACHSHADERPROC)(GLuint program, GLuint shader);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLLINKPROGRAMPROC)(GLuint program);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDELETEPROGRAMPROC)(GLuint program);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLDELETESHADERPROC)(GLuint shader);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGETSHADERIVPROC)(GLuint shader, GLenum pname, GLint *params);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGETPROGRAMIVPROC)(GLuint program, GLenum pname, GLint *params);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGETSHADERINFOLOGPROC)(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGETPROGRAMINFOLOGPROC)(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef GLint (APIENTRY *GLAD_GL_PFNGLGETUNIFORMLOCATIONPROC)(GLuint program, const GLchar *name);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORM1FPROC)(GLint location, GLfloat v0);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORM2FPROC)(GLint location, GLfloat v0, GLfloat v1);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORM3FPROC)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORM4FPROC)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORM1IPROC)(GLint location, GLint v0);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLUNIFORMMATRIX4FVPROC)(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef const GLubyte* (APIENTRY *GLAD_GL_PFNGLGETSTRINGPROC)(GLenum name);
typedef GLvoid (APIENTRY *GLAD_GL_PFNGLGETINTEGERVPROC)(GLenum pname, GLint *data);

#define GLAD_VERSION_MAJOR(version) (version >> 16)
#define GLAD_VERSION_MINOR(version) (version & 0xFFFF)

extern GLAD_GL_PFNGLVIEWPORTPROC glViewport;
extern GLAD_GL_PFNGLCLEARCOLORPROC glClearColor;
extern GLAD_GL_PFNGLCLEARPROC glClear;
extern GLAD_GL_PFNGLDRAWARRAYSPROC glDrawArrays;
extern GLAD_GL_PFNGLDRAWELEMENTSPROC glDrawElements;
extern GLAD_GL_PFNGLGENVERTEXARRAYSPROC glGenVertexArrays;
extern GLAD_GL_PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
extern GLAD_GL_PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays;
extern GLAD_GL_PFNGLGENBUFFERSPROC glGenBuffers;
extern GLAD_GL_PFNGLBINDBUFFERPROC glBindBuffer;
extern GLAD_GL_PFNGLDELETEBUFFERSPROC glDeleteBuffers;
extern GLAD_GL_PFNGLBUFFERDATAPROC glBufferData;
extern GLAD_GL_PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
extern GLAD_GL_PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
extern GLAD_GL_PFNGLDISABLEVERTEXATTRIBARRAYPROC glDisableVertexAttribArray;
extern GLAD_GL_PFNGLUSEPROGRAMPROC glUseProgram;
extern GLAD_GL_PFNGLCREATEPROGRAMPROC glCreateProgram;
extern GLAD_GL_PFNGLCREATESHADERPROC glCreateShader;
extern GLAD_GL_PFNGLSHADERSOURCEPROC glShaderSource;
extern GLAD_GL_PFNGLCOMPILESHADERPROC glCompileShader;
extern GLAD_GL_PFNGLATTACHSHADERPROC glAttachShader;
extern GLAD_GL_PFNGLLINKPROGRAMPROC glLinkProgram;
extern GLAD_GL_PFNGLDELETEPROGRAMPROC glDeleteProgram;
extern GLAD_GL_PFNGLDELETESHADERPROC glDeleteShader;
extern GLAD_GL_PFNGLGETSHADERIVPROC glGetShaderiv;
extern GLAD_GL_PFNGLGETPROGRAMIVPROC glGetProgramiv;
extern GLAD_GL_PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
extern GLAD_GL_PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
extern GLAD_GL_PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
extern GLAD_GL_PFNGLUNIFORM1FPROC glUniform1f;
extern GLAD_GL_PFNGLUNIFORM2FPROC glUniform2f;
extern GLAD_GL_PFNGLUNIFORM3FPROC glUniform3f;
extern GLAD_GL_PFNGLUNIFORM4FPROC glUniform4f;
extern GLAD_GL_PFNGLUNIFORM1IPROC glUniform1i;
extern GLAD_GL_PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
extern GLAD_GL_PFNGLGETSTRINGPROC glGetString;
extern GLAD_GL_PFNGLGETINTEGERVPROC glGetIntegerv;

int gladLoadGL(GLADloadproc load);
int gladLoadGLLoader(GLADloadproc load);

#ifdef __cplusplus
}
#endif

#endif


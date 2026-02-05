#include <glad/glad.h>
#include <string.h>
#include <stddef.h>

static int find_extensionsGL(void);
static int find_coreGL(GLADloadproc load);

static GLint GLAD_GL_VERSION_MAJOR;
static GLint GLAD_GL_VERSION_MINOR;

static int GLAD_GL_VERSION_3_3_FLAG = 0;

GLAD_GL_PFNGLVIEWPORTPROC glViewport = NULL;
GLAD_GL_PFNGLCLEARCOLORPROC glClearColor = NULL;
GLAD_GL_PFNGLCLEARPROC glClear = NULL;
GLAD_GL_PFNGLDRAWARRAYSPROC glDrawArrays = NULL;
GLAD_GL_PFNGLDRAWELEMENTSPROC glDrawElements = NULL;
GLAD_GL_PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = NULL;
GLAD_GL_PFNGLBINDVERTEXARRAYPROC glBindVertexArray = NULL;
GLAD_GL_PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = NULL;
GLAD_GL_PFNGLGENBUFFERSPROC glGenBuffers = NULL;
GLAD_GL_PFNGLBINDBUFFERPROC glBindBuffer = NULL;
GLAD_GL_PFNGLDELETEBUFFERSPROC glDeleteBuffers = NULL;
GLAD_GL_PFNGLBUFFERDATAPROC glBufferData = NULL;
GLAD_GL_PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = NULL;
GLAD_GL_PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = NULL;
GLAD_GL_PFNGLDISABLEVERTEXATTRIBARRAYPROC glDisableVertexAttribArray = NULL;
GLAD_GL_PFNGLUSEPROGRAMPROC glUseProgram = NULL;
GLAD_GL_PFNGLCREATEPROGRAMPROC glCreateProgram = NULL;
GLAD_GL_PFNGLCREATESHADERPROC glCreateShader = NULL;
GLAD_GL_PFNGLSHADERSOURCEPROC glShaderSource = NULL;
GLAD_GL_PFNGLCOMPILESHADERPROC glCompileShader = NULL;
GLAD_GL_PFNGLATTACHSHADERPROC glAttachShader = NULL;
GLAD_GL_PFNGLLINKPROGRAMPROC glLinkProgram = NULL;
GLAD_GL_PFNGLDELETEPROGRAMPROC glDeleteProgram = NULL;
GLAD_GL_PFNGLDELETESHADERPROC glDeleteShader = NULL;
GLAD_GL_PFNGLGETSHADERIVPROC glGetShaderiv = NULL;
GLAD_GL_PFNGLGETPROGRAMIVPROC glGetProgramiv = NULL;
GLAD_GL_PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = NULL;
GLAD_GL_PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = NULL;
GLAD_GL_PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = NULL;
GLAD_GL_PFNGLUNIFORM1FPROC glUniform1f = NULL;
GLAD_GL_PFNGLUNIFORM2FPROC glUniform2f = NULL;
GLAD_GL_PFNGLUNIFORM3FPROC glUniform3f = NULL;
GLAD_GL_PFNGLUNIFORM4FPROC glUniform4f = NULL;
GLAD_GL_PFNGLUNIFORM1IPROC glUniform1i = NULL;
GLAD_GL_PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv = NULL;
GLAD_GL_PFNGLGETSTRINGPROC glGetString = NULL;
GLAD_GL_PFNGLGETINTEGERVPROC glGetIntegerv = NULL;

static int find_extensionsGL(void) {
    return 1;
}

static int find_coreGL(GLADloadproc load) {
    int major, minor;

    if(glGetString == NULL || glGetIntegerv == NULL) return 0;
    if(glGetString(GL_VERSION) == NULL) return 0;

    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);

    GLAD_GL_VERSION_MAJOR = (GLint)major;
    GLAD_GL_VERSION_MINOR = (GLint)minor;

    if(GLAD_GL_VERSION_MAJOR < 3) return 0;
    if(GLAD_GL_VERSION_MAJOR == 3 && GLAD_GL_VERSION_MINOR < 3) return 0;

    GLAD_GL_VERSION_3_3_FLAG = (major == 3 && minor >= 3) || major > 3;
    return GLAD_GL_VERSION_3_3_FLAG;
}

int gladLoadGL(GLADloadproc load) {
    if(load == NULL) return 0;

    glGetString = (GLAD_GL_PFNGLGETSTRINGPROC)load("glGetString");
    if(glGetString == NULL) return 0;

    glGetIntegerv = (GLAD_GL_PFNGLGETINTEGERVPROC)load("glGetIntegerv");
    if(glGetIntegerv == NULL) return 0;

    if(!find_coreGL(load)) return 0;

    glViewport = (GLAD_GL_PFNGLVIEWPORTPROC)load("glViewport");
    glClearColor = (GLAD_GL_PFNGLCLEARCOLORPROC)load("glClearColor");
    glClear = (GLAD_GL_PFNGLCLEARPROC)load("glClear");
    glDrawArrays = (GLAD_GL_PFNGLDRAWARRAYSPROC)load("glDrawArrays");
    glDrawElements = (GLAD_GL_PFNGLDRAWELEMENTSPROC)load("glDrawElements");
    glGenVertexArrays = (GLAD_GL_PFNGLGENVERTEXARRAYSPROC)load("glGenVertexArrays");
    glBindVertexArray = (GLAD_GL_PFNGLBINDVERTEXARRAYPROC)load("glBindVertexArray");
    glDeleteVertexArrays = (GLAD_GL_PFNGLDELETEVERTEXARRAYSPROC)load("glDeleteVertexArrays");
    glGenBuffers = (GLAD_GL_PFNGLGENBUFFERSPROC)load("glGenBuffers");
    glBindBuffer = (GLAD_GL_PFNGLBINDBUFFERPROC)load("glBindBuffer");
    glDeleteBuffers = (GLAD_GL_PFNGLDELETEBUFFERSPROC)load("glDeleteBuffers");
    glBufferData = (GLAD_GL_PFNGLBUFFERDATAPROC)load("glBufferData");
    glVertexAttribPointer = (GLAD_GL_PFNGLVERTEXATTRIBPOINTERPROC)load("glVertexAttribPointer");
    glEnableVertexAttribArray = (GLAD_GL_PFNGLENABLEVERTEXATTRIBARRAYPROC)load("glEnableVertexAttribArray");
    glDisableVertexAttribArray = (GLAD_GL_PFNGLDISABLEVERTEXATTRIBARRAYPROC)load("glDisableVertexAttribArray");
    glUseProgram = (GLAD_GL_PFNGLUSEPROGRAMPROC)load("glUseProgram");
    glCreateProgram = (GLAD_GL_PFNGLCREATEPROGRAMPROC)load("glCreateProgram");
    glCreateShader = (GLAD_GL_PFNGLCREATESHADERPROC)load("glCreateShader");
    glShaderSource = (GLAD_GL_PFNGLSHADERSOURCEPROC)load("glShaderSource");
    glCompileShader = (GLAD_GL_PFNGLCOMPILESHADERPROC)load("glCompileShader");
    glAttachShader = (GLAD_GL_PFNGLATTACHSHADERPROC)load("glAttachShader");
    glLinkProgram = (GLAD_GL_PFNGLLINKPROGRAMPROC)load("glLinkProgram");
    glDeleteProgram = (GLAD_GL_PFNGLDELETEPROGRAMPROC)load("glDeleteProgram");
    glDeleteShader = (GLAD_GL_PFNGLDELETESHADERPROC)load("glDeleteShader");
    glGetShaderiv = (GLAD_GL_PFNGLGETSHADERIVPROC)load("glGetShaderiv");
    glGetProgramiv = (GLAD_GL_PFNGLGETPROGRAMIVPROC)load("glGetProgramiv");
    glGetShaderInfoLog = (GLAD_GL_PFNGLGETSHADERINFOLOGPROC)load("glGetShaderInfoLog");
    glGetProgramInfoLog = (GLAD_GL_PFNGLGETPROGRAMINFOLOGPROC)load("glGetProgramInfoLog");
    glGetUniformLocation = (GLAD_GL_PFNGLGETUNIFORMLOCATIONPROC)load("glGetUniformLocation");
    glUniform1f = (GLAD_GL_PFNGLUNIFORM1FPROC)load("glUniform1f");
    glUniform2f = (GLAD_GL_PFNGLUNIFORM2FPROC)load("glUniform2f");
    glUniform3f = (GLAD_GL_PFNGLUNIFORM3FPROC)load("glUniform3f");
    glUniform4f = (GLAD_GL_PFNGLUNIFORM4FPROC)load("glUniform4f");
    glUniform1i = (GLAD_GL_PFNGLUNIFORM1IPROC)load("glUniform1i");
    glUniformMatrix4fv = (GLAD_GL_PFNGLUNIFORMMATRIX4FVPROC)load("glUniformMatrix4fv");

    if(!find_extensionsGL()) return 0;

    return 1;
}

int gladLoadGLLoader(GLADloadproc load) {
    return gladLoadGL(load);
}


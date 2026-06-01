#include <glad/glad.h>
#include <string.h>
#include <stddef.h>

#ifndef GLAD_IMPL_UTIL_C_
#define GLAD_IMPL_UTIL_C_
static int glad_string_not_empty(const char *str) { return str != NULL && str[0] != '\0'; }
static int glad_internal_has_extension(const char *exts, size_t exts_len, size_t ext_len, const char *ext) {
    const char *cur = exts, *next;
    while ((next = (const char*)memchr(cur, ' ', exts_len))) {
        if ((size_t)(next - cur) == ext_len && memcmp(cur, ext, ext_len) == 0) return 1;
        exts_len -= (size_t)(next - cur) + 1;
        cur = next + 1;
    }
    return exts_len == ext_len && memcmp(cur, ext, ext_len) == 0;
}
#endif

int GLAD_GL_VERSION_3_3 = 0;

PFNGLATTACHSHADERPROC glad_glAttachShader = NULL;
PFNGLBINDBUFFERPROC glad_glBindBuffer = NULL;
PFNGLBINDVERTEXARRAYPROC glad_glBindVertexArray = NULL;
PFNGLBLENDFUNCPROC glad_glBlendFunc = NULL;
PFNGLBUFFERDATAPROC glad_glBufferData = NULL;
PFNGLCLEARPROC glad_glClear = NULL;
PFNGLCLEARCOLORPROC glad_glClearColor = NULL;
PFNGLCOMPILESHADERPROC glad_glCompileShader = NULL;
PFNGLCREATEPROGRAMPROC glad_glCreateProgram = NULL;
PFNGLCREATESHADERPROC glad_glCreateShader = NULL;
PFNGLDELETEBUFFERSPROC glad_glDeleteBuffers = NULL;
PFNGLDELETEPROGRAMPROC glad_glDeleteProgram = NULL;
PFNGLDELETESHADERPROC glad_glDeleteShader = NULL;
PFNGLDELETEVERTEXARRAYSPROC glad_glDeleteVertexArrays = NULL;
PFNGLDRAWARRAYSPROC glad_glDrawArrays = NULL;
PFNGLENABLEPROC glad_glEnable = NULL;
PFNGLENABLEVERTEXATTRIBARRAYPROC glad_glEnableVertexAttribArray = NULL;
PFNGLGENBUFFERSPROC glad_glGenBuffers = NULL;
PFNGLGENVERTEXARRAYSPROC glad_glGenVertexArrays = NULL;
PFNGLGETSTRINGPROC glad_glGetString = NULL;
PFNGLGETUNIFORMLOCATIONPROC glad_glGetUniformLocation = NULL;
PFNGLGETSHADERIVPROC glad_glGetShaderiv = NULL;
PFNGLGETSHADERINFOLOGPROC glad_glGetShaderInfoLog = NULL;
PFNGLGETPROGRAMIVPROC glad_glGetProgramiv = NULL;
PFNGLGETPROGRAMINFOLOGPROC glad_glGetProgramInfoLog = NULL;
PFNGLLINKPROGRAMPROC glad_glLinkProgram = NULL;
PFNGLSHADERSOURCEPROC glad_glShaderSource = NULL;
PFNGLUNIFORM1IPROC glad_glUniform1i = NULL;
PFNGLUNIFORM1FPROC glad_glUniform1f = NULL;
PFNGLUNIFORM2FVPROC glad_glUniform2fv = NULL;
PFNGLUNIFORM3FVPROC glad_glUniform3fv = NULL;
PFNGLUNIFORM4FVPROC glad_glUniform4fv = NULL;
PFNGLUNIFORMMATRIX4FVPROC glad_glUniformMatrix4fv = NULL;
PFNGLUSEPROGRAMPROC glad_glUseProgram = NULL;
PFNGLVERTEXATTRIBPOINTERPROC glad_glVertexAttribPointer = NULL;
PFNGLVIEWPORTPROC glad_glViewport = NULL;

static GLADloadproc glad_loader = NULL;

static void glad_load_GL_VERSION_3_3(void) {
#define LOAD(name) glad_##name = (void*)glad_loader(#name)
    LOAD(glAttachShader);
    LOAD(glBindBuffer);
    LOAD(glBindVertexArray);
    LOAD(glBlendFunc);
    LOAD(glBufferData);
    LOAD(glClear);
    LOAD(glClearColor);
    LOAD(glCompileShader);
    LOAD(glCreateProgram);
    LOAD(glCreateShader);
    LOAD(glDeleteBuffers);
    LOAD(glDeleteProgram);
    LOAD(glDeleteShader);
    LOAD(glDeleteVertexArrays);
    LOAD(glDrawArrays);
    LOAD(glEnable);
    LOAD(glEnableVertexAttribArray);
    LOAD(glGenBuffers);
    LOAD(glGenVertexArrays);
    LOAD(glGetString);
    LOAD(glGetUniformLocation);
    LOAD(glGetShaderiv);
    LOAD(glGetShaderInfoLog);
    LOAD(glGetProgramiv);
    LOAD(glGetProgramInfoLog);
    LOAD(glLinkProgram);
    LOAD(glShaderSource);
    LOAD(glUniform1i);
    LOAD(glUniform1f);
    LOAD(glUniform2fv);
    LOAD(glUniform3fv);
    LOAD(glUniform4fv);
    LOAD(glUniformMatrix4fv);
    LOAD(glUseProgram);
    LOAD(glVertexAttribPointer);
    LOAD(glViewport);
#undef LOAD
}

int gladLoadGLLoader(GLADloadproc load) {
    glad_loader = load;
    glad_glGetString = (PFNGLGETSTRINGPROC)load("glGetString");
    if (!glad_glGetString) return 0;
    const char* version = (const char*)glad_glGetString(GL_VERSION);
    if (!version) return 0;
    int major = version[0] - '0';
    int minor = version[2] - '0';
    if (major > 3 || (major == 3 && minor >= 3)) {
        GLAD_GL_VERSION_3_3 = 1;
        glad_load_GL_VERSION_3_3();
    }
    return GLAD_GL_VERSION_3_3;
}

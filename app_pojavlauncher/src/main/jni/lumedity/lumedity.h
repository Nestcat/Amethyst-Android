#ifndef LUMEDITY_H
#define LUMEDITY_H

#include <EGL/egl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef __eglMustCastToProperFunctionPointerType
(*LumedityGetProcAddress)(const char *name);

typedef EGLBoolean (*LumedityEGLGetConfigAttrib)(
        EGLDisplay display,
        EGLConfig config,
        EGLint attribute,
        EGLint* value
);

typedef EGLBoolean (*LumedityEGLQuerySurface)(
        EGLDisplay display,
        EGLSurface surface,
        EGLint attribute,
        EGLint* value
);

void lumedity_on_gl_context_current(
        EGLDisplay display,
        EGLConfig config,
        EGLSurface surface,
        EGLContext context,
        LumedityGetProcAddress get_proc_address,
        LumedityEGLGetConfigAttrib get_config_attrib,
        LumedityEGLQuerySurface query_surface
);

#ifdef __cplusplus
}
#endif

#endif

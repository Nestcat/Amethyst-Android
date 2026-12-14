#ifndef LUMEDITY_H
#define LUMEDITY_H

#include <EGL/egl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef __eglMustCastToProperFunctionPointerType
(*LumedityGetProcAddress)(const char *name);

void lumedity_on_gl_context_current(
        EGLContext context,
        LumedityGetProcAddress get_proc_address
);

#ifdef __cplusplus
}
#endif

#endif

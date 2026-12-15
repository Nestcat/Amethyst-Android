#ifndef LUMEDITY_GL_H
#define LUMEDITY_GL_H

#include <stdbool.h>

#include "lumedity.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char* name;
    void* address;
    bool available;
} LumedityGLFunction;

bool lumedity_gl_resolve(
        LumedityGetProcAddress resolver,
        LumedityGLFunction* function
);

#ifdef __cplusplus
}
#endif

#endif

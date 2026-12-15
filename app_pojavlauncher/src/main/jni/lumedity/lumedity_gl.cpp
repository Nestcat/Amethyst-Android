#include "lumedity_gl.h"

extern "C" {

bool lumedity_gl_resolve(
        LumedityGetProcAddress resolver,
        LumedityGLFunction* function) {

    if (resolver == nullptr || function == nullptr ||
        function->name == nullptr) {
        return false;
    }

    function->address = nullptr;
    function->available = false;

    __eglMustCastToProperFunctionPointerType proc =
            resolver(function->name);

    if (proc == nullptr) {
        return false;
    }

    function->address = reinterpret_cast<void*>(proc);
    function->available = true;

    return true;
}

}

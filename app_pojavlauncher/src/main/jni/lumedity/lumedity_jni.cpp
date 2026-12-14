#include <jni.h>
#include <EGL/egl.h>
#include <android/log.h>

#include "lumedity.h"

#define LUMEDITY_TAG "Lumedity"

#if defined(__aarch64__)
#define LUMEDITY_ABI "arm64-v8a"
#elif defined(__arm__)
#define LUMEDITY_ABI "armeabi-v7a"
#elif defined(__x86_64__)
#define LUMEDITY_ABI "x86_64"
#elif defined(__i386__)
#define LUMEDITY_ABI "x86"
#else
#define LUMEDITY_ABI "unknown"
#endif

extern "C" {

void lumedity_on_gl_context_current(
        EGLContext context,
        LumedityGetProcAddress get_proc_address) {

    if (context == EGL_NO_CONTEXT || get_proc_address == nullptr) {
        return;
    }

    __eglMustCastToProperFunctionPointerType glGetStringFunc =
            get_proc_address("glGetString");

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "GL context received: %p | glGetString: %s",
            (void *) context,
            glGetStringFunc != nullptr ? "available" : "unavailable"
    );
}

JNIEXPORT jstring JNICALL
Java_net_kdt_pojavlaunch_utils_Lumedity_nativeGetVersion(
        JNIEnv *env, jclass clazz) {
    return env->NewStringUTF("0.1.0");
}

JNIEXPORT jstring JNICALL
Java_net_kdt_pojavlaunch_utils_Lumedity_nativeGetAbi(
        JNIEnv *env, jclass clazz) {
    return env->NewStringUTF(LUMEDITY_ABI);
}

}

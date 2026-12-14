#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <android/log.h>

#include "lumedity.h"

#define LUMEDITY_TAG "Lumedity"
#define LUMEDITY_VERSION "0.2.0"
#define LUMEDITY_GL_NUM_EXTENSIONS 0x821D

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

typedef const GLubyte* (*LumedityGlGetString)(GLenum);
typedef void (*LumedityGlGetIntegerv)(GLenum, GLint*);
typedef const GLubyte* (*LumedityGlGetStringi)(GLenum, GLuint);

static const char* safe_gl_string(
        LumedityGlGetString function,
        GLenum name) {
    if (function == nullptr) {
        return "unavailable";
    }

    const GLubyte* value = function(name);
    return value != nullptr
            ? reinterpret_cast<const char*>(value)
            : "unavailable";
}

extern "C" {

void lumedity_on_gl_context_current(
        EGLContext context,
        LumedityGetProcAddress get_proc_address) {

    if (context == EGL_NO_CONTEXT || get_proc_address == nullptr) {
        __android_log_print(
                ANDROID_LOG_WARN, LUMEDITY_TAG,
                "Invalid GL context or procedure resolver");
        return;
    }

    LumedityGlGetString glGetString =
            reinterpret_cast<LumedityGlGetString>(
                    get_proc_address("glGetString"));

    if (glGetString == nullptr) {
        __android_log_print(
                ANDROID_LOG_ERROR, LUMEDITY_TAG,
                "glGetString unavailable");
        return;
    }

    LumedityGlGetIntegerv glGetIntegerv =
            reinterpret_cast<LumedityGlGetIntegerv>(
                    get_proc_address("glGetIntegerv"));

    LumedityGlGetStringi glGetStringi =
            reinterpret_cast<LumedityGlGetStringi>(
                    get_proc_address("glGetStringi"));

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== LUMEDITY GPU REPORT ==========");

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "EGL context: %p", (void*) context);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_VENDOR: %s",
            safe_gl_string(glGetString, GL_VENDOR));

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_RENDERER: %s",
            safe_gl_string(glGetString, GL_RENDERER));

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_VERSION: %s",
            safe_gl_string(glGetString, GL_VERSION));

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GLSL_VERSION: %s",
            safe_gl_string(glGetString, GL_SHADING_LANGUAGE_VERSION));

    if (glGetIntegerv != nullptr && glGetStringi != nullptr) {
        GLint extensionCount = 0;
        glGetIntegerv(LUMEDITY_GL_NUM_EXTENSIONS, &extensionCount);

        if (extensionCount >= 0 && extensionCount <= 10000) {
            __android_log_print(
                    ANDROID_LOG_INFO, LUMEDITY_TAG,
                    "GL_EXTENSION_COUNT: %d", extensionCount);
        } else {
            __android_log_print(
                    ANDROID_LOG_WARN, LUMEDITY_TAG,
                    "GL_EXTENSION_COUNT: invalid value (%d)",
                    extensionCount);
        }
    } else {
        __android_log_print(
                ANDROID_LOG_INFO, LUMEDITY_TAG,
                "GL_EXTENSION_COUNT: unavailable (glGetStringi or glGetIntegerv missing)");
    }

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== END GPU REPORT ==========");
}

JNIEXPORT jstring JNICALL
Java_net_kdt_pojavlaunch_utils_Lumedity_nativeGetVersion(
        JNIEnv *env, jclass clazz) {
    return env->NewStringUTF(LUMEDITY_VERSION);
}

JNIEXPORT jstring JNICALL
Java_net_kdt_pojavlaunch_utils_Lumedity_nativeGetAbi(
        JNIEnv *env, jclass clazz) {
    return env->NewStringUTF(LUMEDITY_ABI);
}

}

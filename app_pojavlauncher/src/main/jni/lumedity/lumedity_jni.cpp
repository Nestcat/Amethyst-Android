#include <jni.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cstdio>

#include "lumedity.h"
#include "lumedity_gl.h"

#define LUMEDITY_TAG "Lumedity"
#define LUMEDITY_VERSION "0.6.0"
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
    if (function == nullptr) return "unavailable";

    const GLubyte* value = function(name);
    return value != nullptr
            ? reinterpret_cast<const char*>(value)
            : "unavailable";
}


static bool validate_gl_string(
        LumedityGlGetString function,
        GLenum name) {

    if (function == nullptr) {
        return false;
    }

    const GLubyte* value = function(name);

    return value != nullptr && value[0] != '\0';
}

static const char* classify_api(const char* version) {
    if (version == nullptr || version[0] == '\0') {
        return "UNKNOWN";
    }

    if (__builtin_strstr(version, "OpenGL ES") != nullptr) {
        return "OPENGL_ES";
    }

    if (__builtin_strstr(version, "MobileGlues") != nullptr) {
        return "MOBILEGLUES_DESKTOP_COMPATIBILITY";
    }

    return "OPENGL_DESKTOP_OR_OTHER";
}

static bool has_extension(
        LumedityGlGetStringi getStringi,
        GLint count,
        const char* target) {

    if (getStringi == nullptr || target == nullptr) {
        return false;
    }

    for (GLint i = 0; i < count; i++) {
        const GLubyte* ext =
                getStringi(GL_EXTENSIONS, static_cast<GLuint>(i));

        if (ext != nullptr &&
            __builtin_strcmp(
                    reinterpret_cast<const char*>(ext),
                    target) == 0) {
            return true;
        }
    }

    return false;
}

static void log_capability(
        LumedityGlGetStringi getStringi,
        GLint count,
        const char* name,
        const char* extension) {

    const bool found =
            has_extension(getStringi, count, extension);

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "CAPABILITY: %s = %s (extension: %s)",
            name,
            found ? "EXTENSION_FOUND" : "NOT_CONFIRMED",
            extension);
}

static void log_api_version(
        const char* version) {

    int major = 0;
    int minor = 0;

    if (version == nullptr ||
        __builtin_strstr(version, "MobileGlues") == nullptr ||
        std::sscanf(version, "%d.%d", &major, &minor) != 2) {

        __android_log_print(
                ANDROID_LOG_INFO,
                LUMEDITY_TAG,
                "API_VERSION_STATUS: UNAVAILABLE_OR_UNRECOGNIZED");
        return;
    }

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "REPORTED_API_VERSION: %d.%d",
            major, minor);

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "API_VERSION_SOURCE: MobileGlues GL_VERSION string");

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "API_VERSION_WARNING: Reported version does not prove native GPU feature support");
}

static void log_egl_config_attribute(
        LumedityEGLGetConfigAttrib get_config_attrib,
        EGLDisplay display,
        EGLConfig config,
        const char* name,
        EGLint attribute) {

    if (get_config_attrib == nullptr ||
        display == EGL_NO_DISPLAY ||
        config == nullptr) {

        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "EGL_CONFIG: %s=UNAVAILABLE",
                name);
        return;
    }

    EGLint value = 0;

    if (get_config_attrib(
            display, config, attribute, &value) == EGL_TRUE) {

        __android_log_print(
                ANDROID_LOG_INFO,
                LUMEDITY_TAG,
                "EGL_CONFIG: %s=%d STATUS=REPORTED",
                name, value);
    } else {
        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "EGL_CONFIG: %s=QUERY_FAILED",
                name);
    }
}

static void log_egl_surface_dimension(
        LumedityEGLQuerySurface query_surface,
        EGLDisplay display,
        EGLSurface surface,
        const char* name,
        EGLint attribute) {

    if (query_surface == nullptr ||
        display == EGL_NO_DISPLAY ||
        surface == EGL_NO_SURFACE) {

        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "EGL_SURFACE: %s=UNAVAILABLE",
                name);
        return;
    }

    EGLint value = 0;

    if (query_surface(
            display, surface, attribute, &value) == EGL_TRUE) {

        __android_log_print(
                ANDROID_LOG_INFO,
                LUMEDITY_TAG,
                "EGL_SURFACE: %s=%d STATUS=REPORTED",
                name, value);
    } else {
        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "EGL_SURFACE: %s=QUERY_FAILED",
                name);
    }
}

enum {
    LUMEDITY_GL_MAX_TEXTURE_SIZE = 0x0D33,
    LUMEDITY_GL_MAX_CUBE_MAP_TEXTURE_SIZE = 0x851C,
    LUMEDITY_GL_MAX_RENDERBUFFER_SIZE = 0x84E8,
    LUMEDITY_GL_MAX_VIEWPORT_DIMS = 0x0D3A,
    LUMEDITY_GL_MAX_VERTEX_ATTRIBS = 0x8869,
    LUMEDITY_GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS = 0x8B4D,
    LUMEDITY_GL_MAX_TEXTURE_IMAGE_UNITS = 0x8872,
    LUMEDITY_GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS = 0x8B4C
};

static void log_limit_value(
        const char* name,
        GLint value,
        bool allowZero) {

    bool valid = allowZero ? value >= 0 : value > 0;

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "GL_LIMIT: %s=%d STATUS=%s",
            name,
            value,
            valid ? "REPORTED" : "OUT_OF_RANGE");
}

static void log_hardware_limits(
        LumedityGlGetIntegerv getIntegerv) {

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "========== OPENGL HARDWARE LIMITS ==========");

    if (getIntegerv == nullptr) {
        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "GL_LIMIT_STATUS: glGetIntegerv UNAVAILABLE");
        return;
    }

    GLint value = -1;

    getIntegerv(LUMEDITY_GL_MAX_TEXTURE_SIZE, &value);
    log_limit_value("MAX_TEXTURE_SIZE", value, false);

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_CUBE_MAP_TEXTURE_SIZE, &value);
    log_limit_value("MAX_CUBE_MAP_TEXTURE_SIZE", value, false);

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_RENDERBUFFER_SIZE, &value);
    log_limit_value("MAX_RENDERBUFFER_SIZE", value, false);

    GLint viewport[2] = {-1, -1};
    getIntegerv(LUMEDITY_GL_MAX_VIEWPORT_DIMS, viewport);

    bool viewportValid = viewport[0] > 0 && viewport[1] > 0;

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "GL_LIMIT: MAX_VIEWPORT_DIMS=%dx%d STATUS=%s",
            viewport[0],
            viewport[1],
            viewportValid ? "REPORTED" : "OUT_OF_RANGE");

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_VERTEX_ATTRIBS, &value);
    log_limit_value("MAX_VERTEX_ATTRIBS", value, false);

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &value);
    log_limit_value("MAX_COMBINED_TEXTURE_IMAGE_UNITS", value, false);

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_TEXTURE_IMAGE_UNITS, &value);
    log_limit_value("MAX_TEXTURE_IMAGE_UNITS", value, false);

    value = -1;
    getIntegerv(LUMEDITY_GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &value);
    log_limit_value("MAX_VERTEX_TEXTURE_IMAGE_UNITS", value, true);
}

extern "C" {

void lumedity_on_gl_context_current(
        EGLDisplay display,
        EGLConfig config,
        EGLSurface surface,
        EGLContext context,
        LumedityGetProcAddress get_proc_address,
        LumedityEGLGetConfigAttrib get_config_attrib,
        LumedityEGLQuerySurface query_surface) {

    if (context == EGL_NO_CONTEXT || get_proc_address == nullptr) {
        __android_log_print(
                ANDROID_LOG_WARN, LUMEDITY_TAG,
                "Invalid GL context or procedure resolver");
        return;
    }

    if (get_config_attrib == nullptr || query_surface == nullptr) {
        __android_log_print(
                ANDROID_LOG_WARN,
                LUMEDITY_TAG,
                "EGL inspection functions unavailable");
    }

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "========== EGL RUNTIME INSPECTION ==========");

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "RED_SIZE", EGL_RED_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "GREEN_SIZE", EGL_GREEN_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "BLUE_SIZE", EGL_BLUE_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "ALPHA_SIZE", EGL_ALPHA_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "DEPTH_SIZE", EGL_DEPTH_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "STENCIL_SIZE", EGL_STENCIL_SIZE);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "SAMPLE_BUFFERS", EGL_SAMPLE_BUFFERS);

    log_egl_config_attribute(
            get_config_attrib, display, config,
            "SAMPLES", EGL_SAMPLES);

    log_egl_surface_dimension(
            query_surface, display, surface,
            "WIDTH", EGL_WIDTH);

    log_egl_surface_dimension(
            query_surface, display, surface,
            "HEIGHT", EGL_HEIGHT);

    __android_log_print(
            ANDROID_LOG_INFO,
            LUMEDITY_TAG,
            "========== END EGL INSPECTION ==========");

    LumedityGLFunction glGetStringFunction = {
            "glGetString", nullptr, false
    };

    LumedityGLFunction glGetIntegervFunction = {
            "glGetIntegerv", nullptr, false
    };

    LumedityGLFunction glGetStringiFunction = {
            "glGetStringi", nullptr, false
    };

    lumedity_gl_resolve(get_proc_address, &glGetStringFunction);
    lumedity_gl_resolve(get_proc_address, &glGetIntegervFunction);
    lumedity_gl_resolve(get_proc_address, &glGetStringiFunction);

    LumedityGlGetString glGetString =
            reinterpret_cast<LumedityGlGetString>(
                    glGetStringFunction.address);

    LumedityGlGetIntegerv glGetIntegerv =
            reinterpret_cast<LumedityGlGetIntegerv>(
                    glGetIntegervFunction.address);

    LumedityGlGetStringi glGetStringi =
            reinterpret_cast<LumedityGlGetStringi>(
                    glGetStringiFunction.address);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_FUNCTION_RESOLVER: glGetString=%s, glGetIntegerv=%s, glGetStringi=%s",
            glGetStringFunction.available ? "AVAILABLE" : "UNAVAILABLE",
            glGetIntegervFunction.available ? "AVAILABLE" : "UNAVAILABLE",
            glGetStringiFunction.available ? "AVAILABLE" : "UNAVAILABLE");

    if (glGetString == nullptr) {
        __android_log_print(
                ANDROID_LOG_ERROR, LUMEDITY_TAG,
                "glGetString unavailable");
        return;
    }

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== LUMEDITY GPU REPORT ==========");

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "LUMEDITY_VERSION: %s", LUMEDITY_VERSION);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "EGL context: %p", (void*) context);

    const char* glVendor =
            safe_gl_string(glGetString, GL_VENDOR);
    const char* glRenderer =
            safe_gl_string(glGetString, GL_RENDERER);
    const char* glVersion =
            safe_gl_string(glGetString, GL_VERSION);
    const char* glslVersion =
            safe_gl_string(
                    glGetString,
                    GL_SHADING_LANGUAGE_VERSION);

    bool vendorValid =
            glVendor[0] != '\0' &&
            __builtin_strcmp(glVendor, "unavailable") != 0;
    bool rendererValid =
            glRenderer[0] != '\0' &&
            __builtin_strcmp(glRenderer, "unavailable") != 0;
    bool versionValid =
            glVersion[0] != '\0' &&
            __builtin_strcmp(glVersion, "unavailable") != 0;
    bool glslValid =
            glslVersion[0] != '\0' &&
            __builtin_strcmp(glslVersion, "unavailable") != 0;

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_STRING_VALIDATION: VENDOR=%s RENDERER=%s VERSION=%s GLSL=%s",
            vendorValid ? "VALID" : "INVALID",
            rendererValid ? "VALID" : "INVALID",
            versionValid ? "VALID" : "INVALID",
            glslValid ? "VALID" : "INVALID");

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_VENDOR: %s", glVendor);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_RENDERER: %s", glRenderer);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_VERSION: %s", glVersion);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GLSL_VERSION: %s", glslVersion);

    log_hardware_limits(glGetIntegerv);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "API_CLASS: %s",
            classify_api(glVersion));

    GLint extensionCount = -1;

    if (glGetIntegerv != nullptr && glGetStringi != nullptr) {
        glGetIntegerv(
                LUMEDITY_GL_NUM_EXTENSIONS,
                &extensionCount);
    }

    if (extensionCount < 0 || extensionCount > 10000 ||
        glGetStringi == nullptr) {

        __android_log_print(
                ANDROID_LOG_WARN, LUMEDITY_TAG,
                "Extension enumeration unavailable");

        __android_log_print(
                ANDROID_LOG_INFO, LUMEDITY_TAG,
                "========== END GPU REPORT ==========");
        return;
    }

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_EXTENSION_COUNT: %d", extensionCount);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== EXTENSION LIST ==========");

    int countMG = 0;
    int countARB = 0;
    int countEXT = 0;
    int countOES = 0;
    int countKHR = 0;
    int countOTHER = 0;
    int validExtensionCount = 0;
    int invalidExtensionCount = 0;

    for (GLint i = 0; i < extensionCount; i++) {
        const GLubyte* ext =
                glGetStringi(
                        GL_EXTENSIONS,
                        static_cast<GLuint>(i));

        if (ext != nullptr && ext[0] != '\0') {
            validExtensionCount++;

            const char* name =
                    reinterpret_cast<const char*>(ext);

            if (__builtin_strncmp(name, "GL_MG_", 6) == 0) {
                countMG++;
            } else if (__builtin_strncmp(name, "GL_ARB_", 7) == 0) {
                countARB++;
            } else if (__builtin_strncmp(name, "GL_EXT_", 7) == 0) {
                countEXT++;
            } else if (__builtin_strncmp(name, "GL_OES_", 7) == 0) {
                countOES++;
            } else if (__builtin_strncmp(name, "GL_KHR_", 7) == 0) {
                countKHR++;
            } else {
                countOTHER++;
            }

            __android_log_print(
                    ANDROID_LOG_INFO,
                    LUMEDITY_TAG,
                    "GL_EXTENSION[%d]: %s",
                    i,
                    name);
        } else {
            invalidExtensionCount++;
        }
    }

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_EXTENSION_VALIDATION: VALID=%d INVALID=%d EXPECTED=%d",
            validExtensionCount,
            invalidExtensionCount,
            extensionCount);

    bool extensionValidationPassed =
            (validExtensionCount + invalidExtensionCount == extensionCount) &&
            (invalidExtensionCount == 0);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "GL_EXTENSION_VALIDATION_STATUS: %s",
            extensionValidationPassed ? "PASSED" : "PARTIAL_OR_FAILED");

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== EXTENSION CLASSIFICATION ==========");

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "EXTENSION_CATEGORY_COUNTS: MG=%d ARB=%d EXT=%d OES=%d KHR=%d OTHER=%d",
            countMG, countARB, countEXT,
            countOES, countKHR, countOTHER);

    __android_log_print(
            ANDROID_LOG_INFO, LUMEDITY_TAG,
            "========== GPU CAPABILITIES ==========");

    log_api_version(glVersion);


    log_capability(
            glGetStringi, extensionCount,
            "Anisotropic Texture Filtering",
            "GL_EXT_texture_filter_anisotropic");

    log_capability(
            glGetStringi, extensionCount,
            "Texture Compression S3TC",
            "GL_EXT_texture_compression_s3tc");

    log_capability(
            glGetStringi, extensionCount,
            "Texture Compression ETC",
            "GL_OES_compressed_ETC1_RGB8_texture");

    log_capability(
            glGetStringi, extensionCount,
            "Float Texture",
            "GL_OES_texture_float");

    log_capability(
            glGetStringi, extensionCount,
            "Half Float Texture",
            "GL_OES_texture_half_float");

    log_capability(
            glGetStringi, extensionCount,
            "Float Color Buffer",
            "GL_EXT_color_buffer_float");

    log_capability(
            glGetStringi, extensionCount,
            "Half Float Color Buffer",
            "GL_EXT_color_buffer_half_float");

    log_capability(
            glGetStringi, extensionCount,
            "Debug Output",
            "GL_KHR_debug");

    log_capability(
            glGetStringi, extensionCount,
            "Timer Query",
            "GL_EXT_disjoint_timer_query");

    log_capability(
            glGetStringi, extensionCount,
            "Multisampled Render To Texture",
            "GL_EXT_multisampled_render_to_texture");

    log_capability(
            glGetStringi, extensionCount,
            "Shader Texture LOD",
            "GL_EXT_shader_texture_lod");

    log_capability(
            glGetStringi, extensionCount,
            "Geometry Shader",
            "GL_EXT_geometry_shader");

    log_capability(
            glGetStringi, extensionCount,
            "Tessellation Shader",
            "GL_EXT_tessellation_shader");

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

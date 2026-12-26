// SPDX-License-Identifier: GPL-2.0-only
/*
 * Optional headless EGL/GLES2 post-processing for the Y900 IFE980 FD provider.
 *
 * IFE980 FD has LSC/ABF/CC/GLUT/CST but no ASF/GTM/LTM (those live in IPE).
 * This module replaces the per-frame CPU NV12->BGRA + coring unsharp loop with
 * a single GLES2 pass that also applies the same local/global tone mapping as
 * the CPU still path.  EGL/GLES2 are loaded with dlopen() so the provider still
 * builds/runs on systems without EGL and can fall back to the CPU path.
 */
#define _GNU_SOURCE
#include "fd_gpu.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---- minimal EGL 1.5 / GLES2 2.0 ABI (no build-time EGL headers) ---- */
typedef int32_t EGLint;
typedef uint32_t EGLenum;
typedef int32_t EGLBoolean;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLSurface;
typedef void *EGLContext;

typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef unsigned char GLubyte;
typedef int32_t GLint;
typedef uint32_t GLuint;
typedef int32_t GLsizei;
typedef float GLfloat;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;

#define EGL_NONE 0x3038
#define EGL_DEFAULT_DISPLAY ((void *)0)
#define EGL_NO_DISPLAY ((EGLDisplay)0)
#define EGL_NO_SURFACE ((EGLSurface)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_SURFACE_TYPE 0x3033
#define EGL_PBUFFER_BIT 0x0001
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_OPENGL_ES2_BIT 0x0004
#define EGL_RED_SIZE 0x3024
#define EGL_GREEN_SIZE 0x3023
#define EGL_BLUE_SIZE 0x3022
#define EGL_ALPHA_SIZE 0x3021
#define EGL_WIDTH 0x3057
#define EGL_HEIGHT 0x3056
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_OPENGL_ES_API 0x30A0
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#define EGL_PLATFORM_GBM_KHR 0x31D7
#define EGL_LINUX_DMA_BUF_EXT 0x3270
#define EGL_LINUX_DRM_FOURCC_EXT 0x3271
#define EGL_DMA_BUF_PLANE0_FD_EXT 0x3272
#define EGL_DMA_BUF_PLANE0_OFFSET_EXT 0x3273
#define EGL_DMA_BUF_PLANE0_PITCH_EXT 0x3274
#define DRM_FORMAT_R8 0x20203852u
typedef void *EGLImageKHR;
#define EGL_NO_IMAGE_KHR ((EGLImageKHR)0)

#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_LUMINANCE 0x1909
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FLOAT 0x1406
#define GL_FALSE 0
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TRIANGLE_STRIP 0x0005
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_DITHER 0x0BD0
#define GL_NO_ERROR 0

static EGLDisplay (*p_eglGetDisplay)(void *);
static EGLBoolean (*p_eglInitialize)(EGLDisplay, EGLint *, EGLint *);
static EGLBoolean (*p_eglBindAPI)(EGLenum);
static EGLBoolean (*p_eglChooseConfig)(EGLDisplay, const EGLint *, EGLConfig *,
                                       EGLint, EGLint *);
static EGLContext (*p_eglCreateContext)(EGLDisplay, EGLConfig, EGLContext,
                                        const EGLint *);
static EGLSurface (*p_eglCreatePbufferSurface)(EGLDisplay, EGLConfig,
                                               const EGLint *);
static EGLBoolean (*p_eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface,
                                      EGLContext);
static EGLBoolean (*p_eglDestroyContext)(EGLDisplay, EGLContext);
static EGLBoolean (*p_eglDestroySurface)(EGLDisplay, EGLSurface);
static EGLBoolean (*p_eglTerminate)(EGLDisplay);
static EGLint (*p_eglGetError)(void);
static void *(*p_eglGetProcAddress)(const char *);
static EGLImageKHR (*p_eglCreateImageKHR)(EGLDisplay, EGLContext, EGLenum,
                                          void *, const EGLint *);
static EGLBoolean (*p_eglDestroyImageKHR)(EGLDisplay, EGLImageKHR);
static void (*p_glEGLImageTargetTexture2DOES)(GLenum, void *);

static const GLubyte *(*p_glGetString)(GLenum);
static GLenum (*p_glGetError)(void);
static GLuint (*p_glCreateShader)(GLenum);
static void (*p_glShaderSource)(GLuint, GLsizei, const GLchar *const *,
                                const GLint *);
static void (*p_glCompileShader)(GLuint);
static void (*p_glGetShaderiv)(GLuint, GLenum, GLint *);
static void (*p_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
static void (*p_glDeleteShader)(GLuint);
static GLuint (*p_glCreateProgram)(void);
static void (*p_glAttachShader)(GLuint, GLuint);
static void (*p_glLinkProgram)(GLuint);
static void (*p_glGetProgramiv)(GLuint, GLenum, GLint *);
static void (*p_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
static void (*p_glDeleteProgram)(GLuint);
static void (*p_glUseProgram)(GLuint);
static GLint (*p_glGetUniformLocation)(GLuint, const GLchar *);
static void (*p_glUniform1i)(GLint, GLint);
static void (*p_glUniform1f)(GLint, GLfloat);
static void (*p_glUniform2f)(GLint, GLfloat, GLfloat);
static void (*p_glGenTextures)(GLsizei, GLuint *);
static void (*p_glDeleteTextures)(GLsizei, const GLuint *);
static void (*p_glBindTexture)(GLenum, GLuint);
static void (*p_glTexParameteri)(GLenum, GLenum, GLint);
static void (*p_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint,
                              GLenum, GLenum, const void *);
static void (*p_glTexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei,
                                 GLenum, GLenum, const void *);
static void (*p_glActiveTexture)(GLenum);
static void (*p_glGenFramebuffers)(GLsizei, GLuint *);
static void (*p_glDeleteFramebuffers)(GLsizei, const GLuint *);
static void (*p_glBindFramebuffer)(GLenum, GLuint);
static void (*p_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
static GLenum (*p_glCheckFramebufferStatus)(GLenum);
static void (*p_glViewport)(GLint, GLint, GLsizei, GLsizei);
static void (*p_glDisable)(GLenum);
static void (*p_glPixelStorei)(GLenum, GLint);
static void (*p_glGenBuffers)(GLsizei, GLuint *);
static void (*p_glDeleteBuffers)(GLsizei, const GLuint *);
static void (*p_glBindBuffer)(GLenum, GLuint);
static void (*p_glBufferData)(GLenum, GLsizeiptr, const void *, GLenum);
static GLint (*p_glGetAttribLocation)(GLuint, const GLchar *);
static void (*p_glEnableVertexAttribArray)(GLuint);
static void (*p_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean,
                                       GLsizei, const void *);
static void (*p_glDrawArrays)(GLenum, GLint, GLsizei);
static void (*p_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum,
                              void *);

static void *g_egl_lib;
static void *g_gles_lib;
static void *g_gbm_lib;
static int g_abi_loaded;
static void *(*p_gbm_create_device)(int);
static void (*p_gbm_device_destroy)(void *);

struct fd_gpu {
    int w, h;
    int drm_fd;
    void *gbm_dev;
    EGLDisplay dpy;
    EGLContext ctx;
    EGLSurface surf;
    GLuint prog;
    GLuint still_prog;
    GLuint vbo;
    GLuint y_tex;
    GLuint uv_tex;
    GLuint fbo_tex;
    GLuint fbo;
    GLint u_y, u_uv, u_size, u_uv_size, u_flip;
    GLint u_sharpen, u_thresh, u_ltm, u_tone, u_radius;
    GLint su_y, su_uv, su_size, su_uv_size, su_denoise, su_noise;
    GLint su_chroma, su_cnoise, su_sharpen, su_thresh, su_ltm, su_tone,
        su_radius;
    unsigned char *y_buf;
    unsigned char *uv_buf;
    unsigned char *rgba_buf;
};

#define LOAD_FN(lib, field, name, fail_label)                                 \
    do {                                                                      \
        p_##field = (__typeof__(p_##field))dlsym((lib), #name);               \
        if (!p_##field) {                                                     \
            snprintf(err, elen, "missing symbol %s", #name);                  \
            goto fail_label;                                                  \
        }                                                                     \
    } while (0)

static int fd_gpu_load_abi(char *err, size_t elen)
{
    if (g_abi_loaded)
        return 0;
    g_egl_lib = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!g_egl_lib)
        g_egl_lib = dlopen("libEGL.so", RTLD_NOW | RTLD_LOCAL);
    if (!g_egl_lib) {
        snprintf(err, elen, "libEGL unavailable: %s", dlerror());
        return -1;
    }
    g_gles_lib = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!g_gles_lib)
        g_gles_lib = dlopen("libGLESv2.so", RTLD_NOW | RTLD_LOCAL);
    if (!g_gles_lib) {
        snprintf(err, elen, "libGLESv2 unavailable: %s", dlerror());
        return -1;
    }
    LOAD_FN(g_egl_lib, eglGetDisplay, eglGetDisplay, abi_fail);
    LOAD_FN(g_egl_lib, eglInitialize, eglInitialize, abi_fail);
    LOAD_FN(g_egl_lib, eglBindAPI, eglBindAPI, abi_fail);
    LOAD_FN(g_egl_lib, eglChooseConfig, eglChooseConfig, abi_fail);
    LOAD_FN(g_egl_lib, eglCreateContext, eglCreateContext, abi_fail);
    LOAD_FN(g_egl_lib, eglCreatePbufferSurface, eglCreatePbufferSurface, abi_fail);
    LOAD_FN(g_egl_lib, eglMakeCurrent, eglMakeCurrent, abi_fail);
    LOAD_FN(g_egl_lib, eglDestroyContext, eglDestroyContext, abi_fail);
    LOAD_FN(g_egl_lib, eglDestroySurface, eglDestroySurface, abi_fail);
    LOAD_FN(g_egl_lib, eglTerminate, eglTerminate, abi_fail);
    LOAD_FN(g_egl_lib, eglGetError, eglGetError, abi_fail);
    p_eglGetProcAddress = (void *(*)(const char *))dlsym(g_egl_lib,
                                                         "eglGetProcAddress");
    if (p_eglGetProcAddress) {
        p_eglCreateImageKHR = (EGLImageKHR (*)(EGLDisplay, EGLContext,
                                                EGLenum, void *,
                                                const EGLint *))
            p_eglGetProcAddress("eglCreateImageKHR");
        p_eglDestroyImageKHR = (EGLBoolean (*)(EGLDisplay, EGLImageKHR))
            p_eglGetProcAddress("eglDestroyImageKHR");
        p_glEGLImageTargetTexture2DOES = (void (*)(GLenum, void *))
            p_eglGetProcAddress("glEGLImageTargetTexture2DOES");
    }
    g_gbm_lib = dlopen("libgbm.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!g_gbm_lib)
        g_gbm_lib = dlopen("libgbm.so", RTLD_NOW | RTLD_LOCAL);
    if (g_gbm_lib) {
        p_gbm_create_device = (void *(*)(int))dlsym(g_gbm_lib,
                                                    "gbm_create_device");
        p_gbm_device_destroy = (void (*)(void *))dlsym(g_gbm_lib,
                                                       "gbm_device_destroy");
        if (!p_gbm_create_device || !p_gbm_device_destroy) {
            p_gbm_create_device = NULL;
            p_gbm_device_destroy = NULL;
        }
    }
    LOAD_FN(g_gles_lib, glGetString, glGetString, abi_fail);
    LOAD_FN(g_gles_lib, glGetError, glGetError, abi_fail);
    LOAD_FN(g_gles_lib, glCreateShader, glCreateShader, abi_fail);
    LOAD_FN(g_gles_lib, glShaderSource, glShaderSource, abi_fail);
    LOAD_FN(g_gles_lib, glCompileShader, glCompileShader, abi_fail);
    LOAD_FN(g_gles_lib, glGetShaderiv, glGetShaderiv, abi_fail);
    LOAD_FN(g_gles_lib, glGetShaderInfoLog, glGetShaderInfoLog, abi_fail);
    LOAD_FN(g_gles_lib, glDeleteShader, glDeleteShader, abi_fail);
    LOAD_FN(g_gles_lib, glCreateProgram, glCreateProgram, abi_fail);
    LOAD_FN(g_gles_lib, glAttachShader, glAttachShader, abi_fail);
    LOAD_FN(g_gles_lib, glLinkProgram, glLinkProgram, abi_fail);
    LOAD_FN(g_gles_lib, glGetProgramiv, glGetProgramiv, abi_fail);
    LOAD_FN(g_gles_lib, glGetProgramInfoLog, glGetProgramInfoLog, abi_fail);
    LOAD_FN(g_gles_lib, glDeleteProgram, glDeleteProgram, abi_fail);
    LOAD_FN(g_gles_lib, glUseProgram, glUseProgram, abi_fail);
    LOAD_FN(g_gles_lib, glGetUniformLocation, glGetUniformLocation, abi_fail);
    LOAD_FN(g_gles_lib, glUniform1i, glUniform1i, abi_fail);
    LOAD_FN(g_gles_lib, glUniform1f, glUniform1f, abi_fail);
    LOAD_FN(g_gles_lib, glUniform2f, glUniform2f, abi_fail);
    LOAD_FN(g_gles_lib, glGenTextures, glGenTextures, abi_fail);
    LOAD_FN(g_gles_lib, glDeleteTextures, glDeleteTextures, abi_fail);
    LOAD_FN(g_gles_lib, glBindTexture, glBindTexture, abi_fail);
    LOAD_FN(g_gles_lib, glTexParameteri, glTexParameteri, abi_fail);
    LOAD_FN(g_gles_lib, glTexImage2D, glTexImage2D, abi_fail);
    LOAD_FN(g_gles_lib, glTexSubImage2D, glTexSubImage2D, abi_fail);
    LOAD_FN(g_gles_lib, glActiveTexture, glActiveTexture, abi_fail);
    LOAD_FN(g_gles_lib, glGenFramebuffers, glGenFramebuffers, abi_fail);
    LOAD_FN(g_gles_lib, glDeleteFramebuffers, glDeleteFramebuffers, abi_fail);
    LOAD_FN(g_gles_lib, glBindFramebuffer, glBindFramebuffer, abi_fail);
    LOAD_FN(g_gles_lib, glFramebufferTexture2D, glFramebufferTexture2D, abi_fail);
    LOAD_FN(g_gles_lib, glCheckFramebufferStatus, glCheckFramebufferStatus,
            abi_fail);
    LOAD_FN(g_gles_lib, glViewport, glViewport, abi_fail);
    LOAD_FN(g_gles_lib, glDisable, glDisable, abi_fail);
    LOAD_FN(g_gles_lib, glPixelStorei, glPixelStorei, abi_fail);
    LOAD_FN(g_gles_lib, glGenBuffers, glGenBuffers, abi_fail);
    LOAD_FN(g_gles_lib, glDeleteBuffers, glDeleteBuffers, abi_fail);
    LOAD_FN(g_gles_lib, glBindBuffer, glBindBuffer, abi_fail);
    LOAD_FN(g_gles_lib, glBufferData, glBufferData, abi_fail);
    LOAD_FN(g_gles_lib, glGetAttribLocation, glGetAttribLocation, abi_fail);
    LOAD_FN(g_gles_lib, glEnableVertexAttribArray, glEnableVertexAttribArray,
            abi_fail);
    LOAD_FN(g_gles_lib, glVertexAttribPointer, glVertexAttribPointer, abi_fail);
    LOAD_FN(g_gles_lib, glDrawArrays, glDrawArrays, abi_fail);
    LOAD_FN(g_gles_lib, glReadPixels, glReadPixels, abi_fail);
    g_abi_loaded = 1;
    return 0;
abi_fail:
    return -1;
}

static const char fd_gpu_vs[] =
    "attribute vec2 a_pos;\n"
    "varying vec2 v_uv;\n"
    "void main() {\n"
    "    v_uv = a_pos * 0.5 + 0.5;\n"
    "    gl_Position = vec4(a_pos, 0.0, 1.0);\n"
    "}\n";

static const char fd_gpu_fs[] =
    "precision highp float;\n"
    "uniform sampler2D u_y;\n"
    "uniform sampler2D u_uv;\n"
    "uniform vec2 u_size;\n"
    "uniform vec2 u_uv_size;\n"
    "uniform vec2 u_flip;\n"
    "uniform float u_sharpen;\n"
    "uniform float u_thresh;\n"
    "uniform float u_ltm;\n"
    "uniform float u_tone;\n"
    "uniform float u_radius;\n"
    "varying vec2 v_uv;\n"
    "float sy(vec2 p) { return texture2D(u_y, p).r * 255.0; }\n"
    "void main() {\n"
    "    vec2 uv = v_uv;\n"
    "    if (u_flip.x > 0.5) uv.x = 1.0 - uv.x;\n"
    "    if (u_flip.y > 0.5) uv.y = 1.0 - uv.y;\n"
    "    vec2 tx = 1.0 / u_size;\n"
    "    float y = sy(uv);\n"
    "    float blur = (sy(uv + vec2(0.0, -tx.y)) +\n"
    "                  sy(uv + vec2(0.0, tx.y)) +\n"
    "                  sy(uv + vec2(-tx.x, 0.0)) +\n"
    "                  sy(uv + vec2(tx.x, 0.0))) * 0.25;\n"
    "    float d = y - blur;\n"
    "    float c = sign(d) * max(abs(d) - u_thresh, 0.0);\n"
    "    float ys = y + u_sharpen * c;\n"
    "    float rx = u_radius * tx.x;\n"
    "    float ry = u_radius * tx.y;\n"
    "    float r2x = rx * 0.70710678;\n"
    "    float r2y = ry * 0.70710678;\n"
    "    float base = (sy(uv + vec2(rx, 0.0)) + sy(uv - vec2(rx, 0.0)) +\n"
    "                  sy(uv + vec2(0.0, ry)) + sy(uv - vec2(0.0, ry)) +\n"
    "                  sy(uv + vec2(r2x, r2y)) + sy(uv - vec2(r2x, r2y)) +\n"
    "                  sy(uv + vec2(r2x, -r2y)) + sy(uv - vec2(r2x, -r2y))) * 0.125;\n"
    "    float bn = base * (1.0 / 255.0);\n"
    "    float gtm = bn + u_tone * bn * (1.0 - bn) * (0.5 - bn);\n"
    "    float outy = gtm * 255.0 + (ys - base) * (1.0 + u_ltm);\n"
    "    outy = clamp(outy, 0.0, 255.0);\n"
    "    vec2 uvp = vec2(uv.x * u_size.x, uv.y * u_size.y);\n"
    "    float ux = floor(floor(uvp.x) * 0.5) * 2.0;\n"
    "    float vy = floor(floor(uvp.y) * 0.5);\n"
    "    float U = texture2D(u_uv, vec2((ux + 0.5) / u_uv_size.x,\n"
    "                                    (vy + 0.5) / u_uv_size.y)).r * 255.0 - 128.0;\n"
    "    float V = texture2D(u_uv, vec2((ux + 1.5) / u_uv_size.x,\n"
    "                                    (vy + 0.5) / u_uv_size.y)).r * 255.0 - 128.0;\n"
    "    float R = outy + (1436.0 * V) / 1024.0;\n"
    "    float G = outy - (352.0 * U + 731.0 * V) / 1024.0;\n"
    "    float B = outy + (1815.0 * U) / 1024.0;\n"
    "    gl_FragColor = vec4(clamp(B, 0.0, 255.0) / 255.0,\n"
    "                        clamp(G, 0.0, 255.0) / 255.0,\n"
    "                        clamp(R, 0.0, 255.0) / 255.0, 1.0);\n"
    "}\n";

/* Full-resolution still pipeline: 5x5 bilateral luma denoise, 3x3 chroma
 * denoise, LTM/GTM-like curve and coring unsharp.  Output packs Y in R,
 * denoised U in G and denoised V in B so the CPU only copies planes into NV12
 * (all spatial/filter math runs on Freedreno). */
static const char fd_gpu_still_fs[] =
    "precision highp float;\n"
    "uniform sampler2D u_y;\n"
    "uniform sampler2D u_uv;\n"
    "uniform vec2 u_size;\n"
    "uniform vec2 u_uv_size;\n"
    "uniform float u_denoise;\n"
    "uniform float u_noise;\n"
    "uniform float u_chroma;\n"
    "uniform float u_cnoise;\n"
    "uniform float u_sharpen;\n"
    "uniform float u_thresh;\n"
    "uniform float u_ltm;\n"
    "uniform float u_tone;\n"
    "uniform float u_radius;\n"
    "varying vec2 v_uv;\n"
    "float sy(vec2 p) { return texture2D(u_y, p).r * 255.0; }\n"
    "float range_w(float d, float n) {\n"
    "    if (d <= n) return 4.0;\n"
    "    if (d <= n * 2.0) return 2.0;\n"
    "    if (d <= n * 3.0) return 1.0;\n"
    "    return 0.0;\n"
    "}\n"
    "float su(float cx, float cy, float ch) {\n"
    "    vec2 p = vec2((2.0 * cx + ch + 0.5) / u_uv_size.x,\n"
    "                  (cy + 0.5) / u_uv_size.y);\n"
    "    return texture2D(u_uv, p).r * 255.0;\n"
    "}\n"
    "void main() {\n"
    "    vec2 tx = 1.0 / u_size;\n"
    "    float y0 = sy(v_uv);\n"
    "    float sum = 0.0;\n"
    "    float wsum = 0.0;\n"
    "    for (int dy = -2; dy <= 2; dy++) {\n"
    "        for (int dx = -2; dx <= 2; dx++) {\n"
    "            float wx = (dx == 0) ? 4.0 : ((dx == 1 || dx == -1) ? 2.0 : 1.0);\n"
    "            float wy = (dy == 0) ? 4.0 : ((dy == 1 || dy == -1) ? 2.0 : 1.0);\n"
    "            float v = sy(v_uv + vec2(float(dx) * tx.x, float(dy) * tx.y));\n"
    "            float ww = wx * wy * range_w(abs(v - y0), u_noise);\n"
    "            sum += ww * v;\n"
    "            wsum += ww;\n"
    "        }\n"
    "    }\n"
    "    float yclean = y0;\n"
    "    if (wsum > 0.5) yclean = y0 + u_denoise * (sum / wsum - y0);\n"
    "    float rx = u_radius * tx.x;\n"
    "    float ry = u_radius * tx.y;\n"
    "    float r2x = rx * 0.70710678;\n"
    "    float r2y = ry * 0.70710678;\n"
    "    float base = (sy(v_uv + vec2(rx, 0.0)) + sy(v_uv - vec2(rx, 0.0)) +\n"
    "                  sy(v_uv + vec2(0.0, ry)) + sy(v_uv - vec2(0.0, ry)) +\n"
    "                  sy(v_uv + vec2(r2x, r2y)) + sy(v_uv - vec2(r2x, r2y)) +\n"
    "                  sy(v_uv + vec2(r2x, -r2y)) + sy(v_uv - vec2(r2x, -r2y))) * 0.125;\n"
    "    float bn = base * (1.0 / 255.0);\n"
    "    float gtm = bn + u_tone * bn * (1.0 - bn) * (0.5 - bn);\n"
    "    float yltm = gtm * 255.0 + (yclean - base) * (1.0 + u_ltm);\n"
    "    float nb = (sy(v_uv + vec2(tx.x, 0.0)) + sy(v_uv - vec2(tx.x, 0.0)) +\n"
    "                sy(v_uv + vec2(0.0, tx.y)) + sy(v_uv - vec2(0.0, tx.y))) * 0.25;\n"
    "    float d = yltm - nb;\n"
    "    float c = sign(d) * max(abs(d) - u_thresh, 0.0);\n"
    "    float yout = clamp(yltm + u_sharpen * c, 0.0, 255.0);\n"
    "    vec2 pix = v_uv * u_size;\n"
    "    float cx = floor(pix.x * 0.5);\n"
    "    float cy = floor(pix.y * 0.5);\n"
    "    float u0 = su(cx, cy, 0.0);\n"
    "    float v0 = su(cx, cy, 1.0);\n"
    "    float usum = 0.0;\n"
    "    float vsum = 0.0;\n"
    "    float uwsum = 0.0;\n"
    "    float vwsum = 0.0;\n"
    "    for (int dy = -1; dy <= 1; dy++) {\n"
    "        for (int dx = -1; dx <= 1; dx++) {\n"
    "            float sw = ((dx == 0) ? 2.0 : 1.0) * ((dy == 0) ? 2.0 : 1.0);\n"
    "            float uu = su(cx + float(dx), cy + float(dy), 0.0);\n"
    "            float vv = su(cx + float(dx), cy + float(dy), 1.0);\n"
    "            float wu = sw * range_w(abs(uu - u0), u_cnoise);\n"
    "            float wv = sw * range_w(abs(vv - v0), u_cnoise);\n"
    "            usum += wu * uu;\n"
    "            vsum += wv * vv;\n"
    "            uwsum += wu;\n"
    "            vwsum += wv;\n"
    "        }\n"
    "    }\n"
    "    float uout = u0;\n"
    "    float vout = v0;\n"
    "    if (uwsum > 0.5)\n"
    "        uout = u0 + u_chroma * (usum / uwsum - u0);\n"
    "    if (vwsum > 0.5)\n"
    "        vout = v0 + u_chroma * (vsum / vwsum - v0);\n"
    "    gl_FragColor = vec4(yout / 255.0, clamp(uout, 0.0, 255.0) / 255.0,\n"
    "                        clamp(vout, 0.0, 255.0) / 255.0, 1.0);\n"
    "}\n";

static GLuint fd_gpu_compile(GLenum type, const char *src, char *err,
                             size_t elen)
{
    GLuint sh = p_glCreateShader(type);
    if (!sh) {
        snprintf(err, elen, "glCreateShader failed");
        return 0;
    }
    p_glShaderSource(sh, 1, &src, NULL);
    p_glCompileShader(sh);
    GLint ok = 0;
    p_glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512] = "";
        p_glGetShaderInfoLog(sh, (GLsizei)sizeof(log) - 1, NULL, log);
        snprintf(err, elen, "shader compile failed: %.400s", log);
        p_glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static int fd_gpu_compile_still(struct fd_gpu *g)
{
    if (g->still_prog)
        return 0;
    char err[256] = "";
    GLuint vs = fd_gpu_compile(GL_VERTEX_SHADER, fd_gpu_vs, err, sizeof(err));
    if (!vs) {
        fprintf(stderr, "y900-fd-gpu: still %s\n", err);
        return -1;
    }
    GLuint fs = fd_gpu_compile(GL_FRAGMENT_SHADER, fd_gpu_still_fs, err,
                               sizeof(err));
    if (!fs) {
        p_glDeleteShader(vs);
        fprintf(stderr, "y900-fd-gpu: still %s\n", err);
        return -1;
    }
    GLuint prog = p_glCreateProgram();
    if (!prog) {
        p_glDeleteShader(vs);
        p_glDeleteShader(fs);
        fprintf(stderr, "y900-fd-gpu: still glCreateProgram failed\n");
        return -1;
    }
    p_glAttachShader(prog, vs);
    p_glAttachShader(prog, fs);
    p_glLinkProgram(prog);
    p_glDeleteShader(vs);
    p_glDeleteShader(fs);
    GLint ok = 0;
    p_glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512] = "";
        p_glGetProgramInfoLog(prog, (GLsizei)sizeof(log) - 1, NULL, log);
        fprintf(stderr, "y900-fd-gpu: still program link failed: %.400s\n", log);
        p_glDeleteProgram(prog);
        return -1;
    }
    g->still_prog = prog;
    g->su_y = p_glGetUniformLocation(prog, "u_y");
    g->su_uv = p_glGetUniformLocation(prog, "u_uv");
    g->su_size = p_glGetUniformLocation(prog, "u_size");
    g->su_uv_size = p_glGetUniformLocation(prog, "u_uv_size");
    g->su_denoise = p_glGetUniformLocation(prog, "u_denoise");
    g->su_noise = p_glGetUniformLocation(prog, "u_noise");
    g->su_chroma = p_glGetUniformLocation(prog, "u_chroma");
    g->su_cnoise = p_glGetUniformLocation(prog, "u_cnoise");
    g->su_sharpen = p_glGetUniformLocation(prog, "u_sharpen");
    g->su_thresh = p_glGetUniformLocation(prog, "u_thresh");
    g->su_ltm = p_glGetUniformLocation(prog, "u_ltm");
    g->su_tone = p_glGetUniformLocation(prog, "u_tone");
    g->su_radius = p_glGetUniformLocation(prog, "u_radius");
    return 0;
}

struct fd_gpu *fd_gpu_create(int w, int h, char *err, size_t elen)
{
    if (!err || elen == 0)
        return NULL;
    err[0] = '\0';
    if (w < 2 || h < 2 || (h & 1) || w > 8192 || h > 8192) {
        snprintf(err, elen, "unsupported GPU size %dx%d", w, h);
        return NULL;
    }
    if (fd_gpu_load_abi(err, elen) != 0)
        return NULL;

    struct fd_gpu *g = calloc(1, sizeof(*g));
    if (!g) {
        snprintf(err, elen, "out of memory");
        return NULL;
    }
    g->w = w;
    g->h = h;
    g->drm_fd = -1;

    typedef EGLDisplay (*GetPlatformDisplayExt)(EGLenum, void *,
                                                 const EGLint *);
    GetPlatformDisplayExt getpd = NULL;
    if (p_eglGetProcAddress)
        getpd = (GetPlatformDisplayExt)p_eglGetProcAddress(
            "eglGetPlatformDisplayEXT");
    if (!getpd)
        getpd = (GetPlatformDisplayExt)dlsym(g_egl_lib,
                                             "eglGetPlatformDisplayEXT");
    const GLubyte *rend = NULL;
    const GLubyte *ver = NULL;
    int have_ctx = 0;
    int force = getenv("Y900_FD_GPU_FORCE") != NULL;
    int skip_gbm = getenv("Y900_FD_GPU_SURFACELESS") != NULL;
    for (int mode = 0; mode < 3 && !have_ctx; mode++) {
        EGLDisplay dpy = EGL_NO_DISPLAY;
        int using_gbm = 0;
        EGLint maj = 0, min = 0;
        if (mode == 0) {
            if (!getpd || !p_gbm_create_device || skip_gbm)
                continue;
            for (int idx = 128; idx < 136; idx++) {
                char path[40];
                snprintf(path, sizeof(path), "/dev/dri/renderD%d", idx);
                int fd = open(path, O_RDWR | O_CLOEXEC);
                if (fd < 0)
                    continue;
                void *gbm = p_gbm_create_device(fd);
                if (!gbm) {
                    close(fd);
                    continue;
                }
                dpy = getpd(EGL_PLATFORM_GBM_KHR, gbm, NULL);
                if (dpy != EGL_NO_DISPLAY &&
                    p_eglInitialize(dpy, &maj, &min)) {
                    g->drm_fd = fd;
                    g->gbm_dev = gbm;
                    using_gbm = 1;
                    break;
                }
                if (dpy != EGL_NO_DISPLAY)
                    p_eglTerminate(dpy);
                p_gbm_device_destroy(gbm);
                close(fd);
                dpy = EGL_NO_DISPLAY;
            }
        } else if (mode == 1) {
            if (!getpd)
                continue;
            dpy = getpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY,
                        NULL);
            if (dpy == EGL_NO_DISPLAY ||
                !p_eglInitialize(dpy, &maj, &min))
                dpy = EGL_NO_DISPLAY;
        } else {
            dpy = p_eglGetDisplay(EGL_DEFAULT_DISPLAY);
            if (dpy == EGL_NO_DISPLAY ||
                !p_eglInitialize(dpy, &maj, &min))
                dpy = EGL_NO_DISPLAY;
        }
        if (dpy == EGL_NO_DISPLAY)
            continue;
        g->dpy = dpy;
        p_eglBindAPI(EGL_OPENGL_ES_API);
        EGLint cfg_pb[] = {
            EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
            EGL_ALPHA_SIZE, 8, EGL_NONE,
        };
        EGLint cfg_ns[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
            EGL_ALPHA_SIZE, 8, EGL_NONE,
        };
        EGLConfig cfg = NULL;
        EGLint ncfg = 0;
        if (using_gbm) {
            if (!p_eglChooseConfig(dpy, cfg_ns, &cfg, 1, &ncfg) || ncfg < 1) {
                cfg = NULL;
                if (!p_eglChooseConfig(dpy, cfg_pb, &cfg, 1, &ncfg) ||
                    ncfg < 1)
                    cfg = NULL;
            }
        } else {
            if (!p_eglChooseConfig(dpy, cfg_pb, &cfg, 1, &ncfg) || ncfg < 1) {
                cfg = NULL;
                if (!p_eglChooseConfig(dpy, cfg_ns, &cfg, 1, &ncfg) ||
                    ncfg < 1)
                    cfg = NULL;
            }
        }
        if (cfg) {
            EGLint ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
            g->ctx = p_eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
        }
        if (g->ctx != EGL_NO_CONTEXT &&
            !p_eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, g->ctx)) {
            EGLint pb[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
            g->surf = p_eglCreatePbufferSurface(dpy, cfg, pb);
            if (g->surf == EGL_NO_SURFACE ||
                !p_eglMakeCurrent(dpy, g->surf, g->surf, g->ctx)) {
                if (g->surf != EGL_NO_SURFACE) {
                    p_eglDestroySurface(dpy, g->surf);
                    g->surf = EGL_NO_SURFACE;
                }
                p_eglDestroyContext(dpy, g->ctx);
                g->ctx = EGL_NO_CONTEXT;
            }
        }
        if (g->ctx != EGL_NO_CONTEXT) {
            rend = p_glGetString(0x1F01);
            ver = p_glGetString(0x1F02);
        }
        if (g->ctx != EGL_NO_CONTEXT && rend && ver) {
            char rlow[128];
            snprintf(rlow, sizeof(rlow), "%s", (const char *)rend);
            for (char *p = rlow; *p; p++)
                if (*p >= 'A' && *p <= 'Z')
                    *p = (char)(*p - 'A' + 'a');
            if ((strstr(rlow, "llvmpipe") || strstr(rlow, "softpipe") ||
                 strstr(rlow, "swrast")) && !force) {
                snprintf(err, elen, "software GL renderer rejected: %s",
                         (const char *)rend);
                p_eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE,
                                 EGL_NO_CONTEXT);
                p_eglDestroyContext(dpy, g->ctx);
                g->ctx = EGL_NO_CONTEXT;
            } else {
                have_ctx = 1;
                break;
            }
        }
        if (g->surf != EGL_NO_SURFACE) {
            p_eglDestroySurface(dpy, g->surf);
            g->surf = EGL_NO_SURFACE;
        }
        if (g->ctx != EGL_NO_CONTEXT) {
            p_eglDestroyContext(dpy, g->ctx);
            g->ctx = EGL_NO_CONTEXT;
        }
        p_eglTerminate(dpy);
        g->dpy = EGL_NO_DISPLAY;
        if (g->gbm_dev) {
            p_gbm_device_destroy(g->gbm_dev);
            g->gbm_dev = NULL;
        }
        if (g->drm_fd >= 0) {
            close(g->drm_fd);
            g->drm_fd = -1;
        }
        (void)using_gbm;
    }
    if (!have_ctx) {
        if (err[0] == '\0')
            snprintf(err, elen, "no usable EGL display/context");
        goto fail;
    }
    if (g->gbm_dev)
        fprintf(stderr, "y900-fd-gpu: using GBM render node\n");

    GLuint vs = fd_gpu_compile(GL_VERTEX_SHADER, fd_gpu_vs, err, elen);
    if (!vs)
        goto fail;
    GLuint fs = fd_gpu_compile(GL_FRAGMENT_SHADER, fd_gpu_fs, err, elen);
    if (!fs) {
        p_glDeleteShader(vs);
        goto fail;
    }
    g->prog = p_glCreateProgram();
    if (!g->prog) {
        snprintf(err, elen, "glCreateProgram failed");
        p_glDeleteShader(vs);
        p_glDeleteShader(fs);
        goto fail;
    }
    p_glAttachShader(g->prog, vs);
    p_glAttachShader(g->prog, fs);
    p_glLinkProgram(g->prog);
    p_glDeleteShader(vs);
    p_glDeleteShader(fs);
    GLint ok = 0;
    p_glGetProgramiv(g->prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512] = "";
        p_glGetProgramInfoLog(g->prog, (GLsizei)sizeof(log) - 1, NULL, log);
        snprintf(err, elen, "program link failed: %.400s", log);
        goto fail;
    }
    g->u_y = p_glGetUniformLocation(g->prog, "u_y");
    g->u_uv = p_glGetUniformLocation(g->prog, "u_uv");
    g->u_size = p_glGetUniformLocation(g->prog, "u_size");
    g->u_uv_size = p_glGetUniformLocation(g->prog, "u_uv_size");
    g->u_flip = p_glGetUniformLocation(g->prog, "u_flip");
    g->u_sharpen = p_glGetUniformLocation(g->prog, "u_sharpen");
    g->u_thresh = p_glGetUniformLocation(g->prog, "u_thresh");
    g->u_ltm = p_glGetUniformLocation(g->prog, "u_ltm");
    g->u_tone = p_glGetUniformLocation(g->prog, "u_tone");
    g->u_radius = p_glGetUniformLocation(g->prog, "u_radius");

    p_glGenTextures(1, &g->y_tex);
    p_glGenTextures(1, &g->uv_tex);
    p_glGenTextures(1, &g->fbo_tex);
    p_glBindTexture(GL_TEXTURE_2D, g->y_tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, w, h, 0, GL_LUMINANCE,
                   GL_UNSIGNED_BYTE, NULL);
    p_glBindTexture(GL_TEXTURE_2D, g->uv_tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, w, h / 2, 0, GL_LUMINANCE,
                   GL_UNSIGNED_BYTE, NULL);
    p_glBindTexture(GL_TEXTURE_2D, g->fbo_tex);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, NULL);
    p_glGenFramebuffers(1, &g->fbo);
    p_glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                             GL_TEXTURE_2D, g->fbo_tex, 0);
    if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        snprintf(err, elen, "framebuffer incomplete");
        goto fail;
    }

    static const GLfloat verts[] = {
        -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
    };
    p_glGenBuffers(1, &g->vbo);
    p_glBindBuffer(GL_ARRAY_BUFFER, g->vbo);
    p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(verts), verts,
                   GL_STATIC_DRAW);
    GLint loc = p_glGetAttribLocation(g->prog, "a_pos");
    if (loc < 0) {
        snprintf(err, elen, "a_pos attribute missing");
        goto fail;
    }
    p_glEnableVertexAttribArray((GLuint)loc);
    p_glVertexAttribPointer((GLuint)loc, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    p_glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    p_glPixelStorei(GL_PACK_ALIGNMENT, 1);
    p_glDisable(GL_DITHER);

    g->y_buf = malloc((size_t)w * (size_t)h);
    g->uv_buf = malloc((size_t)w * (size_t)(h / 2));
    if (!g->y_buf || !g->uv_buf) {
        snprintf(err, elen, "out of memory for GPU staging");
        goto fail;
    }
    fprintf(stderr, "y900-fd-gpu: renderer=%s version=%s\n",
            (const char *)rend, (const char *)ver);
    return g;

fail:
    fd_gpu_destroy(g);
    return NULL;
}

void fd_gpu_destroy(struct fd_gpu *g)
{
    if (!g)
        return;
    if (g->dpy != EGL_NO_DISPLAY && p_eglMakeCurrent) {
        if (g->ctx != EGL_NO_CONTEXT)
            p_eglMakeCurrent(g->dpy, g->surf, g->surf, g->ctx);
        if (p_glDeleteFramebuffers && g->fbo)
            p_glDeleteFramebuffers(1, &g->fbo);
        if (p_glDeleteTextures) {
            if (g->y_tex)
                p_glDeleteTextures(1, &g->y_tex);
            if (g->uv_tex)
                p_glDeleteTextures(1, &g->uv_tex);
            if (g->fbo_tex)
                p_glDeleteTextures(1, &g->fbo_tex);
        }
        if (p_glDeleteBuffers && g->vbo)
            p_glDeleteBuffers(1, &g->vbo);
        if (p_glDeleteProgram && g->prog)
            p_glDeleteProgram(g->prog);
        if (p_glDeleteProgram && g->still_prog)
            p_glDeleteProgram(g->still_prog);
        p_eglMakeCurrent(g->dpy, EGL_NO_SURFACE, EGL_NO_SURFACE,
                         EGL_NO_CONTEXT);
        if (g->surf != EGL_NO_SURFACE)
            p_eglDestroySurface(g->dpy, g->surf);
        if (g->ctx != EGL_NO_CONTEXT)
            p_eglDestroyContext(g->dpy, g->ctx);
        p_eglTerminate(g->dpy);
    }
    if (g->gbm_dev && p_gbm_device_destroy)
        p_gbm_device_destroy(g->gbm_dev);
    if (g->drm_fd >= 0)
        close(g->drm_fd);
    free(g->y_buf);
    free(g->uv_buf);
    free(g->rgba_buf);
    free(g);
}

/* Each fd_gpu owns its own EGL context.  The provider keeps both a preview
 * context and a full-still context alive, so every entry point must bind its
 * own context before touching GL/EGLImage objects. */
static int fd_gpu_current(struct fd_gpu *g)
{
    if (!g || g->dpy == EGL_NO_DISPLAY || g->ctx == EGL_NO_CONTEXT ||
        !p_eglMakeCurrent)
        return -1;
    return p_eglMakeCurrent(g->dpy, g->surf, g->surf, g->ctx) ? 0 : -1;
}

static int fd_gpu_draw(struct fd_gpu *g, GLuint ytex, GLuint uvtex,
                       int w, int h, int flipx, int flipy, double sharpen,
                       double thresh, double ltm, double tone, double radius,
                       unsigned char *dst)
{
    if (fd_gpu_current(g) != 0)
        return -1;
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, ytex);
    p_glActiveTexture(GL_TEXTURE1);
    p_glBindTexture(GL_TEXTURE_2D, uvtex);
    p_glActiveTexture(GL_TEXTURE0);
    p_glUseProgram(g->prog);
    p_glUniform1i(g->u_y, 0);
    p_glUniform1i(g->u_uv, 1);
    p_glUniform2f(g->u_size, (GLfloat)w, (GLfloat)h);
    p_glUniform2f(g->u_uv_size, (GLfloat)w, (GLfloat)(h * 0.5));
    p_glUniform2f(g->u_flip, (GLfloat)(flipx ? 1 : 0),
                  (GLfloat)(flipy ? 1 : 0));
    p_glUniform1f(g->u_sharpen, (GLfloat)sharpen);
    p_glUniform1f(g->u_thresh, (GLfloat)thresh);
    p_glUniform1f(g->u_ltm, (GLfloat)ltm);
    p_glUniform1f(g->u_tone, (GLfloat)tone);
    p_glUniform1f(g->u_radius, (GLfloat)radius);
    p_glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
    p_glViewport(0, 0, w, h);
    p_glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    p_glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, dst);
    GLenum e = p_glGetError();
    return e == GL_NO_ERROR ? 0 : -1;
}

static int fd_gpu_dmabuf_tex(struct fd_gpu *g, int fd, int w, int h,
                             int pitch, int offset, GLuint *tex,
                             EGLImageKHR *img)
{
    if (!p_eglCreateImageKHR || !p_eglDestroyImageKHR ||
        !p_glEGLImageTargetTexture2DOES)
        return -1;
    EGLint attrs[] = {
        EGL_WIDTH, w, EGL_HEIGHT, h,
        EGL_LINUX_DRM_FOURCC_EXT, (EGLint)DRM_FORMAT_R8,
        EGL_DMA_BUF_PLANE0_FD_EXT, fd,
        EGL_DMA_BUF_PLANE0_OFFSET_EXT, offset,
        EGL_DMA_BUF_PLANE0_PITCH_EXT, pitch,
        EGL_NONE,
    };
    EGLImageKHR im = p_eglCreateImageKHR(g->dpy, EGL_NO_CONTEXT,
                                         (EGLenum)EGL_LINUX_DMA_BUF_EXT,
                                         NULL, attrs);
    if (im == EGL_NO_IMAGE_KHR)
        return -1;
    GLuint t = 0;
    p_glGenTextures(1, &t);
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, t);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    p_glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p_glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, im);
    if (p_glGetError() != GL_NO_ERROR) {
        p_glDeleteTextures(1, &t);
        p_eglDestroyImageKHR(g->dpy, im);
        return -1;
    }
    *tex = t;
    *img = im;
    return 0;
}

int fd_gpu_process_dmabuf(struct fd_gpu *g, int y_fd, int uv_fd,
                          int w, int h, int y_pitch, int uv_pitch,
                          int flipx, int flipy, double sharpen,
                          double thresh, double ltm, double tone,
                          double radius, unsigned char *dst)
{
    if (!g || !dst || w != g->w || h != g->h || y_pitch < w ||
        uv_pitch < w || (h & 1) || y_fd < 0 || uv_fd < 0)
        return -1;
    if (fd_gpu_current(g) != 0)
        return -1;
    GLuint ytex = 0, uvtex = 0;
    EGLImageKHR yimg = EGL_NO_IMAGE_KHR, uvimg = EGL_NO_IMAGE_KHR;
    int rc = -1;
    if (fd_gpu_dmabuf_tex(g, y_fd, w, h, y_pitch, 0, &ytex, &yimg) != 0)
        goto out;
    if (fd_gpu_dmabuf_tex(g, uv_fd, w, h / 2, uv_pitch, 0, &uvtex, &uvimg) != 0)
        goto out;
    rc = fd_gpu_draw(g, ytex, uvtex, w, h, flipx, flipy, sharpen, thresh,
                     ltm, tone, radius, dst);
out:
    if (ytex) p_glDeleteTextures(1, &ytex);
    if (uvtex) p_glDeleteTextures(1, &uvtex);
    if (yimg != EGL_NO_IMAGE_KHR && p_eglDestroyImageKHR)
        p_eglDestroyImageKHR(g->dpy, yimg);
    if (uvimg != EGL_NO_IMAGE_KHR && p_eglDestroyImageKHR)
        p_eglDestroyImageKHR(g->dpy, uvimg);
    return rc;
}

int fd_gpu_process_nv12_dmabuf(struct fd_gpu *g, int nv_fd, int w, int h,
                               int pitch, size_t uv_offset, int flipx,
                               int flipy, double sharpen, double thresh,
                               double ltm, double tone, double radius,
                               unsigned char *dst)
{
    if (!g || !dst || w != g->w || h != g->h || pitch < w ||
        (h & 1) || nv_fd < 0 || uv_offset > (size_t)INT32_MAX)
        return -1;
    if (fd_gpu_current(g) != 0)
        return -1;
    GLuint ytex = 0, uvtex = 0;
    EGLImageKHR yimg = EGL_NO_IMAGE_KHR, uvimg = EGL_NO_IMAGE_KHR;
    int rc = -1;
    if (fd_gpu_dmabuf_tex(g, nv_fd, w, h, pitch, 0, &ytex, &yimg) != 0)
        goto out;
    if (fd_gpu_dmabuf_tex(g, nv_fd, w, h / 2, pitch, (int)uv_offset,
                          &uvtex, &uvimg) != 0)
        goto out;
    rc = fd_gpu_draw(g, ytex, uvtex, w, h, flipx, flipy, sharpen, thresh,
                     ltm, tone, radius, dst);
out:
    if (ytex) p_glDeleteTextures(1, &ytex);
    if (uvtex) p_glDeleteTextures(1, &uvtex);
    if (yimg != EGL_NO_IMAGE_KHR && p_eglDestroyImageKHR)
        p_eglDestroyImageKHR(g->dpy, yimg);
    if (uvimg != EGL_NO_IMAGE_KHR && p_eglDestroyImageKHR)
        p_eglDestroyImageKHR(g->dpy, uvimg);
    return rc;
}

int fd_gpu_process(struct fd_gpu *g, const unsigned char *nv, int w, int h,
                   int bpl, int flipx, int flipy, double sharpen,
                   double thresh, double ltm, double tone, double radius,
                   unsigned char *dst)
{
    if (!g || !nv || !dst || w != g->w || h != g->h || bpl < w)
        return -1;
    if (fd_gpu_current(g) != 0)
        return -1;
    const unsigned char *ysrc;
    if (bpl == w) {
        ysrc = nv;
    } else {
        for (int y = 0; y < h; y++)
            memcpy(g->y_buf + (size_t)y * w, nv + (size_t)y * bpl, (size_t)w);
        ysrc = g->y_buf;
    }
    const unsigned char *uvsrc;
    if (bpl == w) {
        uvsrc = nv + (size_t)bpl * h;
    } else {
        const unsigned char *uv = nv + (size_t)bpl * h;
        for (int y = 0; y < h / 2; y++)
            memcpy(g->uv_buf + (size_t)y * w, uv + (size_t)y * bpl, (size_t)w);
        uvsrc = g->uv_buf;
    }
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, g->y_tex);
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_LUMINANCE,
                      GL_UNSIGNED_BYTE, ysrc);
    p_glActiveTexture(GL_TEXTURE1);
    p_glBindTexture(GL_TEXTURE_2D, g->uv_tex);
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h / 2, GL_LUMINANCE,
                      GL_UNSIGNED_BYTE, uvsrc);
    return fd_gpu_draw(g, g->y_tex, g->uv_tex, w, h, flipx, flipy, sharpen,
                       thresh, ltm, tone, radius, dst);
}

static double fd_clampd(double v, double lo, double hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

int fd_gpu_process_still_nv12(struct fd_gpu *g, unsigned char *nv, int w,
                              int h, int bpl, double gain_x, double denoise,
                              double chroma_nr, double sharpen, double thresh,
                              double ltm, double tone, double radius)
{
    if (!g || !nv || w != g->w || h != g->h || bpl < w || (w & 1) ||
        (h & 1))
        return -1;
    if (fd_gpu_current(g) != 0)
        return -1;
    if (fd_gpu_compile_still(g) != 0)
        return -1;
    if (!g->rgba_buf) {
        g->rgba_buf = malloc((size_t)w * (size_t)h * 4);
        if (!g->rgba_buf)
            return -1;
        p_glPixelStorei(GL_PACK_ALIGNMENT, 1);
    }
    const unsigned char *ysrc;
    if (bpl == w) {
        ysrc = nv;
    } else {
        for (int y = 0; y < h; y++)
            memcpy(g->y_buf + (size_t)y * w, nv + (size_t)y * bpl, (size_t)w);
        ysrc = g->y_buf;
    }
    const unsigned char *uvsrc;
    if (bpl == w) {
        uvsrc = nv + (size_t)bpl * h;
    } else {
        const unsigned char *uv = nv + (size_t)bpl * h;
        for (int y = 0; y < h / 2; y++)
            memcpy(g->uv_buf + (size_t)y * w, uv + (size_t)y * bpl, (size_t)w);
        uvsrc = g->uv_buf;
    }
    p_glActiveTexture(GL_TEXTURE0);
    p_glBindTexture(GL_TEXTURE_2D, g->y_tex);
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_LUMINANCE,
                      GL_UNSIGNED_BYTE, ysrc);
    p_glActiveTexture(GL_TEXTURE1);
    p_glBindTexture(GL_TEXTURE_2D, g->uv_tex);
    p_glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h / 2, GL_LUMINANCE,
                      GL_UNSIGNED_BYTE, uvsrc);
    p_glActiveTexture(GL_TEXTURE0);

    double gx = gain_x < 1.0 ? 1.0 : gain_x;
    double adapt = fd_clampd(0.25 + 0.25 * (gx - 1.0), 0.25, 1.0);
    double adapt_y = denoise * adapt;
    double adapt_uv = chroma_nr * adapt;
    double noise_y_d = fd_clampd(4.0 + 2.5 * gx, 4.0, 24.0);
    double noise_uv_d = fd_clampd(8.0 + 3.0 * gx, 8.0, 40.0);
    int noise_y = (int)(noise_y_d + 0.5);
    int noise_uv = (int)(noise_uv_d + 0.5);

    p_glUseProgram(g->still_prog);
    p_glUniform1i(g->su_y, 0);
    p_glUniform1i(g->su_uv, 1);
    p_glUniform2f(g->su_size, (GLfloat)w, (GLfloat)h);
    p_glUniform2f(g->su_uv_size, (GLfloat)w, (GLfloat)(h * 0.5));
    p_glUniform1f(g->su_denoise, (GLfloat)adapt_y);
    p_glUniform1f(g->su_noise, (GLfloat)noise_y);
    p_glUniform1f(g->su_chroma, (GLfloat)adapt_uv);
    p_glUniform1f(g->su_cnoise, (GLfloat)noise_uv);
    p_glUniform1f(g->su_sharpen, (GLfloat)sharpen);
    p_glUniform1f(g->su_thresh, (GLfloat)thresh);
    p_glUniform1f(g->su_ltm, (GLfloat)ltm);
    p_glUniform1f(g->su_tone, (GLfloat)tone);
    p_glUniform1f(g->su_radius, (GLfloat)radius);
    p_glBindFramebuffer(GL_FRAMEBUFFER, g->fbo);
    p_glViewport(0, 0, w, h);
    p_glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    p_glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, g->rgba_buf);
    if (p_glGetError() != GL_NO_ERROR)
        return -1;

    /* Copy GPU-computed Y/U/V channels into the caller's NV12 buffer in
     * place.  No spatial/filter math runs on the CPU. */
    for (int y = 0; y < h; y++) {
        unsigned char *row = nv + (size_t)y * bpl;
        const unsigned char *src = g->rgba_buf + (size_t)y * w * 4;
        for (int x = 0; x < w; x++)
            row[x] = src[x * 4];
    }
    unsigned char *uvout = nv + (size_t)bpl * h;
    for (int y = 0; y < h / 2; y++) {
        unsigned char *row = uvout + (size_t)y * bpl;
        const unsigned char *src = g->rgba_buf + (size_t)(2 * y) * w * 4;
        for (int x = 0; x < w / 2; x++) {
            row[2 * x] = src[(2 * x) * 4 + 1];
            row[2 * x + 1] = src[(2 * x) * 4 + 2];
        }
    }
    return 0;
}

int fd_gpu_selftest(void)
{
    char err[256] = "";
    struct fd_gpu *g = fd_gpu_create(32, 32, err, sizeof(err));
    if (!g) {
        printf("FD_GPU_SELFTEST_SKIP (%s)\n", err);
        return 0;
    }
    const int w = 32, h = 32;
    unsigned char *nv = calloc(1, (size_t)w * h * 3 / 2);
    unsigned char *dst = malloc((size_t)w * h * 4);
    if (!nv || !dst) {
        free(nv);
        free(dst);
        fd_gpu_destroy(g);
        return 1;
    }
    unsigned char *uv = nv + (size_t)w * h;
    memset(uv, 128, (size_t)w * (h / 2));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            nv[y * w + x] = (unsigned char)(x < w / 2 ? 64 : 192);
    int fail = 0;
    if (fd_gpu_process(g, nv, w, h, w, 0, 0, 0, 0, 0, 0, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL process\n");
        fail = 1;
    } else if (abs((int)dst[(4 * w + 4) * 4] - 64) > 4 ||
               abs((int)dst[(4 * w + 28) * 4] - 192) > 4) {
        printf("FD_GPU_SELFTEST_FAIL lr %u %u\n",
               dst[(4 * w + 4) * 4], dst[(4 * w + 28) * 4]);
        fail = 1;
    }
    if (!fail &&
        fd_gpu_process(g, nv, w, h, w, 1, 0, 0, 0, 0, 0, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL flipx process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)dst[(4 * w + 4) * 4] - 192) > 4 ||
                abs((int)dst[(4 * w + 28) * 4] - 64) > 4)) {
        printf("FD_GPU_SELFTEST_FAIL flipx %u %u\n",
               dst[(4 * w + 4) * 4], dst[(4 * w + 28) * 4]);
        fail = 1;
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            nv[y * w + x] = (unsigned char)(y < h / 2 ? 50 : 200);
    if (!fail &&
        fd_gpu_process(g, nv, w, h, w, 0, 1, 0, 0, 0, 0, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL flipy process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)dst[(4 * w + 4) * 4] - 200) > 4 ||
                abs((int)dst[(28 * w + 4) * 4] - 50) > 4)) {
        printf("FD_GPU_SELFTEST_FAIL flipy %u %u\n",
               dst[(4 * w + 4) * 4], dst[(28 * w + 4) * 4]);
        fail = 1;
    }
    /* Chroma math with large V (catches mediump/fp16 overflow) + GTM curve. */
    memset(nv, 141, (size_t)w * h);
    memset(uv, 128, (size_t)w * (h / 2));
    uv[2 * w + 4] = 68;
    uv[2 * w + 5] = 218;
    if (!fail &&
        fd_gpu_process(g, nv, w, h, w, 0, 0, 0, 0, 0, 0, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL chroma process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)dst[(4 * w + 4) * 4 + 0] - 35) > 3 ||
                abs((int)dst[(4 * w + 4) * 4 + 1] - 97) > 3 ||
                dst[(4 * w + 4) * 4 + 2] != 255 ||
                dst[(4 * w + 4) * 4 + 3] != 255)) {
        printf("FD_GPU_SELFTEST_FAIL chroma BGR=%u/%u/%u/%u\n",
               dst[(4 * w + 4) * 4], dst[(4 * w + 4) * 4 + 1],
               dst[(4 * w + 4) * 4 + 2], dst[(4 * w + 4) * 4 + 3]);
        fail = 1;
    }
    memset(nv, 100, (size_t)w * h);
    memset(uv, 128, (size_t)w * (h / 2));
    if (!fail &&
        fd_gpu_process(g, nv, w, h, w, 0, 0, 0, 0, 0, 0.2, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL tone-low process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)dst[(16 * w + 16) * 4] - 101) > 2)) {
        printf("FD_GPU_SELFTEST_FAIL tone-low %u\n",
               dst[(16 * w + 16) * 4]);
        fail = 1;
    }
    memset(nv, 230, (size_t)w * h);
    if (!fail &&
        fd_gpu_process(g, nv, w, h, w, 0, 0, 0, 0, 0, 0.2, 2, dst) != 0) {
        printf("FD_GPU_SELFTEST_FAIL tone-high process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)dst[(16 * w + 16) * 4] - 228) > 2)) {
        printf("FD_GPU_SELFTEST_FAIL tone-high %u\n",
               dst[(16 * w + 16) * 4]);
        fail = 1;
    }
    memset(uv, 128, (size_t)w * (h / 2));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            nv[y * w + x] = (unsigned char)(x < w / 2 ? 64 : 192);
    if (!fail &&
        fd_gpu_process_still_nv12(g, nv, w, h, w, 1.0, 0, 0, 0, 0, 0, 0,
                                  2) != 0) {
        printf("FD_GPU_SELFTEST_FAIL still process\n");
        fail = 1;
    } else if (!fail &&
               (abs((int)nv[4 * w + 4] - 64) > 3 ||
                abs((int)nv[4 * w + 28] - 192) > 3 ||
                abs((int)uv[4 * (w / 2) + 4] - 128) > 2)) {
        printf("FD_GPU_SELFTEST_FAIL still lr %u %u uv=%u\n",
               nv[4 * w + 4], nv[4 * w + 28], uv[4 * (w / 2) + 4]);
        fail = 1;
    }
    /* A second live context (provider still context) takes over the EGL
     * current context; processing on g must still bind g's own context. */
    if (!fail) {
        char e2[256] = "";
        struct fd_gpu *g2 = fd_gpu_create(64, 64, e2, sizeof(e2));
        if (g2) {
            memset(uv, 128, (size_t)w * (h / 2));
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    nv[y * w + x] = (unsigned char)(x < w / 2 ? 64 : 192);
            if (fd_gpu_process(g, nv, w, h, w, 0, 0, 0, 0, 0, 0, 2, dst) != 0) {
                printf("FD_GPU_SELFTEST_FAIL ctx-switch process\n");
                fail = 1;
            } else if (abs((int)dst[(4 * w + 4) * 4] - 64) > 4 ||
                       abs((int)dst[(4 * w + 28) * 4] - 192) > 4) {
                printf("FD_GPU_SELFTEST_FAIL ctx-switch lr %u %u\n",
                       dst[(4 * w + 4) * 4], dst[(4 * w + 28) * 4]);
                fail = 1;
            }
            fd_gpu_destroy(g2);
        }
    }
    free(nv);
    free(dst);
    fd_gpu_destroy(g);
    if (!fail)
        printf("FD_GPU_SELFTEST_PASS\n");
    return fail;
}

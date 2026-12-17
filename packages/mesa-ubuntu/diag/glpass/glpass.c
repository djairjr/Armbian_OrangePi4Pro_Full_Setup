/* glpass: time the GL work of one video frame on this stack, without mpv.
 * usage: glpass <mode> [seconds] [WxH]   mode: clear | quad | fbo16 | fbo8 | fbo16x3
 *   clear   : clear the window buffer and swap
 *   quad    : one textured full-window quad from a static RGBA8 texture
 *   fbo16   : quad into an RGBA16F target of the window size, then that target to the window (two passes, like mpv)
 *   fbo8    : the same with RGBA8
 *   fbo16x3 : three FBO passes before the window pass
 * Without WxH the window is fullscreen. Prints frames and ms per frame. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include "xdg-shell-client-protocol.h"

static struct wl_compositor *comp; static struct xdg_wm_base *wm;
static int W = 1920, H = 1080, configured = 0, fullscreen = 1;
static void ping(void *d, struct xdg_wm_base *b, uint32_t s) { xdg_wm_base_pong(b, s); }
static const struct xdg_wm_base_listener wml = { ping };
static void reg(void *d, struct wl_registry *r, uint32_t id, const char *i, uint32_t v) {
    if (!strcmp(i, "wl_compositor")) comp = wl_registry_bind(r, id, &wl_compositor_interface, 4);
    else if (!strcmp(i, "xdg_wm_base")) { wm = wl_registry_bind(r, id, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(wm, &wml, 0); }
}
static void regrm(void *d, struct wl_registry *r, uint32_t id) {}
static const struct wl_registry_listener rl = { reg, regrm };
static void xs_conf(void *d, struct xdg_surface *s, uint32_t serial) { xdg_surface_ack_configure(s, serial); configured = 1; }
static const struct xdg_surface_listener xsl = { xs_conf };
static void tl_conf(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *st) { if (w > 0 && h > 0) { W = w; H = h; } }
static void tl_close(void *d, struct xdg_toplevel *t) { exit(0); }
static const struct xdg_toplevel_listener tll = { tl_conf, tl_close };

static GLuint prog(void) {
    const char *vs = "#version 300 es\nout vec2 uv; void main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2); uv=p; gl_Position=vec4(p*2.0-1.0,0,1);}";
    const char *fs = "#version 300 es\nprecision highp float; in vec2 uv; uniform sampler2D t; out vec4 c; void main(){ c=texture(t,uv);}";
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), p = glCreateProgram();
    glShaderSource(v, 1, &vs, 0); glCompileShader(v); glShaderSource(f, 1, &fs, 0); glCompileShader(f);
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); return p;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "clear"; double secs = argc > 2 ? atof(argv[2]) : 6;
    if (argc > 3) { sscanf(argv[3], "%dx%d", &W, &H); fullscreen = 0; }
    struct wl_display *dpy = wl_display_connect(0); struct wl_registry *r = wl_display_get_registry(dpy);
    wl_registry_add_listener(r, &rl, 0); wl_display_roundtrip(dpy);
    struct wl_surface *s = wl_compositor_create_surface(comp);
    struct xdg_surface *xs = xdg_wm_base_get_xdg_surface(wm, s); xdg_surface_add_listener(xs, &xsl, 0);
    struct xdg_toplevel *tl = xdg_surface_get_toplevel(xs); xdg_toplevel_add_listener(tl, &tll, 0);
    xdg_toplevel_set_title(tl, "glpass"); if (fullscreen) xdg_toplevel_set_fullscreen(tl, 0);
    wl_surface_commit(s); while (!configured) wl_display_dispatch(dpy);
    EGLDisplay ed = eglGetPlatformDisplay(EGL_PLATFORM_WAYLAND_KHR, dpy, 0); eglInitialize(ed, 0, 0);
    eglBindAPI(EGL_OPENGL_ES_API);
    EGLint ca[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE };
    EGLConfig cfg; EGLint n; eglChooseConfig(ed, ca, &cfg, 1, &n);
    EGLint xa[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLContext ctx = eglCreateContext(ed, cfg, EGL_NO_CONTEXT, xa);
    struct wl_egl_window *ew = wl_egl_window_create(s, W, H);
    EGLSurface es = eglCreateWindowSurface(ed, cfg, (EGLNativeWindowType)ew, 0);
    eglMakeCurrent(ed, es, es, ctx);
    wl_display_roundtrip(dpy);
    int interval = getenv("GLPASS_NOVSYNC") ? 0 : 1; eglSwapInterval(ed, interval);
    printf("GL_RENDERER=%s size=%dx%d mode=%s interval=%d\n", glGetString(GL_RENDERER), W, H, mode, interval);
    GLuint p = prog(); glUseProgram(p); glUniform1i(glGetUniformLocation(p, "t"), 0);
    GLuint vao; glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    GLuint src; glGenTextures(1, &src); glBindTexture(GL_TEXTURE_2D, src);
    unsigned char *px = calloc(1920 * 800, 4); for (int i = 0; i < 1920 * 800 * 4; i++) px[i] = (i * 7) & 255;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1920, 800, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    int fbo16 = !strncmp(mode, "fbo16", 5), fbo8 = !strcmp(mode, "fbo8"); int passes = strstr(mode, "x3") ? 3 : 1;
    GLuint fbt[2] = {0, 0}, fb[2] = {0, 0};
    if (fbo16 || fbo8) for (int i = 0; i < 2; i++) {
        glGenTextures(1, &fbt[i]); glBindTexture(GL_TEXTURE_2D, fbt[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, fbo16 ? GL_RGBA16F : GL_RGBA8, W, H, 0, GL_RGBA, fbo16 ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenFramebuffers(1, &fb[i]); glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbt[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { printf("FBO incomplete\n"); return 1; }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    long frames = 0; double t0 = now(), tend = t0 + secs, worst = 0, tl_ = t0;
    while (now() < tend) {
        wl_display_dispatch_pending(dpy);
        GLuint in = src;
        if (fbo16 || fbo8) for (int i = 0; i < passes; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, fb[i & 1]); glViewport(0, 0, W, H);
            glBindTexture(GL_TEXTURE_2D, in); glDrawArrays(GL_TRIANGLES, 0, 3); in = fbt[i & 1];
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, W, H);
        if (!strcmp(mode, "clear")) { glClearColor(0.1f, 0.2f, 0.3f, 1); glClear(GL_COLOR_BUFFER_BIT); }
        else { glBindTexture(GL_TEXTURE_2D, in); glDrawArrays(GL_TRIANGLES, 0, 3); }
        eglSwapBuffers(ed, es); frames++;
        double t = now(); if (t - tl_ > worst) worst = t - tl_; tl_ = t;
    }
    double el = now() - t0; printf("RESULT mode=%s %dx%d frames=%ld fps=%.1f ms/frame=%.1f worst=%.1f ms\n", mode, W, H, frames, frames / el, 1000 * el / frames, worst * 1000);
    return 0;
}

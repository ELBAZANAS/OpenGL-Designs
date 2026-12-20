// Shared OpenGL helpers: shader building, off-screen targets, PNG output and
// the raw frame recorder used to make the preview videos.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "paint.h"
#include <glad/gl.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>
#include <io.h>
#include <fcntl.h>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

constexpr float PI = 3.14159265358979323846f;

inline GLuint compileStage(GLenum type, const std::string& src, const char* name) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        fprintf(stderr, "[shader error] %s\n%s\n", name, log);
        exit(2);
    }
    return s;
}

// A linked program with cached uniform locations.
struct Program {
    GLuint id = 0;
    mutable std::map<std::string, GLint> loc;
    void build(const char* name, const std::string& vs, const std::string& fs) {
        GLuint v = compileStage(GL_VERTEX_SHADER, vs, name), f = compileStage(GL_FRAGMENT_SHADER, fs, name);
        id = glCreateProgram();
        glAttachShader(id, v); glAttachShader(id, f);
        glLinkProgram(id);
        GLint ok = 0;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[4096];
            glGetProgramInfoLog(id, sizeof log, nullptr, log);
            fprintf(stderr, "[link error] %s\n%s\n", name, log);
            exit(2);
        }
        glDeleteShader(v); glDeleteShader(f);
    }
    void use() const { glUseProgram(id); }
    GLint u(const char* n) const {
        auto it = loc.find(n);
        if (it != loc.end()) return it->second;
        return loc[n] = glGetUniformLocation(id, n);
    }
    void f1(const char* n, float a) const { glUniform1f(u(n), a); }
    void f2(const char* n, float a, float b) const { glUniform2f(u(n), a, b); }
    void f3(const char* n, float a, float b, float c) const { glUniform3f(u(n), a, b, c); }
    void f4(const char* n, float a, float b, float c, float d) const { glUniform4f(u(n), a, b, c, d); }
    void i1(const char* n, int a) const { glUniform1i(u(n), a); }
    void tex(const char* n, int unit, GLuint t, GLenum target = GL_TEXTURE_2D) const {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(target, t);
        glUniform1i(u(n), unit);
    }
};

// Multisampled colour + depth target with a resolved copy. Both the window and
// the recorder read the resolved copy, so a recording matches the live picture.
struct MsaaTarget {
    GLuint fbo = 0, color = 0, depth = 0, rfbo = 0, rtex = 0;
    int w = 0, h = 0;
    void resize(int W, int H, int samples = 8) {
        if (W == w && H == h) return;
        release();
        w = W; h = H;
        GLint maxS = 0; glGetIntegerv(GL_MAX_SAMPLES, &maxS);
        samples = std::min<int>(samples, maxS);
        glGenRenderbuffers(1, &color); glBindRenderbuffer(GL_RENDERBUFFER, color);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, w, h);
        glGenRenderbuffers(1, &depth); glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, w, h);
        glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depth);
        glGenTextures(1, &rtex); glBindTexture(GL_TEXTURE_2D, rtex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenFramebuffers(1, &rfbo); glBindFramebuffer(GL_FRAMEBUFFER, rfbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rtex, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    void release() {
        if (!fbo) return;
        glDeleteFramebuffers(1, &fbo); glDeleteFramebuffers(1, &rfbo);
        glDeleteRenderbuffers(1, &color); glDeleteRenderbuffers(1, &depth);
        glDeleteTextures(1, &rtex);
        fbo = 0; w = h = 0;
    }
    void bind() const { glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, w, h); }
    void resolve() const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rfbo);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    void blitTo(GLuint dst, int W, int H) const {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, rfbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst);
        glBlitFramebuffer(0, 0, w, h, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, dst);
    }
};

inline std::vector<uint8_t> readRGB(GLuint fbo, int w, int h) {   // rows top to bottom
    std::vector<uint8_t> raw((size_t)w * h * 3), out(raw.size());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, raw.data());
    for (int y = 0; y < h; y++) memcpy(&out[(size_t)y * w * 3], &raw[(size_t)(h - 1 - y) * w * 3], (size_t)w * 3);
    return out;
}

inline std::string nextShotName() {
    for (int i = 1;; i++) {
        char n[64]; snprintf(n, sizeof n, "screenshot_%03d.png", i);
        if (FILE* f = fopen(n, "rb")) fclose(f); else return n;
    }
}

// Command line used to produce the screenshots and videos in each folder:
//   program --record SECONDS   raw rgb24 frames on stdout (piped into ffmpeg)
//   program --shot FILE TIME   one PNG taken TIME seconds into the demo
struct CaptureArgs {
    bool record = false, shot = false;
    float seconds = 12, at = 0;
    int fps = 30, w = 1280, h = 720;
    std::string file;
    bool active() const { return record || shot; }
    static CaptureArgs parse(int argc, char** argv) {
        CaptureArgs a;
        for (int i = 1; i < argc; i++) {
            std::string s = argv[i];
            auto num = [&](float d) { return i + 1 < argc ? (float)atof(argv[++i]) : d; };
            if (s == "--record") { a.record = true; a.seconds = num(12); }
            else if (s == "--shot" && i + 2 < argc) { a.shot = true; a.file = argv[++i]; a.at = num(0); }
            else if (s == "--fps") a.fps = (int)num(30);
            else if (s == "--size" && i + 2 < argc) { a.w = (int)num(1280); a.h = (int)num(720); }
        }
        if (a.active()) SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
        if (a.record) _setmode(_fileno(stdout), _O_BINARY);
        return a;
    }
    void emit(GLuint fbo, int W, int H) const {
        auto px = readRGB(fbo, W, H);
        if (record) { fwrite(px.data(), 1, px.size(), stdout); Sleep(4); }   // leave the GPU free for other programs
        else paint::savePNG(file, px.data(), W, H);
    }
};

inline void checkGL(const char* where) {
    for (GLenum e; (e = glGetError()) != GL_NO_ERROR;) fprintf(stderr, "[GL error 0x%04x] %s\n", e, where);
}

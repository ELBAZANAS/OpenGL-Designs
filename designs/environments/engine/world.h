// Parts the game is made of: sounds, solid boxes, things to use, loose objects,
// doors, seats and the board that can be written on.
#pragma once
#include "render.h"
#include <glm/gtc/quaternion.hpp>
#include <mmsystem.h>
#pragma comment(lib, "winmm")
using glm::quat;

inline float approach(float a, float b, float d) { return a < b ? std::min(a + d, b) : std::max(a - d, b); }
inline float ease(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float ss(float a, float b, float x) { return ease((x - a) / (b - a)); }

// Short sounds computed at start-up and played through the Windows SDK.
struct Sounds {
    std::map<std::string, std::vector<uint8_t>> w;
    bool on = true;
    void make(const char* name, float sec, float gain, const std::function<float(float)>& f) {
        const int R = 22050; int n = int(sec * R);
        std::vector<uint8_t> d(44 + n * 2);
        auto u32 = [&](int o, uint32_t v) { memcpy(&d[o], &v, 4); };
        auto u16 = [&](int o, uint16_t v) { memcpy(&d[o], &v, 2); };
        memcpy(&d[0], "RIFF", 4); u32(4, 36 + n * 2); memcpy(&d[8], "WAVEfmt ", 8); u32(16, 16); u16(20, 1); u16(22, 1);
        u32(24, R); u32(28, R * 2); u16(32, 2); u16(34, 16); memcpy(&d[36], "data", 4); u32(40, n * 2);
        for (int i = 0; i < n; i++) { int16_t s = int16_t(std::clamp(f(i / (float)R) * gain, -1.f, 1.f) * 32000); memcpy(&d[44 + i * 2], &s, 2); }
        w[name] = d;
    }
    void init() {
        auto nz = [](float t) { return hash1(std::floor(t * 22050)) * 2 - 1; };
        static float lp = 0;
        make("step", .09f, .10f, [=](float t) { lp += (nz(t) - lp) * .12f; return lp * std::exp(-t * 45) * 3; });
        make("click", .05f, .16f, [=](float t) { return nz(t) * std::exp(-t * 160) + std::sin(t * 9000) * std::exp(-t * 130) * .4f; });
        make("door", .5f, .16f, [=](float t) { lp += (nz(t) - lp) * .06f; return lp * 3 * std::sin(std::min(t / .5f, 1.f) * PI) + std::exp(-std::fabs(t - .42f) * 90) * nz(t) * .7f; });
        make("bounce", .14f, .22f, [=](float t) { return std::sin(2 * PI * (150 - 260 * t) * t) * std::exp(-t * 28); });
        make("star", .6f, .16f, [=](float t) { float f = t < .1f ? 988.f : t < .2f ? 1319.f : 1760.f; return std::sin(2 * PI * f * t) * std::exp(-t * 4); });
        make("bell", 1.6f, .13f, [=](float t) { return (std::sin(2 * PI * 1480 * t) + .7f * std::sin(2 * PI * 2210 * t) + .4f * std::sin(2 * PI * 3170 * t)) * (.5f + .5f * std::sin(2 * PI * 17 * t)) * std::min(1.f, (1.6f - t) * 4) * .5f; });
        make("page", .22f, .10f, [=](float t) { lp += (nz(t) - lp) * .5f; return lp * std::sin(std::min(t / .22f, 1.f) * PI); });
    }
    void play(const char* n) { if (on) PlaySoundA((LPCSTR)w[n].data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
};

struct Col { vec3 c, h; float yaw = 0; bool on = true; };                        // solid box, turned about the vertical axis
struct Act { Node* n; mat4 M; vec3 h; std::function<std::string()> label; std::function<void()> use; float reach = 2.5f; };
struct Prop {                                                                    // something to pick up and throw
    Node* n; std::string name; vec3 p, v{ 0 }; quat q{ 1, 0, 0, 0 }; vec3 w{ 0 };
    float r = .1f; bool flat = false; float bounce = .5f; bool rest = true; vec3 home; quat homeQ;
};
struct Seat { vec3 eye; float yaw; vec3 out; };
struct Door { Node* n; mat4 base; float ang = 0, want = 0, open = 100; int col = -1; vec3 hinge, half; float yaw0 = 0; };
struct ViewP { const char* name; vec3 feet; float yaw, pitch; };
struct Key { float t; vec3 p, look; float fov = 62; };

// The writing surface. Lessons are painted once, then "written" line by line.
struct Board {
    int w = 0, h = 0, bands = 9, lesson = -1;
    std::vector<uint8_t> px; GLuint tex = 0; mat4 M; float bw = 1, bh = 1, reveal = 1;
    std::vector<std::vector<uint8_t>> lessons; std::vector<std::string> names;
    bool dirty = false, drawing = false; int dx0 = 1 << 30, dy0 = 1 << 30, dx1 = 0, dy1 = 0; vec2 last{ -1 };

    void create(int W, int H, float width, float height) { w = W; h = H; bw = width; bh = height; px.assign((size_t)w * h * 4, 0); tex = Renderer::picture(px.data(), w, h); }
    void add(const std::string& n, const std::function<void(paint::Canvas&)>& f) { paint::Canvas c(w, h); c.clear({ 0, 0, 0, 0 }); f(c); lessons.push_back(c.rgba()); names.push_back(n); }
    void mark(int x0, int y0, int x1, int y1) {
        dx0 = std::min(dx0, std::max(x0, 0)); dy0 = std::min(dy0, std::max(y0, 0)); dx1 = std::max(dx1, std::min(x1, w)); dy1 = std::max(dy1, std::min(y1, h));
        dirty = dx1 > dx0 && dy1 > dy0;
    }
    void clear() { std::fill(px.begin(), px.end(), (uint8_t)0); reveal = 1; mark(0, 0, w, h); }
    void show(int k, bool animate) { clear(); lesson = (k + (int)lessons.size()) % (int)lessons.size(); if (animate) reveal = 0; else px = lessons[lesson]; }
    void copy(float a, float b) {
        for (int k = (int)a; k <= std::min((int)b, bands - 1); k++) {
            int y1 = h - k * h / bands, y0 = h - (k + 1) * h / bands, x0 = k == (int)a ? int((a - k) * w) : 0, x1 = k == (int)b ? int((b - k) * w) : w;
            if (x1 <= x0) continue;
            for (int y = y0; y < y1; y++) memcpy(&px[(size_t)(y * w + x0) * 4], &lessons[lesson][(size_t)(y * w + x0) * 4], (size_t)(x1 - x0) * 4);
            mark(x0, y0, x1, y1);
        }
    }
    void update(float dt) {
        if (reveal < 1) { float a = reveal * bands; reveal = std::min(1.f, reveal + dt / 9); copy(a, reveal * bands); }
        if (!dirty) return;
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glPixelStorei(GL_UNPACK_ROW_LENGTH, w);
        glTexSubImage2D(GL_TEXTURE_2D, 0, dx0, dy0, dx1 - dx0, dy1 - dy0, GL_RGBA, GL_UNSIGNED_BYTE, &px[(size_t)(dy0 * w + dx0) * 4]);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); glGenerateMipmap(GL_TEXTURE_2D);
        dirty = false; dx0 = dy0 = 1 << 30; dx1 = dy1 = 0;
    }
    void dab(vec2 p, float r, vec3 c, bool erase) {
        int x0 = std::max(0, int(p.x - r - 1)), x1 = std::min(w, int(p.x + r + 2)), y0 = std::max(0, int(p.y - r - 1)), y1 = std::min(h, int(p.y + r + 2));
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
            float k = std::clamp(r + .5f - glm::length(vec2(x + .5f, y + .5f) - p), 0.f, 1.f);
            if (k <= 0) continue;
            uint8_t* o = &px[(size_t)(y * w + x) * 4];
            if (erase) { o[3] = uint8_t(o[3] * (1 - k)); continue; }
            for (int i = 0; i < 3; i++) o[i] = uint8_t(o[3] ? o[i] + (c[i] * 255 - o[i]) * k : c[i] * 255);
            o[3] = uint8_t(std::max(o[3] / 255.f, k) * 255);
        }
        mark(x0, y0, x1, y1);
    }
    void stroke(vec2 uv, float r, vec3 c, bool erase) {
        vec2 p = uv * vec2(w, h), a = drawing ? last : p;
        int n = std::max(1, int(glm::length(p - a) / std::max(1.f, r * .35f)));
        for (int i = 1; i <= n; i++) dab(a + (p - a) * (i / (float)n), r, c, erase);
        last = p; drawing = true;
    }
    bool hit(vec3 o, vec3 d, vec2& uv, float& t) const {
        mat4 I = glm::inverse(M); vec3 a(I * vec4(o, 1)), b(I * vec4(d, 0));
        if (std::fabs(b.z) < 1e-5f) return false;
        t = -a.z / b.z; vec3 q = a + b * t; uv = vec2(q.x / bw + .5f, q.y / bh + .5f);
        return t > 0 && uv.x > 0 && uv.x < 1 && uv.y > 0 && uv.y < 1;
    }
};

// Pixel-space 2D layer: anti-aliased rounded boxes, lines, circles and text,
// plus a few clickable controls. Works in FreeGLUT and GLFW programs alike.
#pragma once
#include "gl_common.h"

struct RGBA { float r, g, b, a; };
inline RGBA rgb(uint32_t v, float a = 1) { return { ((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, a }; }
inline RGBA mixc(RGBA a, RGBA b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t }; }

class UI {
    struct V { float x, y, u, v, r, g, b, a, hw, hh, rad, kind; };
    struct Glyph { float u0, v0, u1, v1, w, h, adv; };
    struct Font { GLuint tex = 0; std::map<uint32_t, Glyph> g; };
    std::vector<V> buf;
    std::map<int, Font> fonts;
    GLuint vao = 0, vbo = 0, cur = 0;
    Program prog;
public:
    int W = 1, H = 1;
    float mx = -1, my = -1;             // pointer position in pixels
    bool down = false, pressed = false; // button held / went down this frame
    int active = 0, nextId = 0;         // control that owns the pointer

    void init() {
        prog.build("ui", R"(#version 330 core
layout(location=0) in vec2 p; layout(location=1) in vec2 t; layout(location=2) in vec4 c; layout(location=3) in vec4 q;
uniform vec2 res; out vec2 uv; out vec4 col; flat out vec4 par;
void main(){ uv=t; col=c; par=q; gl_Position=vec4(p.x/res.x*2.0-1.0, 1.0-p.y/res.y*2.0, 0, 1); })",
R"(#version 330 core
in vec2 uv; in vec4 col; flat in vec4 par; uniform sampler2D tex; out vec4 o;
float box(vec2 p, vec2 b, float r){ vec2 q=abs(p)-b+r; return length(max(q,0.0))+min(max(q.x,q.y),0.0)-r; }
void main(){
  float k=par.w; o=col;
  if(k<0.5) o.a*=clamp(0.5-box(uv,par.xy,par.z),0.0,1.0);
  else if(k<1.5) o.a*=texture(tex,uv).r;
  else if(k<2.5) o*=texture(tex,uv);
  else if(k<99.0){ float w=k-10.0; o.a*=clamp(0.5+w*0.5-abs(box(uv,par.xy,par.z)+w*0.5),0.0,1.0); }
  else { float s=k-100.0; float d=box(uv,par.xy,par.z); o.a*=1.0-smoothstep(-s,s,d); }
})");
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        int off = 0, n[4] = { 2, 2, 4, 4 };
        for (int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, n[i], GL_FLOAT, GL_FALSE, sizeof(V), (void*)(size_t)(off * 4));
            off += n[i];
        }
        glBindVertexArray(0);
    }
    void begin(int w, int h) { W = w; H = h; nextId = 0; if (!down) active = 0; buf.clear(); cur = 0; }
    void end() { flush(); pressed = false; }
    void flush() {
        if (buf.empty()) return;
        glUseProgram(prog.id); prog.f2("res", (float)W, (float)H); prog.tex("tex", 0, cur);
        GLboolean dt = glIsEnabled(GL_DEPTH_TEST), cf = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, buf.size() * sizeof(V), buf.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)buf.size());
        glBindVertexArray(0); glUseProgram(0); glBindBuffer(GL_ARRAY_BUFFER, 0);
        if (dt) glEnable(GL_DEPTH_TEST);
        if (cf) glEnable(GL_CULL_FACE);
        buf.clear();
    }
    void need(GLuint t) { if (cur != t && cur) flush(); cur = t; }
    void quad(const V& a, const V& b, const V& c, const V& d) { V v[6] = { a, b, c, a, c, d }; buf.insert(buf.end(), v, v + 6); }
    void shape(float x, float y, float w, float h, float r, RGBA c, float kind, float pad) {
        float hw = w / 2, hh = h / 2, cx = x + hw, cy = y + hh, ex = hw + pad, ey = hh + pad;
        r = std::min(r, std::min(hw, hh));
        auto m = [&](float sx, float sy) { return V{ cx + sx * ex, cy + sy * ey, sx * ex, sy * ey, c.r, c.g, c.b, c.a, hw, hh, r, kind }; };
        quad(m(-1, -1), m(1, -1), m(1, 1), m(-1, 1));
    }
    void box(float x, float y, float w, float h, RGBA c, float r = 0) { shape(x, y, w, h, r, c, 0, 1); }
    void outline(float x, float y, float w, float h, RGBA c, float r = 0, float t = 1) { shape(x, y, w, h, r, c, 10 + t, 1); }
    void shadow(float x, float y, float w, float h, float r, float blur, float a) { shape(x, y, w, h, r, { 0, 0, 0, a }, 100 + blur, blur); }
    void circle(float x, float y, float r, RGBA c) { box(x - r, y - r, 2 * r, 2 * r, c, r); }
    void ring(float x, float y, float r, RGBA c, float t) { outline(x - r, y - r, 2 * r, 2 * r, c, r, t); }
    void line(float x0, float y0, float x1, float y1, float t, RGBA c) {
        float dx = x1 - x0, dy = y1 - y0, L = std::sqrt(dx * dx + dy * dy);
        if (L < 1e-4f) return;
        dx /= L; dy /= L;
        float hw = L / 2 + t / 2, hh = t / 2, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        auto m = [&](float sx, float sy) {
            float a = sx * (hw + 1), b = sy * (hh + 1);
            return V{ cx + dx * a - dy * b, cy + dy * a + dx * b, a, b, c.r, c.g, c.b, c.a, hw, hh, hh, 0 };
        };
        quad(m(-1, -1), m(1, -1), m(1, 1), m(-1, 1));
    }
    void arrow(float x0, float y0, float x1, float y1, float t, RGBA c, float head = 9) {
        line(x0, y0, x1, y1, t, c);
        float a = std::atan2(y1 - y0, x1 - x0);
        for (float s : { 2.6f, -2.6f }) line(x1, y1, x1 + head * std::cos(a + s), y1 + head * std::sin(a + s), t, c);
    }
    void image(GLuint t, float x, float y, float w, float h, RGBA c = { 1, 1, 1, 1 }) {
        need(t);
        auto m = [&](float a, float b) { return V{ x + a * w, y + b * h, a, 1 - b, c.r, c.g, c.b, c.a, 0, 0, 0, 2 }; };
        quad(m(0, 0), m(1, 0), m(1, 1), m(0, 1));
    }
    // face: 0 regular, 1 bold, 2 monospace, 3 serif italic (for formulas)
    Font& font(int px, int face) {
        Font& f = fonts[px * 8 + face];
        if (f.tex) return f;
        namespace gp = Gdiplus;
        paint::init();
        const wchar_t* fam = face == 2 ? L"Consolas" : face == 3 ? L"Cambria" : L"Segoe UI";
        int style = face == 1 ? gp::FontStyleBold : face == 3 ? gp::FontStyleItalic : 0;
        std::vector<uint32_t> cps;
        for (uint32_t c = 32; c < 127; c++) cps.push_back(c);
        for (uint32_t c : { 0xB0, 0xB1, 0xB2, 0xB3, 0xB7, 0xB9, 0xD7, 0x3C0, 0x3B8, 0x3B1, 0x3B2, 0x3C6, 0x3C9, 0x3BB, 0x394, 0x3C1, 0x2013, 0x2014, 0x2018, 0x2019, 0x2022, 0x2026,
                            0x2190, 0x2191, 0x2192, 0x2193, 0x2212, 0x221A, 0x2248, 0x2260, 0x2264, 0x2265, 0x207B }) cps.push_back(c);
        int cell = px * 2 + 4, cols = 12, rows = ((int)cps.size() + cols - 1) / cols, tw = cell * cols, th = cell * rows;
        paint::Canvas cv(tw, th);
        cv.clear({ 0, 0, 0, 255 });
        cv.g.SetTextRenderingHint(gp::TextRenderingHintAntiAliasGridFit);
        cv.g.SetPixelOffsetMode(gp::PixelOffsetModeNone);
        gp::FontFamily ff(fam); gp::Font gf(&ff, (float)px, style, gp::UnitPixel);
        gp::StringFormat sf(gp::StringFormat::GenericTypographic()); sf.SetFormatFlags(sf.GetFormatFlags() | gp::StringFormatFlagsMeasureTrailingSpaces);
        gp::SolidBrush white(gp::Color(255, 255, 255, 255));
        for (size_t i = 0; i < cps.size(); i++) {
            wchar_t ch = (wchar_t)cps[i];
            float x = float((i % cols) * cell) + std::floor(px * .5f), y = float((i / cols) * cell) + 2;
            gp::RectF b;
            cv.g.MeasureString(&ch, 1, &gf, gp::PointF(0, 0), &sf, &b);
            cv.g.DrawString(&ch, 1, &gf, gp::PointF(x, y), &sf, &white);
            float x0 = float((i % cols) * cell), y0 = float((i / cols) * cell);
            f.g[cps[i]] = { x0 / tw, 1 - y0 / th, (x0 + cell) / tw, 1 - (y0 + cell) / th, (float)cell, (float)cell, b.Width };
        }
        auto d = cv.rgba();
        glGenTextures(1, &f.tex); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, f.tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, d.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return f;
    }
    static uint32_t next(const std::string& s, size_t& i) {
        unsigned char c = s[i++];
        if (c < 0x80) return c;
        int n = c >= 0xE0 ? 2 : 1;
        uint32_t v = c & (n == 2 ? 15 : 31);
        while (n-- && i < s.size()) v = v << 6 | (s[i++] & 63);
        return v;
    }
    float textW(const std::string& s, int px, int face = 0) {
        Font& f = font(px, face); float w = 0;
        for (size_t i = 0; i < s.size();) { auto it = f.g.find(next(s, i)); if (it != f.g.end()) w += it->second.adv; }
        return w;
    }
    // (x, y) is the top-left corner of the line; align 1 = centred, 2 = right.
    void text(const std::string& s, float x, float y, int px, RGBA c, int face = 0, int align = 0) {
        Font& f = font(px, face);
        need(f.tex);
        if (align) x -= textW(s, px, face) * (align == 1 ? .5f : 1);
        x = std::round(x); y = std::round(y);
        for (size_t i = 0; i < s.size();) {
            auto it = f.g.find(next(s, i));
            if (it == f.g.end()) continue;
            const Glyph& g = it->second;
            float X = std::round(x) - std::floor(px * .5f), Y = y - 2;
            auto m = [&](float a, float b) { return V{ X + a * g.w, Y + b * g.h, a ? g.u1 : g.u0, b ? g.v1 : g.v0, c.r, c.g, c.b, c.a, 0, 0, 0, 1 }; };
            quad(m(0, 0), m(1, 0), m(1, 1), m(0, 1));
            x += g.adv;
        }
    }
    // Word-wrapped paragraph; returns the y just below it.
    float para(const std::string& s, float x, float y, float w, int px, RGBA c, float lead = 1.45f, int face = 0) {
        std::string line, word;
        auto put = [&] {
            std::string t = line.empty() ? word : line + " " + word;
            if (!line.empty() && textW(t, px, face) > w) { text(line, x, y, px, c, face); y += px * lead; line = word; }
            else line = t;
            word.clear();
        };
        for (char ch : s) { if (ch == ' ') put(); else word += ch; }
        put();
        text(line, x, y, px, c, face);
        return y + px * lead;
    }
    bool hover(float x, float y, float w, float h) const { return mx >= x && mx < x + w && my >= y && my < y + h; }
    bool button(const std::string& s, float x, float y, float w, float h, bool on, RGBA base, RGBA accent, RGBA ink) {
        int id = ++nextId; bool hv = hover(x, y, w, h), hit = hv && pressed;
        if (hit) active = id;
        RGBA c = on ? accent : base;
        if (hv) c = mixc(c, { 1, 1, 1, c.a }, .12f);
        box(x, y, w, h, c, 7);
        text(s, x + w / 2, y + h / 2 - 10, 14, on ? rgb(0xffffff) : ink, on ? 1 : 0, 1);
        return hit;
    }
    bool check(const std::string& s, float x, float y, bool& v, RGBA ink, RGBA accent) {
        int id = ++nextId; bool hv = hover(x, y, 26 + textW(s, 14), 20);
        box(x, y + 1, 18, 18, v ? accent : RGBA{ ink.r, ink.g, ink.b, .22f }, 4);
        if (v) { line(x + 4.5f, y + 10, x + 8, y + 13.5f, 2, rgb(0xffffff)); line(x + 8, y + 13.5f, x + 14, y + 6.5f, 2, rgb(0xffffff)); }
        text(s, x + 26, y, 14, ink);
        if (hv && pressed) { active = id; v = !v; return true; }
        return false;
    }
    bool slider(float x, float y, float w, float& v, float lo, float hi, RGBA track, RGBA accent) {
        int id = ++nextId;
        if (hover(x - 8, y - 10, w + 16, 22) && pressed) active = id;
        bool ch = false;
        if (active == id && down) { float n = lo + (hi - lo) * std::clamp((mx - x) / w, 0.f, 1.f); ch = n != v; v = n; }
        float t = std::clamp((v - lo) / (hi - lo), 0.f, 1.f);
        box(x, y - 2, w, 5, track, 2.5f); box(x, y - 2, w * t, 5, accent, 2.5f);
        circle(x + w * t, y + .5f, 8, rgb(0xffffff)); circle(x + w * t, y + .5f, 5, accent);
        return ch;
    }
};

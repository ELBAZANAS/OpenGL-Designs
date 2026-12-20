// Shared frame for the seven animations of figure 4.44: studio scene, side card,
// parameter sliders and buttons. Each main.cpp adds the motion itself.
#pragma once
#include "app3d.h"

struct AnimApp : App3D {
    struct Param { std::string name; float* v; float lo, hi, start; const char* fmt; bool restart; };
    struct Toggle { std::string name; int key; bool* v; std::function<void()> act; };
    Studio st; Mesh floorMesh, ball, unitBox;
    std::vector<Param> params; std::vector<Toggle> toggles;
    std::string figure, heading, about; std::vector<std::string> live;    // live = formulas with current values
    float floorY = 0, fade = 26; bool slow = false; float cardH = 300;
    const Material teal{ lin(0x12a5ab), .22f }, plate{ lin(0x8cc3c8), .45f }, dark{ lin(0x35464f), .4f };

    virtual void setup() = 0;                 // texts, sliders, meshes, camera
    virtual void restart() = 0;
    virtual void step(float dt) = 0;
    virtual void scene() = 0;                 // st.add(...)
    virtual void overlay() {}                 // lines, after the meshes
    virtual void labels() {}                  // ui text attached to 3D points
    virtual void tour(float) {}

    void param(const char* n, float* v, float lo, float hi, const char* f, bool re = false) { params.push_back({ n, v, lo, hi, *v, f, re }); }
    void toggle(const char* n, int k, bool* v, std::function<void()> f = nullptr) { toggles.push_back({ n, k, v, f }); }
    void init() override {
        st.init();
        Builder f; f.box({ 0, -.5f, 0 }, { 60, .5f, 60 }); floorMesh = f.mesh();
        Builder b; b.sphere({ 0, 0, 0 }, 1, 96, 48); ball = b.mesh();
        Builder c; c.box({ 0, 0, 0 }, { 1, 1, 1 }); unitBox = c.mesh();
        toggle("R  Restart", GLFW_KEY_R, nullptr, [this] { restart(); });
        toggle("M  Slow motion", GLFW_KEY_M, &slow);
        setup(); restart();
    }
    void update(float dt) override {
        if (slow) dt *= .25f;
        // Small fixed steps keep the motion exact at any frame rate.
        for (int n = std::max(1, (int)std::ceil(dt / .002f)), i = 0; i < n && dt > 0; i++) step(dt / n);
    }
    void key(int k) override { for (auto& t : toggles) if (t.key == k) { if (t.v) *t.v = !*t.v; if (t.act) t.act(); } if (k == GLFW_KEY_W) wire = !wire; }
    void demo(float t) override { tour(t); }
    bool overUi(float x, float y) override { return help && x < 384 && y < cardH + 40; }
    void boxAt(vec3 c, vec3 h, const Material& m, const mat4& pre = mat4(1)) { st.add(unitBox, pre * glm::scale(glm::translate(mat4(1), c), h), m); }
    void ballAt(vec3 c, float r, const glm::quat& q, Material m, bool stripes = true) { m.pattern = stripes; st.add(ball, glm::translate(mat4(1), c) * glm::mat4_cast(q) * glm::scale(mat4(1), vec3(r)), m); }
    void label(vec3 p, const std::string& s, RGBA c = rgb(0x16202c), int px = 15, float dy = 0) {
        vec2 q; if (!screen(p, q)) return;
        float w = ui.textW(s, px, 1); ui.box(q.x - w / 2 - 7, q.y - px * .85f + dy, w + 14, px * 1.6f, rgb(0xffffff, .78f), 6); ui.text(s, q.x, q.y - px * .78f + dy, px, c, 1, 1);
    }
    void draw() override {
        Material fl{ lin(0xd3dfe6), .55f }; fl.pattern = 2;
        st.W = W; st.H = H; st.V = cam.view(); st.P = glm::perspective(glm::radians(cam.fov), W / (float)H, .1f, 300.f); st.eye = cam.eye();
        // Shift the scene to the right of the card.
        shiftX = help && W > 1000 ? 172.f : 0;
        if (shiftX) st.P = glm::translate(mat4(1), vec3(2 * shiftX / W, 0, 0)) * st.P;
        st.add(floorMesh, glm::translate(mat4(1), vec3(std::round(st.center.x), floorY, std::round(st.center.z))), fl);
        scene(); st.render(rt, wire, fade); overlay();
        glDisable(GL_DEPTH_TEST);
        ui.begin(W, H); labels();
        RGBA ink = rgb(0x16202c), soft = rgb(0x4c5c6c), acc = rgb(0x0b7a83), base = rgb(0xdbe6ec);
        if (help) {
            float x = 20, y = 20, w = 344, X = x + 20, Y = y + 16;
            ui.shadow(x, y + 4, w, cardH, 14, 12, .16f); ui.box(x, y, w, cardH, rgb(0xffffff, .95f), 14);
            ui.text(figure, X, Y, 13, acc, 1); Y += 21;
            Y = ui.para(heading, X, Y, w - 40, 23, ink, 1.3f, 1) + 5;
            Y = ui.para(about, X, Y, w - 40, 14, soft) + 10;
            float lh = live.size() * 23.f + 16; ui.box(X - 6, Y, w - 28, lh, rgb(0xeaf3f5), 8); Y += 8;
            for (auto& s : live) { ui.text(s, X + 4, Y, 14, ink, 2); Y += 23; }
            Y += 18;
            for (auto& p : params) {
                char b[64]; snprintf(b, sizeof b, p.fmt, *p.v);
                ui.text(p.name, X, Y, 14, ink); ui.text(b, X + w - 40, Y, 14, acc, 1, 2);
                if (ui.slider(X + 8, Y + 30, w - 56, *p.v, p.lo, p.hi, rgb(0xcbd8e0), acc) && p.restart) restart();
                Y += 47;
            }
            float bw = (w - 48) / 2, bx = X; int i = 0;
            auto B = [&](const std::string& s, bool on) { bool r = ui.button(s, bx, Y, bw, 32, on, base, acc, ink); if (++i % 2) bx += bw + 8; else { bx = X; Y += 40; } return r; };
            if (B(paused ? "Space  Play" : "Space  Pause", paused)) paused = !paused;
            for (auto& t : toggles) if (B(t.name, t.v && *t.v)) { if (t.v) *t.v = !*t.v; if (t.act) t.act(); }
            if (i % 2) Y += 40;
            cardH = Y - y + 10;
        }
        ui.text("Drag: look around   Right drag: move   Wheel: zoom   W: wireframe   H: hide panel   P: screenshot   F: full screen", W - 20, H - 28, 12, soft, 0, 2);
        drawToast(); ui.end();
    }
};
// Integrates rolling without slipping: the spin axis is up x direction.
inline glm::quat roll(const glm::quat& q, vec3 dir, vec3 up, float dist, float r) {
    return dist == 0 ? q : glm::normalize(glm::angleAxis(dist / r, glm::normalize(glm::cross(up, dir))) * q);
}
inline std::string fmtv(const char* f, float a, float b = 0, float c = 0) { char s[128]; snprintf(s, sizeof s, f, a, b, c); return s; }

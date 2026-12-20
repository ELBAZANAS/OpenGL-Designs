// Task 5 - Visualization of 3D functions z = f(x, y): a coloured, lit surface with
// grid lines, contour lines, axes, a value probe and a moving cross-section.
#include "app3d.h"

struct Func { const char* name; const char* formula; float range, scale; std::function<float(float, float, float)> f; };

struct SurfaceApp : App3D {
    Program surf, plain; Mesh mesh; GLuint lvao = 0, lvbo = 0;
    std::vector<Func> fn; int cur = 0, prev = 0, cmap = 0; float morph = 1, res = 120, amp = 1, flow = 1, phase = 0, cut = 0;
    bool meshOn = true, contour = false, axes = true, dark = false, section = false, spin = false; float cardH = 600;
    float zlo = -1, zhi = 1; std::vector<Vtx> vv; std::vector<uint32_t> ii; int builtN = 0; vec3 probe{ 0 }; bool hit = false; mat4 V, P;
    static constexpr float S = 5;                        // the domain is drawn 10 units wide

    void init() override {
        fn = {
            { "Sine wave", "z = sin(x + t)", 3 * PI, 1.0f, [](float x, float, float t) { return std::sin(x + t); } },
            { "Egg box", "z = sin(x + t) cos(y)", 2 * PI, .9f, [](float x, float y, float t) { return std::sin(x + t) * std::cos(y); } },
            { "Ripple", "z = cos(r \xE2\x88\x92 t) / (1 + r/4)", 12, 1.6f, [](float x, float y, float t) { float r = std::sqrt(x * x + y * y); return std::cos(r - t) / (1 + r / 4); } },
            { "Sombrero", "z = sin(r) / r", 12, 3.2f, [](float x, float y, float t) { float r = std::sqrt(x * x + y * y) + 1e-4f; return std::sin(r) / r * (.75f + .25f * std::cos(t)); } },
            { "Saddle", "z = x\xC2\xB2 \xE2\x88\x92 y\xC2\xB2", 1, 1.8f, [](float x, float y, float t) { float a = t * .3f, u = x * std::cos(a) - y * std::sin(a), v = x * std::sin(a) + y * std::cos(a); return u * u - v * v; } },
            { "Monkey saddle", "z = x\xC2\xB3 \xE2\x88\x92 3xy\xC2\xB2", 1, 1.0f, [](float x, float y, float t) { float a = t * .3f, u = x * std::cos(a) - y * std::sin(a), v = x * std::sin(a) + y * std::cos(a); return u * u * u - 3 * u * v * v; } },
            { "Peaks", "three Gaussian hills and dips", 3, .32f, [](float x, float y, float t) { float s = .85f + .15f * std::sin(t);
                return s * 3 * (1 - x) * (1 - x) * std::exp(-x * x - (y + 1) * (y + 1)) - 10 * (x / 5 - x * x * x - y * y * y * y * y) * std::exp(-x * x - y * y) - std::exp(-(x + 1) * (x + 1) - y * y) / 3; } },
            { "Two sources", "z = sin(r1 \xE2\x88\x92 t) + sin(r2 \xE2\x88\x92 t)", 14, .55f, [](float x, float y, float t) { return std::sin(std::hypot(x - 5, y) - t) + std::sin(std::hypot(x + 5, y) - t); } },
        };
        surf.build("surface", R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 g; uniform mat4 V,P; out vec3 wp,wn; out vec2 gc;
void main(){ wp=p; wn=n; gc=g; gl_Position=P*V*vec4(p,1); })",
R"(#version 330 core
in vec3 wp,wn; in vec2 gc; out vec4 o; uniform vec3 eye; uniform float lo,hi,cut; uniform int cmap; uniform bool meshOn,contour,dark,section;
vec3 jet(float t){ vec3 c=clamp(vec3(1.5)-abs(4.0*t-vec3(3,2,1)),0.0,1.0); return c; }
vec3 rainbow(float t){ vec3 a[5]=vec3[5](vec3(0,0.05,1),vec3(0,1,1),vec3(0,1,0),vec3(1,1,0),vec3(1,0,0)); float f=clamp(t,0.0,0.9999)*4.0; int i=int(f); return mix(a[i],a[i+1],f-float(i)); }
vec3 viridis(float t){ return vec3(0.2777,0.0054,0.3341)+t*(vec3(0.1051,1.4046,1.3846)+t*(vec3(-0.3309,0.2148,0.0951)+t*(vec3(-4.6342,-5.7991,-19.3324)+t*(vec3(6.2283,14.1799,56.6906)+t*(vec3(4.7764,-13.7451,-65.353)+t*vec3(-5.4355,4.6459,26.3124)))))); }
vec3 ice(float t){ return mix(mix(vec3(0.03,0.09,0.28),vec3(0.10,0.55,0.78),smoothstep(0.0,0.55,t)),vec3(0.96,0.99,1.0),smoothstep(0.45,1.0,t)); }
void main(){
  if(section && wp.z>cut) discard;
  float t=clamp((wp.y-lo)/max(hi-lo,1e-4),0.0,1.0); vec3 c=cmap==0?rainbow(t):cmap==1?jet(t):cmap==2?viridis(t):ice(t);
  vec3 n=normalize(wn), v=normalize(eye-wp); if(dot(n,v)<0.0) n=-n;
  vec3 l=normalize(vec3(-0.35,1.0,0.5)), h=normalize(l+v);
  float d=0.62+0.42*max(dot(n,l),0.0); c=c*d+vec3(0.22)*pow(max(dot(n,h),0.0),60.0);
  if(contour){ float k=t*14.0, w=fwidth(k); c=mix(c,vec3(1.0),0.85*(1.0-smoothstep(w*0.8,w*1.8,abs(fract(k+0.5)-0.5)))); }
  if(meshOn){ vec2 w=fwidth(gc), g=abs(fract(gc+0.5)-0.5); vec2 m=1.0-smoothstep(w*0.5,w*1.3,g); m*=1.0-smoothstep(0.25,0.6,w); c=mix(c,vec3(0.03),0.62*max(m.x,m.y)); }
  if(section && wp.z>cut-0.05) c=vec3(1.0,0.35,0.15);
  o=vec4(c,1);
})");
        plain.build("plain", "#version 330 core\nlayout(location=0) in vec3 p; uniform mat4 VP; void main(){ gl_Position=VP*vec4(p,1); }", "#version 330 core\nuniform vec4 c; out vec4 o; void main(){ o=c; }");
        glGenVertexArrays(1, &lvao); glGenBuffers(1, &lvbo);
        cam.yaw = 24; cam.pitch = 30; cam.dist = 21; cam.minD = 4; cam.maxD = 50; cam.target = { 0, -.9f, 0 };
    }
    float height(int k, float X, float Z) const { const Func& f = fn[k]; return amp * f.scale * f.f(X / S * f.range, -Z / S * f.range, phase); }
    float value(float X, float Z) const { float b = height(cur, X, Z); if (morph >= 1) return b; float u = morph * morph * (3 - 2 * morph); return height(prev, X, Z) * (1 - u) + b * u; }
    void choose(int k) { k = (k + (int)fn.size()) % (int)fn.size(); if (k == cur) return; prev = cur; cur = k; morph = 0; }
    void update(float dt) override { phase += dt * flow * 1.6f; morph = std::min(1.f, morph + (dt > 0 ? dt : .016f) * 1.2f); if (spin) cam.yaw += dt * 14; build(); }
    void build() {
        int n = (int)res; vv.resize((n + 1) * (n + 1)); zlo = 1e9f; zhi = -1e9f;
        std::vector<float> z((n + 3) * (n + 3)); float h = 2 * S / n;
        for (int j = -1; j <= n + 1; j++) for (int i = -1; i <= n + 1; i++) z[(j + 1) * (n + 3) + i + 1] = value(-S + i * h, -S + j * h);
        for (int j = 0; j <= n; j++) for (int i = 0; i <= n; i++) {
            auto Z = [&](int a, int b) { return z[(j + b + 1) * (n + 3) + i + a + 1]; };
            float y = Z(0, 0); zlo = std::min(zlo, y); zhi = std::max(zhi, y);
            // Central differences give the surface normal.
            vv[j * (n + 1) + i] = { { -S + i * h, y, -S + j * h }, glm::normalize(vec3(Z(-1, 0) - Z(1, 0), 2 * h, Z(0, -1) - Z(0, 1))), { i * 40.f / n, j * 40.f / n } };
        }
        if (n != builtN) { ii.clear(); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { uint32_t a = j * (n + 1) + i, c = a + n + 1; for (uint32_t k : { a, c, c + 1, a, c + 1, a + 1 }) ii.push_back(k); } builtN = n; }
        mesh.upload(vv, ii, GL_DYNAMIC_DRAW);
    }
    void key(int k) override {
        if (k >= GLFW_KEY_1 && k <= GLFW_KEY_8) choose(k - GLFW_KEY_1);
        if (k == GLFW_KEY_N) choose(cur + 1); if (k == GLFW_KEY_B) choose(cur - 1);
        if (k == GLFW_KEY_M) meshOn = !meshOn; if (k == GLFW_KEY_K) contour = !contour; if (k == GLFW_KEY_A) axes = !axes;
        if (k == GLFW_KEY_C) cmap = (cmap + 1) % 4; if (k == GLFW_KEY_D) dark = !dark; if (k == GLFW_KEY_X) section = !section; if (k == GLFW_KEY_W) wire = !wire; if (k == GLFW_KEY_O) spin = !spin;
    }
    void demo(float t) override {
        static const int order[] = { 0, 1, 2, 3, 4, 5, 6, 7 }; int k = std::min(7, int(t / 3.2f)); if (order[k] != cur && morph >= 1) choose(order[k]);
        cam.yaw = 24 + t * 6; cam.pitch = 30 + 8 * std::sin(t * .4f);
        contour = t > 14 && t < 17.6f; cmap = t > 17.6f ? 2 : 0; section = t > 10 && t < 13.5f; cut = 5 - 10 * std::clamp((t - 10) / 3.2f, 0.f, .8f); dark = t > 21;
    }
    void lines(const std::vector<vec3>& p, RGBA c, float w, GLenum m = GL_LINES) {
        mat4 VP = P * V; plain.use(); glUniformMatrix4fv(plain.u("VP"), 1, 0, &VP[0][0]); plain.f4("c", c.r, c.g, c.b, c.a);
        glBindVertexArray(lvao); glBindBuffer(GL_ARRAY_BUFFER, lvbo); glBufferData(GL_ARRAY_BUFFER, p.size() * 12, p.data(), GL_STREAM_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, 0, 12, nullptr);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glLineWidth(w); glDrawArrays(m, 0, (GLsizei)p.size()); glDisable(GL_BLEND);
    }
    bool overUi(float x, float y) override { return help && x < 340 && y < cardH + 30; }
    void pick() {                                        // march the pointer ray until it crosses the surface
        hit = false; if (cap.active() || ui.mx < 0 || overUi(ui.mx, ui.my)) return;
        mat4 inv = glm::inverse(P * V); vec4 a = inv * vec4(ui.mx / W * 2 - 1, 1 - ui.my / H * 2, -1, 1), b = inv * vec4(ui.mx / W * 2 - 1, 1 - ui.my / H * 2, 1, 1);
        vec3 o = vec3(a) / a.w, d = glm::normalize(vec3(b) / b.w - o); float last = 0; bool had = false;
        for (float t = 0; t < 60; t += .05f) {
            vec3 q = o + d * t; if (std::fabs(q.x) > S || std::fabs(q.z) > S) { had = false; continue; }
            float e = q.y - value(q.x, q.z); if (had && (e < 0) != (last < 0)) { probe = { q.x, value(q.x, q.z), q.z }; hit = !(section && q.z > cut); if (hit) return; } last = e; had = true;
        }
    }
    void draw() override {
        RGBA bg = dark ? rgb(0x0e141c) : rgb(0xfafcfd), ink = dark ? rgb(0xe8eef4) : rgb(0x16202c), soft = dark ? rgb(0x9fb0c0) : rgb(0x526173), acc = dark ? rgb(0x2aa7b3) : rgb(0x0b7a83), base = dark ? rgb(0x263442) : rgb(0xdfe8ee);
        shiftX = help && W > 1000 ? 150.f : 0;
        V = cam.view(); P = glm::translate(mat4(1), vec3(2 * shiftX / W, 0, 0)) * glm::perspective(glm::radians(cam.fov), W / (float)H, .1f, 200.f);
        rt.bind(); glClearColor(bg.r, bg.g, bg.b, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
        float floorY = std::min(zlo, -1.f) - .9f, top = std::max(zhi, 1.f) + .3f; vec3 e = cam.eye();
        float bx = e.x > 0 ? -S : S, bz = e.z > 0 ? -S : S;          // back walls: always the far sides
        if (axes) {
            std::vector<vec3> g; for (int i = 0; i <= 10; i++) { float k = -S + i; g.insert(g.end(), { { k, floorY, -S }, { k, floorY, S }, { -S, floorY, k }, { S, floorY, k }, { k, floorY, bz }, { k, top, bz }, { bx, floorY, k }, { bx, top, k } }); }
            for (int i = 0; i <= 5; i++) { float y = floorY + (top - floorY) * i / 5; g.insert(g.end(), { { -S, y, bz }, { S, y, bz }, { bx, y, -S }, { bx, y, S } }); }
            lines(g, { soft.r, soft.g, soft.b, .28f }, 1);
            lines({ { -S, floorY, -bz }, { S, floorY, -bz }, { -bx, floorY, -S }, { -bx, floorY, S }, { bx, floorY, -bz }, { bx, top, -bz } }, ink, 2);
        }
        surf.use(); glUniformMatrix4fv(surf.u("V"), 1, 0, &V[0][0]); glUniformMatrix4fv(surf.u("P"), 1, 0, &P[0][0]); surf.f3("eye", e.x, e.y, e.z); surf.f1("lo", zlo); surf.f1("hi", zhi); surf.f1("cut", cut);
        surf.i1("cmap", cmap); surf.i1("meshOn", meshOn); surf.i1("contour", contour); surf.i1("section", section);
        glPolygonMode(GL_FRONT_AND_BACK, wire ? GL_LINE : GL_FILL); mesh.draw(); glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        pick(); if (hit) lines({ { probe.x, floorY, probe.z }, probe, { probe.x, floorY, -S }, { probe.x, floorY, S }, { -S, floorY, probe.z }, { S, floorY, probe.z } }, rgb(0xe4572e, .9f), 1.6f);
        glDisable(GL_DEPTH_TEST); ui.begin(W, H);
        const Func& f = fn[cur]; vec2 q; char b[96];
        if (axes) {
            for (int i = 0; i <= 4; i++) {
                float k = -S + i * 2.5f, v = k / S * f.range; snprintf(b, sizeof b, "%.3g", std::fabs(v) < 1e-4f ? 0 : v);
                if (screen({ k, floorY, -bz * 1.10f }, q)) ui.text(b, q.x, q.y - 9, 13, soft, 0, 1);
                snprintf(b, sizeof b, "%.3g", std::fabs(v) < 1e-4f ? 0 : -v); if (screen({ -bx * 1.10f, floorY, k }, q)) ui.text(b, q.x, q.y - 9, 13, soft, 0, 1);
                float y = floorY + (top - floorY) * i / 4; snprintf(b, sizeof b, "%.2f", y / (f.scale * std::max(amp, .01f))); if (screen({ bx * 1.07f, y, -bz * 1.07f }, q)) ui.text(b, q.x, q.y - 9, 13, soft, 0, 1);
            }
            if (screen({ 0, floorY, -bz * 1.26f }, q)) ui.text("x", q.x, q.y - 13, 20, ink, 3, 1); if (screen({ -bx * 1.26f, floorY, 0 }, q)) ui.text("y", q.x, q.y - 13, 20, ink, 3, 1);
            if (screen({ bx * 1.07f, top + .5f, -bz * 1.07f }, q)) ui.text("z", q.x, q.y - 13, 20, ink, 3, 1);
        }
        if (hit && screen(probe, q)) {
            ui.circle(q.x, q.y, 6, rgb(0xffffff)); ui.circle(q.x, q.y, 4, rgb(0xe4572e)); snprintf(b, sizeof b, "x %.2f   y %.2f   z %.2f", probe.x / S * f.range, -probe.z / S * f.range, probe.y / (f.scale * std::max(amp, .01f)));
            float w = ui.textW(b, 14, 2); ui.box(q.x + 14, q.y - 34, w + 18, 27, rgb(0x16202c, .9f), 7); ui.text(b, q.x + 23, q.y - 30, 14, rgb(0xffffff), 2);
        }
        if (help) {
            float x = 20, y = 20, w = 310, X = x + 18, Y = y + 14; ui.shadow(x, y + 4, w, cardH, 14, 12, .18f); ui.box(x, y, w, cardH, dark ? rgb(0x17212c, .96f) : rgb(0xffffff, .96f), 14);
            ui.text("TASK 5", X, Y, 13, acc, 1); Y += 20; ui.text("3D function viewer", X, Y, 22, ink, 1); Y += 34; ui.text(f.formula, X, Y, 19, ink, 3); Y += 32;
            float bw = (w - 44) / 2; for (int i = 0; i < (int)fn.size(); i++) if (ui.button(fn[i].name, X + (i % 2) * (bw + 8), Y + (i / 2) * 34, bw, 28, i == cur, base, acc, ink)) choose(i); Y += 4 * 34 + 8;
            auto sl = [&](const char* n, float& v, float lo, float hi, const char* fm) { char s[32]; snprintf(s, sizeof s, fm, v); ui.text(n, X, Y, 13, ink); ui.text(s, x + w - 18, Y, 13, acc, 1, 2); ui.slider(X + 8, Y + 27, w - 52, v, lo, hi, base, acc); Y += 41; };
            sl("Height", amp, .1f, 2.5f, "%.1fx"); sl("Wave speed", flow, 0, 4, "%.1fx"); sl("Grid size", res, 12, 240, "%.0f cells"); if (section) sl("Cut position", cut, -S, S, "%.1f");
            static const char* CM[] = { "Rainbow", "Jet", "Viridis", "Ice" }; int i = 0;
            auto B = [&](const std::string& s, bool on) { bool r = ui.button(s, X + (i % 2) * (bw + 8), Y + (i / 2) * 34, bw, 28, on, base, acc, ink); i++; return r; };
            if (B(std::string("C  ") + CM[cmap], false)) cmap = (cmap + 1) % 4; if (B("M  Mesh lines", meshOn)) meshOn = !meshOn; if (B("K  Contours", contour)) contour = !contour; if (B("X  Cut", section)) section = !section;
            if (B("A  Axes", axes)) axes = !axes; if (B("W  Wireframe", wire)) wire = !wire; if (B("O  Turntable", spin)) spin = !spin; if (B("D  Dark", dark)) dark = !dark;
            Y += 4 * 34 + 2; cardH = Y - y + 8;
            float lx = W - 46.f, ly = 90, lh = H - 240.f;        // colour scale
            for (int k = 0; k < 100; k++) { float t = k / 99.f; auto cl = [](float v) { return std::clamp(v, 0.f, 1.f); }; RGBA c;
                if (cmap == 0) { static const vec3 a[5] = { { 0, .05f, 1 }, { 0, 1, 1 }, { 0, 1, 0 }, { 1, 1, 0 }, { 1, 0, 0 } }; float u = std::min(t, .9999f) * 4; int j = (int)u; vec3 m = glm::mix(a[j], a[j + 1], u - j); c = { m.x, m.y, m.z, 1 }; }
                else if (cmap == 1) c = { cl(1.5f - std::fabs(4 * t - 3)), cl(1.5f - std::fabs(4 * t - 2)), cl(1.5f - std::fabs(4 * t - 1)), 1 };
                else if (cmap == 2) { static const vec3 a[5] = { { .267f, .005f, .329f }, { .229f, .322f, .546f }, { .128f, .567f, .551f }, { .369f, .789f, .383f }, { .993f, .906f, .144f } }; float u = std::min(t, .9999f) * 4; int j = (int)u; vec3 m = glm::mix(a[j], a[j + 1], u - j); c = { m.x, m.y, m.z, 1 }; }
                else { float p = glm::smoothstep(0.f, .55f, t), s = glm::smoothstep(.45f, 1.f, t); vec3 m = glm::mix(glm::mix(vec3(.03f, .09f, .28f), vec3(.1f, .55f, .78f), p), vec3(.96f, .99f, 1), s); c = { m.x, m.y, m.z, 1 }; }
                ui.box(lx, ly + lh * (1 - (k + 1) / 100.f), 16, lh / 100 + 1, c); }
            for (int k = 0; k <= 4; k++) { snprintf(b, sizeof b, "%.2f", (zlo + (zhi - zlo) * k / 4) / (f.scale * std::max(amp, .01f))); ui.text(b, lx - 8, ly + lh * (1 - k / 4.f) - 9, 13, soft, 0, 2); }
        }
        ui.text("Point at the surface to read values   Drag: rotate   Wheel: zoom   Space: pause   N/B: next/back   H: panel   P: screenshot", W - 20, H - 28, 12, soft, 0, 2);
        drawToast(); ui.end();
    }
};
int main(int argc, char** argv) { SurfaceApp a; return a.run(argc, argv, "Task 5 - Visualization of 3D functions"); }

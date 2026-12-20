// GLFW + GLAD + GLM framework for tasks 3 to 6: window, orbit camera, meshes,
// a soft-shadowed studio renderer, and the same capture mode as the shape programs.
#pragma once
#include "gl_common.h"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include "ui2d.h"
using glm::vec2; using glm::vec3; using glm::vec4; using glm::mat4; using glm::mat3;

inline vec3 col3(uint32_t v) { RGBA c = rgb(v); return { c.r, c.g, c.b }; }
inline vec3 lin(uint32_t v) { return glm::pow(col3(v), vec3(2.2f)); }     // sRGB hex to linear light

struct Vtx { vec3 p, n; vec2 uv; };
struct Mesh {
    GLuint vao = 0, vbo = 0, ebo = 0; GLsizei count = 0;
    void upload(const std::vector<Vtx>& v, const std::vector<uint32_t>& idx, GLenum usage = GL_STATIC_DRAW) {
        if (!vao) { glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo); }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vtx), v.data(), usage);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * 4, idx.data(), usage);
        for (int i = 0; i < 3; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, i == 2 ? 2 : 3, GL_FLOAT, GL_FALSE, sizeof(Vtx), (void*)(size_t)(i * 12)); }
        glBindVertexArray(0);
        count = (GLsizei)idx.size();
    }
    void draw(GLenum mode = GL_TRIANGLES) const { glBindVertexArray(vao); glDrawElements(mode, count, GL_UNSIGNED_INT, nullptr); }
};

// Collects triangles on the CPU. All shapes are wound counter-clockwise from outside.
struct Builder {
    std::vector<Vtx> v; std::vector<uint32_t> i;
    // Surface from a position function over a grid; normals come from finite differences.
    void grid(int nu, int nv, const std::function<Vtx(float, float)>& f) {
        uint32_t b = (uint32_t)v.size();
        for (int y = 0; y <= nv; y++) for (int x = 0; x <= nu; x++) v.push_back(f(x / (float)nu, y / (float)nv));
        for (int y = 0; y < nv; y++) for (int x = 0; x < nu; x++) {
            uint32_t a = b + y * (nu + 1) + x, c = a + nu + 1;
            for (uint32_t k : { a, a + 1, c + 1, a, c + 1, c }) i.push_back(k);
        }
    }
    void sphere(vec3 c, float r, int nu = 64, int nv = 32) {
        grid(nu, nv, [&](float u, float w) {
            float a = 2 * PI * u, t = PI * w - PI / 2; vec3 n(std::cos(t) * std::cos(a), std::sin(t), -std::cos(t) * std::sin(a));
            return Vtx{ c + r * n, n, { u, w } };
        });
    }
    // Solid of revolution about y through (radius, height) points, bottom to top.
    void lathe(const std::vector<vec2>& p, int nu = 64) {
        for (size_t k = 0; k + 1 < p.size(); k++) {
            vec2 d = p[k + 1] - p[k]; vec2 n = glm::normalize(vec2(d.y, -d.x) + vec2(1e-9f, 0));
            grid(nu, 1, [&](float u, float w) { float a = 2 * PI * u; vec2 q = p[k] + d * w; return Vtx{ { q.x * std::cos(a), q.y, -q.x * std::sin(a) }, { n.x * std::cos(a), n.y, -n.x * std::sin(a) }, { u, w } }; });
        }
    }
    void box(vec3 c, vec3 h) {
        static const vec3 N[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        for (auto n : N) {
            vec3 t = std::fabs(n.y) > .5f ? vec3(1, 0, 0) : glm::cross(vec3(0, 1, 0), n), b = glm::cross(n, t);
            uint32_t k = (uint32_t)v.size();
            for (vec2 s : { vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, 1) }) v.push_back({ c + h * (n + t * s.x + b * s.y), n, s * .5f + .5f });
            for (uint32_t q : { 0, 1, 2, 0, 2, 3 }) i.push_back(k + q);
        }
    }
    // Tube of radius r through a list of points.
    void tube(const std::vector<vec3>& p, float r, int nu = 12, bool closed = false) {
        uint32_t b = (uint32_t)v.size(); int n = (int)p.size();
        vec3 up(0, 1, 0);
        for (int k = 0; k < n; k++) {
            vec3 t = glm::normalize(closed ? p[(k + 1) % n] - p[(k + n - 1) % n] : p[std::min(k + 1, n - 1)] - p[std::max(k - 1, 0)]);
            if (std::fabs(glm::dot(t, up)) > .98f) up = vec3(1, 0, 0);
            vec3 s = glm::normalize(glm::cross(t, up)); up = glm::cross(s, t);
            for (int j = 0; j <= nu; j++) { float a = 2 * PI * j / nu; vec3 m = s * std::cos(a) + up * std::sin(a); v.push_back({ p[k] + r * m, m, { j / (float)nu, k / (float)n } }); }
        }
        for (int k = 0; k < (closed ? n : n - 1); k++) for (int j = 0; j < nu; j++) {
            uint32_t a = b + k * (nu + 1) + j, c = b + ((k + 1) % n) * (nu + 1) + j;
            for (uint32_t q : { a, a + 1, c + 1, a, c + 1, c }) i.push_back(q);
        }
    }
    void transform(const mat4& m, size_t from = 0) {
        mat3 n = glm::transpose(glm::inverse(mat3(m)));
        for (size_t k = from; k < v.size(); k++) { v[k].p = vec3(m * vec4(v[k].p, 1)); v[k].n = glm::normalize(n * v[k].n); }
    }
    Mesh mesh() const { Mesh m; m.upload(v, i); return m; }
};

// ---------------------------------------------------------------------------
// Studio renderer: one key light with a soft shadow map, sky fill light, a
// floor that fades into the background, and simple physically based highlights.
struct Material { vec3 color{ .8f }; float rough = .4f; float metal = 0; float emit = 0; int pattern = 0; float alpha = 1; };   // pattern 1 = stripes that show rolling
struct Studio {
    Program prog, shadow, line;
    GLuint sfbo = 0, smap = 0, lvao = 0, lvbo = 0;
    vec3 lightDir = glm::normalize(vec3(-.45f, 1.f, .55f)), center{ 0 }, bg = lin(0xdfe9ef), keyCol{ 3.0f, 2.85f, 2.6f }, skyCol{ .78f, .86f, .95f };
    float radius = 9; mat4 V, P, L; vec3 eye{ 0 }; int W = 1, H = 1;
    struct Item { const Mesh* m; mat4 x; Material a; };
    std::vector<Item> items;
    static constexpr int SM = 2048;
    void init() {
        prog.build("studio", R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 t;
uniform mat4 M,V,P,L; uniform mat3 N; out vec3 wp,wn,op; out vec2 uv; out vec4 lp;
void main(){ vec4 w=M*vec4(p,1); wp=w.xyz; op=p; wn=N*n; uv=t; lp=L*w; gl_Position=P*V*w; })",
R"(#version 330 core
in vec3 wp,wn,op; in vec2 uv; in vec4 lp; out vec4 o;
uniform vec3 eye,ldir,base,bg,key,sky; uniform vec2 cen; uniform float rough,metal,emit,fade,alpha; uniform int pattern; uniform sampler2DShadow smap;
float shade(vec3 n){
  vec3 q=lp.xyz/lp.w*0.5+0.5; if(q.z>1.0) return 1.0;
  float b=0.0012+0.003*(1.0-max(dot(n,ldir),0.0)), s=0.0;
  float a=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)*6.2832;
  for(int i=0;i<24;i++){ float r=sqrt((float(i)+0.5)/24.0)*0.0042, t=a+float(i)*2.39996; s+=texture(smap,vec3(q.xy+r*vec2(cos(t),sin(t)),q.z-b)); }
  return s/24.0;
}
void main(){
  vec3 n=normalize(wn), v=normalize(eye-wp); if(dot(n,v)<0.0) n=-n;
  vec3 c=base;
  if(pattern==1){ float a=atan(op.z,op.x), k=smoothstep(-0.02,0.02,sin(a*4.0)*cos(asin(clamp(normalize(op).y,-1.0,1.0)))); c=mix(base,mix(base,vec3(1),0.78),k); }
  if(pattern==2){ vec2 g=abs(fract(wp.xz)-0.5), w=fwidth(wp.xz); vec2 l=smoothstep(w*1.2,w*0.2,0.5-g); c=mix(c,c*0.80,max(l.x,l.y)); }
  vec3 h=normalize(v+ldir); float nl=max(dot(n,ldir),0.0), nv=max(dot(n,v),1e-3), nh=max(dot(n,h),0.0), vh=max(dot(v,h),0.0);
  float a=rough*rough, a2=a*a, d=nh*nh*(a2-1.0)+1.0, D=a2/(3.14159*d*d), k=(rough+1.0)*(rough+1.0)/8.0;
  float G=1.0/((nl*(1.0-k)+k)*(nv*(1.0-k)+k)*4.0);
  vec3 f0=mix(vec3(0.04),c,metal), F=f0+(1.0-f0)*pow(1.0-vh,5.0);
  float sh=nl>0.0?shade(n):0.0;
  vec3 r=((1.0-F)*(1.0-metal)*c/3.14159+D*G*F)*key*nl*sh;
  vec3 amb=mix(vec3(0.42,0.40,0.38),sky,n.y*0.5+0.5);
  vec3 R=reflect(-v,n); vec3 env=mix(vec3(0.35),sky*1.25,smoothstep(-0.2,0.6,R.y)); env+=vec3(1.2)*smoothstep(0.80,0.95,dot(R,normalize(vec3(0.6,0.7,0.35))))*(1.0-rough);
  vec3 Fe=f0+(max(vec3(1.0-rough),f0)-f0)*pow(1.0-nv,5.0);
  r+=amb*c*(1.0-metal)*0.55+env*Fe*(metal>0.5?1.0:0.8);
  if(emit>0.0){ vec3 q=normalize(op)*3.0; float s=0.0; for(int i=1;i<5;i++){ float f=float(i)*1.9; s+=sin(q.x*f+sin(q.y*f*1.3+f))*sin(q.z*f+sin(q.x*f*0.9-f))/f; }
    r=mix(c*vec3(1.0,0.45,0.12)*0.7,c*vec3(1.1,0.95,0.6)*1.6,clamp(0.5+s*0.8,0.0,1.0))*emit*(0.30+0.70*pow(nv,0.6))*0.55; }
  if(fade>0.0) r=mix(r,bg,smoothstep(0.45,1.0,length(wp.xz-cen)/fade));
  r=r*(2.51*r+0.03)/(r*(2.43*r+0.59)+0.14);
  o=vec4(pow(clamp(r,0.0,1.0),vec3(1.0/2.2)),alpha);
})");
        shadow.build("shadow", "#version 330 core\nlayout(location=0) in vec3 p; uniform mat4 M,L; void main(){ gl_Position=L*M*vec4(p,1); }", "#version 330 core\nvoid main(){}");
        line.build("line", "#version 330 core\nlayout(location=0) in vec3 p; uniform mat4 VP; void main(){ gl_Position=VP*vec4(p,1); }", "#version 330 core\nuniform vec4 c; out vec4 o; void main(){ o=c; }");
        glGenTextures(1, &smap); glBindTexture(GL_TEXTURE_2D, smap);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SM, SM, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float one[4] = { 1, 1, 1, 1 }; glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, one);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glGenFramebuffers(1, &sfbo); glBindFramebuffer(GL_FRAMEBUFFER, sfbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, smap, 0); glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
        glGenVertexArrays(1, &lvao); glGenBuffers(1, &lvbo);
    }
    void add(const Mesh& m, const mat4& x, const Material& a) { items.push_back({ &m, x, a }); }
    static vec3 tone(vec3 r) { r = r * (2.51f * r + .03f) / (r * (2.43f * r + .59f) + .14f); return glm::pow(glm::clamp(r, 0.f, 1.f), vec3(1 / 2.2f)); }
    // Draws the queued items into the target. `floorItem` fades out over `fade` units.
    void render(const MsaaTarget& rt, bool wire, float fade) {
        mat4 LV = glm::lookAt(center + lightDir * radius * 2.f, center, vec3(0, 0, 1));
        L = glm::ortho(-radius, radius, -radius, radius, .1f, radius * 4) * LV;
        glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
        glBindFramebuffer(GL_FRAMEBUFFER, sfbo); glViewport(0, 0, SM, SM); glClear(GL_DEPTH_BUFFER_BIT);
        shadow.use(); glUniformMatrix4fv(shadow.u("L"), 1, 0, &L[0][0]);
        for (auto& it : items) if (it.a.alpha > .99f && it.a.emit == 0) { glUniformMatrix4fv(shadow.u("M"), 1, 0, &it.x[0][0]); it.m->draw(); }
        rt.bind(); vec3 b = tone(bg); glClearColor(b.x, b.y, b.z, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        prog.use(); prog.tex("smap", 0, smap);
        glUniformMatrix4fv(prog.u("V"), 1, 0, &V[0][0]); glUniformMatrix4fv(prog.u("P"), 1, 0, &P[0][0]); glUniformMatrix4fv(prog.u("L"), 1, 0, &L[0][0]);
        prog.f3("eye", eye.x, eye.y, eye.z); prog.f3("ldir", lightDir.x, lightDir.y, lightDir.z); prog.f3("bg", bg.x, bg.y, bg.z);
        prog.f2("cen", center.x, center.z);
        prog.f3("key", keyCol.x, keyCol.y, keyCol.z); prog.f3("sky", skyCol.x, skyCol.y, skyCol.z);
        for (int pass = 0; pass < 2; pass++)
            for (auto& it : items) {
                bool clear = it.a.alpha < .99f;
                if (clear != (pass == 1)) continue;
                if (clear) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(0); }
                glPolygonMode(GL_FRONT_AND_BACK, wire && it.a.pattern != 2 ? GL_LINE : GL_FILL);
                mat3 N = glm::transpose(glm::inverse(mat3(it.x)));
                glUniformMatrix4fv(prog.u("M"), 1, 0, &it.x[0][0]); glUniformMatrix3fv(prog.u("N"), 1, 0, &N[0][0]);
                prog.f3("base", it.a.color.x, it.a.color.y, it.a.color.z); prog.f1("rough", it.a.rough); prog.f1("metal", it.a.metal);
                prog.f1("emit", it.a.emit); prog.i1("pattern", it.a.pattern); prog.f1("alpha", it.a.alpha); prog.f1("fade", it.a.pattern == 2 ? fade : 0);
                it.m->draw();
            }
        glDepthMask(1); glDisable(GL_BLEND); glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        items.clear();
    }
    void lines(const std::vector<vec3>& p, vec4 c, float width = 2, GLenum mode = GL_LINE_STRIP) {
        if (p.empty()) return;
        mat4 VP = P * V; line.use(); glUniformMatrix4fv(line.u("VP"), 1, 0, &VP[0][0]); line.f4("c", c.x, c.y, c.z, c.w);
        glBindVertexArray(lvao); glBindBuffer(GL_ARRAY_BUFFER, lvbo); glBufferData(GL_ARRAY_BUFFER, p.size() * 12, p.data(), GL_STREAM_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glLineWidth(width);
        glDrawArrays(mode, 0, (GLsizei)p.size()); glDisable(GL_BLEND); glBindVertexArray(0);
    }
};

// ---------------------------------------------------------------------------
struct OrbitCamera {
    float yaw = 35, pitch = 25, dist = 12, fov = 40; vec3 target{ 0 };
    float sYaw = 35, sPitch = 25, sDist = 12; vec3 sTarget{ 0 };          // smoothed values used for drawing
    float minD = 2, maxD = 60, minP = -85, maxP = 88;
    void snap() { sYaw = yaw; sPitch = pitch; sDist = dist; sTarget = target; }
    void update(float dt) {
        pitch = std::clamp(pitch, minP, maxP); dist = std::clamp(dist, minD, maxD);
        float k = 1 - std::exp(-dt * 10);
        sYaw += (yaw - sYaw) * k; sPitch += (pitch - sPitch) * k; sDist += (dist - sDist) * k; sTarget += (target - sTarget) * k;
    }
    vec3 dir() const { float y = glm::radians(sYaw), p = glm::radians(sPitch); return { std::cos(p) * std::sin(y), std::sin(p), std::cos(p) * std::cos(y) }; }
    vec3 eye() const { return sTarget + dir() * sDist; }
    mat4 view() const { return glm::lookAt(eye(), sTarget, vec3(0, 1, 0)); }
};

// Base class of the GLFW programs. A task overrides init, update, draw and demo.
struct App3D {
    GLFWwindow* win = nullptr; UI ui; MsaaTarget rt; OrbitCamera cam; CaptureArgs cap;
    int W = 1280, H = 720; float time = 0; bool paused = false, wire = false, help = true, full = false;
    float toastT = 0; std::string toastMsg; double lastX = 0, lastY = 0; bool drag = false, pan = false;
    float shiftX = 0;                        // scene moved sideways to clear a panel, in pixels
    const char* title = "OpenGL";
    virtual ~App3D() {}
    virtual void init() = 0;
    virtual void update(float dt) = 0;
    virtual void draw() = 0;                 // scene into rt, then ui.begin ... ui.end
    virtual void demo(float t) = 0;          // scripted tour used for the video
    virtual void key(int) {}
    virtual bool overUi(float, float) { return false; }
    bool held(int k) const { return win && glfwGetKey(win, k) == GLFW_PRESS; }
    void toast(const std::string& s) { toastMsg = s; toastT = 2; }
    bool screen(vec3 p, vec2& s) const {
        vec4 c = glm::perspective(glm::radians(cam.fov), W / (float)H, .05f, 500.f) * cam.view() * vec4(p, 1);
        if (c.w <= .05f) return false;
        s = { (c.x / c.w * .5f + .5f) * W + shiftX, (.5f - c.y / c.w * .5f) * H }; return true;
    }
    void drawToast() {
        if (toastT <= 0) return;
        float w = ui.textW(toastMsg, 14) + 28; ui.box(W / 2.f - w / 2, 18, w, 32, rgb(0x101820, .88f), 8); ui.text(toastMsg, W / 2.f, 24, 14, rgb(0xffffff), 0, 1);
    }
    static App3D* self(GLFWwindow* w) { return (App3D*)glfwGetWindowUserPointer(w); }
    int run(int argc, char** argv, const char* name) {
        title = name; cap = CaptureArgs::parse(argc, argv);
        if (!glfwInit()) { fprintf(stderr, "GLFW could not start.\n"); return 1; }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        if (cap.active()) { glfwWindowHint(GLFW_VISIBLE, 0); glfwWindowHint(GLFW_FOCUSED, 0); W = cap.w; H = cap.h; }
        win = glfwCreateWindow(cap.active() ? 64 : W, cap.active() ? 64 : H, name, nullptr, nullptr);
        if (!win) { fprintf(stderr, "OpenGL 3.3 is required.\n"); return 1; }
        glfwMakeContextCurrent(win);
        if (!gladLoadGL(glfwGetProcAddress)) return 1;
        ui.init(); init(); cam.snap();
        if (cap.active()) {
            auto frame = [&](float t, float dt) { demo(t); if (!paused) time += dt; update(paused ? 0 : dt); cam.update(dt); rt.resize(W, H); draw(); rt.resolve(); };
            float dt = 1.f / cap.fps;
            int n = int((cap.shot ? cap.at : cap.seconds) * cap.fps);
            for (int i = 0; i < n; i++) { frame(i * dt, dt); if (cap.record) cap.emit(rt.rfbo, W, H); }
            if (cap.shot) { frame(n * dt, dt); cap.emit(rt.rfbo, W, H); }
            checkGL(name); glfwTerminate(); return 0;
        }
        glfwSetWindowSizeLimits(win, 900, 560, GLFW_DONT_CARE, GLFW_DONT_CARE);
        glfwSwapInterval(1); glfwSetWindowUserPointer(win, this);
        glfwSetKeyCallback(win, [](GLFWwindow* w, int k, int, int a, int) { if (a) self(w)->onKey(k, a == GLFW_REPEAT); });
        glfwSetScrollCallback(win, [](GLFWwindow* w, double, double d) { self(w)->cam.dist *= std::pow(.9f, (float)d); });
        glfwSetMouseButtonCallback(win, [](GLFWwindow* w, int b, int a, int) {
            App3D* s = self(w); double x, y; glfwGetCursorPos(w, &x, &y); s->lastX = x; s->lastY = y;
            if (b == GLFW_MOUSE_BUTTON_LEFT) { s->ui.mx = (float)x; s->ui.my = (float)y; s->ui.down = a != 0; if (a) s->ui.pressed = true; s->drag = a && !s->overUi((float)x, (float)y); }
            else s->pan = a != 0;
        });
        double last = glfwGetTime();
        while (!glfwWindowShouldClose(win)) {
            glfwPollEvents();
            double now = glfwGetTime(); float dt = (float)std::min(now - last, .05); last = now;
            double x, y; glfwGetCursorPos(win, &x, &y); ui.mx = (float)x; ui.my = (float)y;
            if (drag) { cam.yaw -= float(x - lastX) * .35f; cam.pitch += float(y - lastY) * .35f; }
            if (pan) { vec3 d = cam.dir(), r = glm::normalize(glm::cross(vec3(0, 1, 0), d)), u = glm::cross(d, r); cam.target += (-r * float(x - lastX) + u * float(y - lastY)) * cam.dist * .0012f; }
            lastX = x; lastY = y;
            float k = 60 * dt;
            if (held(GLFW_KEY_LEFT)) cam.yaw -= k; if (held(GLFW_KEY_RIGHT)) cam.yaw += k;
            if (held(GLFW_KEY_UP)) cam.pitch += k; if (held(GLFW_KEY_DOWN)) cam.pitch -= k;
            glfwGetFramebufferSize(win, &W, &H);
            if (W < 8 || H < 8) { glfwWaitEvents(); continue; }
            if (!paused) time += dt;
            update(paused ? 0 : dt); cam.update(dt); toastT -= dt;
            rt.resize(W, H); draw(); rt.resolve(); rt.blitTo(0, W, H);
            glfwSwapBuffers(win);
        }
        glfwTerminate();
        return 0;
    }
    void onKey(int k, bool repeat) {
        if (repeat) return;
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(win, 1);
        else if (k == GLFW_KEY_SPACE) paused = !paused;
        else if (k == GLFW_KEY_H) help = !help;
        else if (k == GLFW_KEY_P) { auto n = nextShotName(); auto d = readRGB(rt.rfbo, W, H); toast(paint::savePNG(n, d.data(), W, H) ? "Saved " + n : "Could not save " + n); }
        else if (k == GLFW_KEY_F11 || k == GLFW_KEY_F) {
            static int ox = 80, oy = 80, ow = 1280, oh = 720; full = !full;
            if (full) { glfwGetWindowPos(win, &ox, &oy); glfwGetWindowSize(win, &ow, &oh); GLFWmonitor* m = glfwGetPrimaryMonitor(); const GLFWvidmode* v = glfwGetVideoMode(m); glfwSetWindowMonitor(win, m, 0, 0, v->width, v->height, v->refreshRate); }
            else glfwSetWindowMonitor(win, nullptr, ox, oy, ow, oh, 0);
        }
        else key(k);
    }
};

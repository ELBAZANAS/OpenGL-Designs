// FreeGLUT viewer shared by the shape programs of tasks 1 and 2. Each main.cpp
// supplies only the OpenGL drawing code for one shape; this file adds the window,
// the side panel, the keyboard/mouse controls and the capture mode.
#pragma once
#include "gl_common.h"
#include <GL/freeglut.h>
#include "ui2d.h"

struct FigureCtx {
    float t = 0;                // animation clock, 0 until the animation is started
    int   n = 0;                // vertex / segment count chosen by the user
    int   theme = 0;            // 0 = the colours of the original figure
    bool  wire = false;
    struct Mark { float x, y; std::string s; };
    std::vector<Mark> marks;
    struct Label { float x, y; std::string s; int px, face, align; };
    std::vector<Label> labels;
    int vx = 0, vy = 0, vw = 1, vh = 1;

    void project(float x, float y, float z, float& sx, float& sy) const {
        double m[16], p[16];
        glGetDoublev(GL_MODELVIEW_MATRIX, m); glGetDoublev(GL_PROJECTION_MATRIX, p);
        double e[4] = {}, c[4] = {}, v[4] = { x, y, z, 1 };
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) e[i] += m[j * 4 + i] * v[j];
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) c[i] += p[j * 4 + i] * e[j];
        sx = float(vx + (c[0] / c[3] * .5 + .5) * vw); sy = float(vy + (.5 - c[1] / c[3] * .5) * vh);
    }
    // Remember a vertex so that the viewer can show it (key V).
    void mark(float x, float y, float z, const std::string& s) { Mark k; project(x, y, z, k.x, k.y); k.s = s; marks.push_back(k); }
    void vertex(float x, float y) { char b[48]; snprintf(b, sizeof b, "(%.0f, %.0f)", x, y); mark(x, y, 0, b); }
    // Text that belongs to the figure; align 0 left, 1 centre, 2 right.
    void label(float x, float y, const std::string& s, int px = 24, int face = 3, int align = 1) {
        Label k; project(x, y, 0, k.x, k.y); k.s = s; k.px = px; k.face = face; k.align = align; labels.push_back(k);
    }
    // Themed replacement for glColor3f: the original colour, or a palette entry.
    void color(float r, float g, float b, int slot = 0) const {
        static const uint32_t pal[3][4] = { { 0x2563eb, 0x7c3aed, 0x0ea5e9, 0x14b8a6 }, { 0xe4572e, 0xf3a712, 0x7da453, 0x3f7cac }, { 0x0f766e, 0x2fb5a6, 0x134e4a, 0x84cc16 } };
        if (!theme) { glColor3f(r, g, b); return; }
        RGBA c = rgb(pal[(theme - 1) % 3][slot & 3]);
        glColor3f(c.r, c.g, c.b);
    }
};

struct Figure {
    std::string title, source, about;
    std::vector<std::string> calls;      // short "how it is drawn" list
    bool is3D = false;
    float left = 0, right = 100, bottom = 0, top = 100;
    float rotX = 20, rotY = 30;          // starting view for 3D figures
    int n = 0, nMin = 0, nMax = 0; std::string nName;
    std::function<void(FigureCtx&)> draw;
};

namespace figapp {
inline Figure fig; inline FigureCtx cx; inline UI ui; inline MsaaTarget rt; inline CaptureArgs cap;
inline bool anim = false, verts = false, grid = true, full = false, dragging = false;
inline float zoom = 1, panX = 0, panY = 0, rx = 0, ry = 0, clockT = 0, toast = 0;
inline int lastMs = 0, px = 0, py = 0, W = 1280, H = 720;
inline std::string toastMsg;

inline void reset() { zoom = 1; panX = panY = 0; rx = fig.rotX; ry = fig.rotY; clockT = 0; anim = verts = cx.wire = false; cx.theme = 0; cx.n = fig.n; }
inline void setN(int v) { if (fig.nMax) cx.n = std::clamp(v, fig.nMin, fig.nMax); }

inline void scene() {
    rt.resize(W, H); rt.bind();
    glClearColor(.925f, .94f, .955f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const RGBA ink = rgb(0x16202c), soft = rgb(0x526173), accent = rgb(0x0b7a83), base = rgb(0xdde6ed);
    float panel = 372, m = 24, cw = W - panel - 2 * m, ch = H - 2 * m, side = std::min(cw, ch);
    float x = m + (cw - side) / 2, y = m + (ch - side) / 2;
    ui.begin(W, H);
    ui.shadow(m, m + 5, cw, ch, 14, 14, .16f);
    ui.box(m, m, cw, ch, rgb(0xffffff), 14);
    if (grid && !fig.is3D)
        for (int i = 0; i <= 20; i++) {
            float f = i / 20.f; RGBA g = rgb(0x9fb3c4, i % 5 ? .16f : .36f);
            ui.line(x + f * side, y, x + f * side, y + side, 1, g); ui.line(x, y + f * side, x + side, y + f * side, 1, g);
        }
    ui.flush();

    // ---- the figure itself: classic fixed-function OpenGL ----
    glUseProgram(0); glBindBuffer(GL_ARRAY_BUFFER, 0); glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0); glDisable(GL_TEXTURE_2D);
    glViewport((int)m, (int)(H - m - ch), (int)cw, (int)ch);
    glEnable(GL_SCISSOR_TEST); glScissor((int)m, (int)(H - m - ch), (int)cw, (int)ch);
    cx.vx = (int)m; cx.vy = (int)m; cx.vw = (int)cw; cx.vh = (int)ch; cx.marks.clear(); cx.labels.clear();
    float ax = cw / side, ay = ch / side, hx = (fig.right - fig.left) / 2, hy = (fig.top - fig.bottom) / 2, ox = (fig.right + fig.left) / 2, oy = (fig.top + fig.bottom) / 2;
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(ox - hx * ax / zoom - panX, ox + hx * ax / zoom - panX, oy - hy * ay / zoom - panY, oy + hy * ay / zoom - panY, -500, 500);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glEnable(GL_MULTISAMPLE); glDisable(GL_BLEND); glLineWidth(2); glPointSize(6); glShadeModel(GL_SMOOTH);
    if (fig.is3D) { glEnable(GL_DEPTH_TEST); glRotatef(rx, 1, 0, 0); glRotatef(ry, 0, 1, 0); } else glDisable(GL_DEPTH_TEST);
    cx.t = clockT;
    glPolygonMode(GL_FRONT_AND_BACK, cx.wire ? GL_LINE : GL_FILL);
    fig.draw(cx);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST); glDisable(GL_POLYGON_OFFSET_FILL);
    glViewport(0, 0, W, H);

    for (auto& l : cx.labels) ui.text(l.s, l.x, l.y - l.px * .7f, l.px, ink, l.face, l.align);
    if (verts) {
        size_t step = cx.marks.size() <= 16 ? 1 : cx.marks.size() / 12;
        for (auto& k : cx.marks) { ui.circle(k.x, k.y, 5, rgb(0xffffff)); ui.circle(k.x, k.y, 3.6f, rgb(0xe4572e)); }
        for (size_t i = 0; i < cx.marks.size(); i += step) {
            auto& k = cx.marks[i];
            if (k.s.empty()) continue;
            float tw = ui.textW(k.s, 12), bx = std::clamp(k.x + 8, m + 2, m + cw - tw - 14), by = std::clamp(k.y - 24, m + 2, m + ch - 22);
            ui.box(bx, by, tw + 10, 19, rgb(0x16202c, .84f), 5); ui.text(k.s, bx + 5, by + 1, 12, rgb(0xffffff));
        }
    }
    // ---- side panel ----
    float X = W - panel, Y = m + 2, w = panel - m;
    ui.text(fig.source, X, Y, 13, accent, 1); Y += 24;
    Y = ui.para(fig.title, X, Y, w, 26, ink, 1.3f, 1) + 8;
    Y = ui.para(fig.about, X, Y, w, 14, soft) + 12;
    ui.text("How it is drawn", X, Y, 14, ink, 1); Y += 25;
    for (auto& s : fig.calls) { ui.circle(X + 4, Y + 10, 2.5f, accent); Y = ui.para(s, X + 16, Y, w - 16, 13, ink) + 3; }
    Y = std::max(Y + 10, H - m - 226.f);
    float bw = (w - 10) / 2, bh = 32;
    if (ui.button(anim ? "Space  Stop" : "Space  Animate", X, Y, bw, bh, anim, base, accent, ink)) anim = !anim;
    if (ui.button("V  Vertices", X + bw + 10, Y, bw, bh, verts, base, accent, ink)) verts = !verts;
    Y += bh + 8;
    if (ui.button("W  Wireframe", X, Y, bw, bh, cx.wire, base, accent, ink)) cx.wire = !cx.wire;
    if (ui.button("C  Colours", X + bw + 10, Y, bw, bh, cx.theme > 0, base, accent, ink)) cx.theme = (cx.theme + 1) % 4;
    Y += bh + 8;
    if (fig.is3D) { if (ui.button("R  Reset", X, Y, w, bh, false, base, accent, ink)) reset(); }
    else {
        if (ui.button("G  Grid", X, Y, bw, bh, grid, base, accent, ink)) grid = !grid;
        if (ui.button("R  Reset", X + bw + 10, Y, bw, bh, false, base, accent, ink)) reset();
    }
    Y += bh + 10;
    if (fig.nMax) {
        ui.text(fig.nName + ": " + std::to_string(cx.n) + "   (+ / \xE2\x88\x92)", X, Y, 13, ink);
        float v = (float)cx.n;
        if (ui.slider(X + 170, Y + 10, w - 184, v, (float)fig.nMin, (float)fig.nMax, rgb(0xc3d0da), accent)) setN((int)std::lround(v));
    }
    ui.text(fig.is3D ? "Drag or arrows: rotate    Wheel: zoom" : "Drag or arrows: move    Wheel: zoom", X, H - m - 38.f, 12, soft);
    ui.text("S: screenshot    F: full screen    Esc: quit", X, H - m - 20.f, 12, soft);
    if (toast > 0) { float tw = ui.textW(toastMsg, 14) + 28; ui.box(m + cw / 2 - tw / 2, m + 16, tw, 32, rgb(0x16202c, .9f), 8); ui.text(toastMsg, m + cw / 2, m + 22, 14, rgb(0xffffff), 0, 1); }
    ui.end();
    rt.resolve();
}

// Scripted tour for the preview video: shape, vertices, wireframe, count, colours.
inline void demo(float t) {
    anim = t > 1.0f; clockT = std::max(0.f, t - 1.0f);
    verts = t > 3 && t < 5.4f; cx.wire = t > 5.4f && t < 7.6f;
    if (fig.nMax) { float k = (t - 7.6f) / 2.2f; cx.n = k < 0 || k >= 1 ? fig.n : (int)(fig.nMin + (fig.nMax - fig.nMin) * k * k); }
    cx.theme = t < 9.8f || t > 12 ? 0 : 1 + std::min(2, int((t - 9.8f) / .75f));
    ry = fig.rotY + clockT * 32;
}
inline void display() { scene(); rt.blitTo(0, W, H); glutSwapBuffers(); }
inline void idle() {
    int now = glutGet(GLUT_ELAPSED_TIME); float dt = std::min(.05f, (now - lastMs) / 1000.f); lastMs = now;
    if (anim) { clockT += dt; if (fig.is3D && !dragging) ry += 30 * dt; }
    toast -= dt;
    glutPostRedisplay();
}
inline void shot() { std::string n = nextShotName(); auto d = readRGB(rt.rfbo, W, H); toastMsg = paint::savePNG(n, d.data(), W, H) ? "Saved " + n : "Could not save " + n; toast = 2; }
inline void key(unsigned char k, int, int) {
    switch (k) {
    case 27: glutLeaveMainLoop(); break;
    case ' ': anim = !anim; break;
    case 'v': case 'V': verts = !verts; break;
    case 'w': case 'W': cx.wire = !cx.wire; break;
    case 'c': case 'C': cx.theme = (cx.theme + 1) % 4; break;
    case 'g': case 'G': grid = !grid; break;
    case 'r': case 'R': reset(); break;
    case 's': case 'S': shot(); break;
    case '+': case '=': setN(cx.n + 1); break;
    case '-': case '_': setN(cx.n - 1); break;
    case 'f': case 'F': full = !full; if (full) glutFullScreen(); else { glutReshapeWindow(1280, 720); glutPositionWindow(80, 60); } break;
    }
}
inline void special(int k, int, int) {
    float d = fig.is3D ? 4.f : (fig.right - fig.left) * .02f;
    if (k == GLUT_KEY_LEFT) { if (fig.is3D) ry -= d; else panX -= d; }
    if (k == GLUT_KEY_RIGHT) { if (fig.is3D) ry += d; else panX += d; }
    if (k == GLUT_KEY_UP) { if (fig.is3D) rx -= d; else panY += d; }
    if (k == GLUT_KEY_DOWN) { if (fig.is3D) rx += d; else panY -= d; }
}
inline void mouse(int b, int s, int x, int y) {
    ui.mx = (float)x; ui.my = (float)y; px = x; py = y;
    if (b == GLUT_LEFT_BUTTON) { ui.down = s == GLUT_DOWN; if (ui.down) ui.pressed = true; dragging = ui.down && x < W - 384; }
}
inline void wheel(int, int d, int, int) { zoom = std::clamp(zoom * (d > 0 ? 1.1f : 1 / 1.1f), .3f, 12.f); }
inline void motion(int x, int y) {
    ui.mx = (float)x; ui.my = (float)y;
    if (dragging) {
        if (fig.is3D) { ry += (x - px) * .5f; rx += (y - py) * .5f; }
        else { float k = (fig.right - fig.left) / (std::min(W - 420, H - 48) * zoom); panX += (x - px) * k; panY -= (y - py) * k; }
    }
    px = x; py = y;
}
inline void passive(int x, int y) { ui.mx = (float)x; ui.my = (float)y; }
inline void reshape(int w, int h) { W = std::max(w, 760); H = std::max(h, 560); }
} // namespace figapp

// wglGetProcAddress does not return the OpenGL 1.1 entry points; those come from opengl32.dll.
inline GLADapiproc glutLoader(const char* name) {
    auto p = (GLADapiproc)glutGetProcAddress(name);
    return p ? p : (GLADapiproc)GetProcAddress(GetModuleHandleA("opengl32.dll"), name);
}

// Recording needs an OpenGL context but no window on screen: this window is never shown.
inline bool hiddenContext() {
    WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"capture"; wc.style = CS_OWNDC;
    RegisterClassW(&wc);
    HDC dc = GetDC(CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"capture", L"", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, wc.hInstance, nullptr));
    PIXELFORMATDESCRIPTOR pf = { sizeof pf, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32 };
    pf.cDepthBits = 24;
    if (!SetPixelFormat(dc, ChoosePixelFormat(dc, &pf), &pf)) return false;
    return wglMakeCurrent(dc, wglCreateContext(dc)) != 0;
}
inline GLADapiproc wglLoader(const char* name) {
    auto p = (GLADapiproc)wglGetProcAddress(name);
    return p ? p : (GLADapiproc)GetProcAddress(GetModuleHandleA("opengl32.dll"), name);
}

inline int runFigure(int argc, char** argv, const Figure& f) {
    using namespace figapp;
    fig = f; cap = CaptureArgs::parse(argc, argv);
    if (cap.active()) {
        if (!hiddenContext() || !gladLoadGL(wglLoader)) { fprintf(stderr, "OpenGL 3.3 is required.\n"); return 1; }
        ui.init(); reset();
        W = cap.w; H = cap.h;
        if (cap.shot) { demo(cap.at); scene(); cap.emit(rt.rfbo, W, H); }
        else for (int i = 0, n = int(cap.seconds * cap.fps); i < n; i++) { demo(i / (float)cap.fps); scene(); cap.emit(rt.rfbo, W, H); }
        checkGL("figure");
        return 0;
    }
    SetProcessDPIAware();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(W, H); glutInitWindowPosition(80, 60);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutCreateWindow((fig.source + " - " + fig.title).c_str());
    if (!gladLoadGL(glutLoader)) { fprintf(stderr, "OpenGL 3.3 is required.\n"); return 1; }
    ui.init(); reset();
    if (auto vs = (BOOL(WINAPI*)(int))glutGetProcAddress("wglSwapIntervalEXT")) vs(1);
    glutDisplayFunc(display); glutIdleFunc(idle); glutReshapeFunc(reshape);
    glutKeyboardFunc(key); glutSpecialFunc(special); glutMouseFunc(mouse);
    glutMotionFunc(motion); glutPassiveMotionFunc(passive); glutMouseWheelFunc(wheel);
    lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
    return 0;
}

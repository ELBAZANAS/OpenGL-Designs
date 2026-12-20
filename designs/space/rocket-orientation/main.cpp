// Task 3 - Two rocket orbits side by side.
//   Left  ("Currently"):   the nose always points at the Earth.
//   Right ("I want this"): after lift-off the nose turns and follows the orbit.
// Both rockets use the same matrix chain. Only the local rotation is different:
//   M = T(centre) * Rz(theta) * T(r, 0) * Rz(phi)     left: phi = 90 deg,  right: phi goes 90 -> 0 deg
#include "app3d.h"

struct RocketApp : App3D {
    Program flat, earth;
    GLuint vao = 0, vbo = 0;
    bool ghosts = true, trail = true, axes = false, space = true, launch = true;
    float theta = -90, speed = 40, lap = 0;       // degrees, degrees per second
    float panelW = 0, panelH = 0, unit = 1; vec2 c[2];

    void init() override {
        flat.build("flat", "#version 330 core\nlayout(location=0) in vec2 p; uniform mat4 M,P; void main(){ gl_Position=P*M*vec4(p,0,1); }",
                   "#version 330 core\nuniform vec4 c; out vec4 o; void main(){ o=c; }");
        earth.build("earth", "#version 330 core\nlayout(location=0) in vec2 p; uniform mat4 M,P; out vec2 q; void main(){ q=p; gl_Position=P*M*vec4(p,0,1); }",
R"(#version 330 core
in vec2 q; out vec4 o; uniform float spin;
float h(vec3 p){ p=fract(p*0.3183099+0.1); p*=17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }
float n(vec3 x){ vec3 i=floor(x),f=fract(x); f=f*f*(3.0-2.0*f);
 return mix(mix(mix(h(i),h(i+vec3(1,0,0)),f.x),mix(h(i+vec3(0,1,0)),h(i+vec3(1,1,0)),f.x),f.y),mix(mix(h(i+vec3(0,0,1)),h(i+vec3(1,0,1)),f.x),mix(h(i+vec3(0,1,1)),h(i+vec3(1,1,1)),f.x),f.y),f.z); }
float fbm(vec3 p){ float a=0.5,s=0.0; for(int i=0;i<6;i++){ s+=a*n(p); p=p*2.03+1.7; a*=0.5; } return s; }
void main(){
  float r=length(q);
  if(r>1.0){ float g=exp(-(r-1.0)*16.0)*smoothstep(1.35,1.0,r); o=vec4(0.35,0.65,1.0,g*0.75); return; }
  vec3 N=vec3(q,sqrt(1.0-r*r)); float a=spin; vec3 p=vec3(N.x*cos(a)+N.z*sin(a),N.y,-N.x*sin(a)+N.z*cos(a));
  float l=fbm(p*1.9+4.2), e=smoothstep(0.50,0.53,l);
  vec3 sea=mix(vec3(0.02,0.10,0.28),vec3(0.05,0.32,0.52),smoothstep(0.36,0.52,l));
  vec3 land=mix(vec3(0.12,0.34,0.12),vec3(0.55,0.45,0.25),smoothstep(0.52,0.66,fbm(p*5.0)));
  vec3 c=mix(sea,land,e); c=mix(c,vec3(0.92,0.96,1.0),smoothstep(0.80,0.90,abs(p.y)+0.12*(fbm(p*6.0)-0.5)));
  float cl=smoothstep(0.52,0.72,fbm(p*3.1+vec3(a*0.4,0,9))); c=mix(c,vec3(1),cl*0.8);
  vec3 L=normalize(vec3(-0.45,0.5,0.75)); float d=max(dot(N,L),0.0);
  c*=0.10+1.05*d; c+=vec3(0.30,0.55,1.0)*pow(1.0-N.z,3.0)*(0.25+0.75*d);
  c+=(1.0-e)*(1.0-cl)*vec3(0.8)*pow(max(dot(reflect(-L,N),vec3(0,0,1)),0.0),40.0)*0.5;
  o=vec4(pow(c,vec3(0.8)),smoothstep(1.0,0.992,r)+0.0); if(o.a<1.0) o=mix(vec4(0.35,0.65,1.0,0.75),vec4(o.rgb,1),o.a);
})");
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    }
    // Local rotation of the right-hand rocket: 90 degrees on the pad, 0 once it is in orbit.
    float phiRight() const {
        if (!launch || lap >= 1) return 0;
        float u = std::clamp((theta + 90) / 45.f, 0.f, 1.f); u = u * u * (3 - 2 * u);
        return 90 * (1 - u);
    }
    static mat4 rotZ(float deg) { return glm::rotate(mat4(1), glm::radians(deg), vec3(0, 0, 1)); }
    mat4 model(int side, float th, float phi) const {
        return glm::translate(mat4(1), vec3(c[side], 0)) * glm::scale(mat4(1), vec3(unit)) * rotZ(th) * glm::translate(mat4(1), vec3(1, 0, 0)) * rotZ(phi);
    }
    void update(float dt) override {
        theta += speed * dt;
        while (theta >= 270) { theta -= 360; lap++; }
    }
    void restart() { theta = -90; lap = 0; }
    void key(int k) override {
        if (k == GLFW_KEY_G) ghosts = !ghosts;
        if (k == GLFW_KEY_T) trail = !trail;
        if (k == GLFW_KEY_A) axes = !axes;
        if (k == GLFW_KEY_C) space = !space;
        if (k == GLFW_KEY_L) { launch = !launch; restart(); }
        if (k == GLFW_KEY_R) restart();
        if (k == GLFW_KEY_EQUAL || k == GLFW_KEY_KP_ADD) speed = std::min(speed + 10, 160.f);
        if (k == GLFW_KEY_MINUS || k == GLFW_KEY_KP_SUBTRACT) speed = std::max(speed - 10, 0.f);
    }
    void demo(float t) override {
        static int step = -1; int s = int(t / 12.5f);
        if (s != step) { step = s; if (s == 0) restart(); }
        speed = t < 1.2f ? 0.f : 38.f;
        space = t < 9 || t > 17; axes = t > 5.5f && t < 13; ghosts = true; trail = true;
    }
    void shape(const std::vector<vec2>& p, const mat4& M, vec4 col, GLenum mode = GL_TRIANGLE_FAN) {
        mat4 P = glm::ortho(0.f, (float)W, (float)H, 0.f);
        // y grows downwards on the screen, so the maths plane is flipped once here.
        flat.use(); glUniformMatrix4fv(flat.u("M"), 1, 0, &M[0][0]); glUniformMatrix4fv(flat.u("P"), 1, 0, &P[0][0]); flat.f4("c", col.x, col.y, col.z, col.w);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, p.size() * 8, p.data(), GL_STREAM_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, nullptr);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_DEPTH_TEST);
        glDrawArrays(mode, 0, (GLsizei)p.size());
    }
    // The rocket is modelled once, nose along +y, centred on the orbit.
    void rocket(mat4 M, float alpha, bool flame) {
        M = glm::scale(mat4(1), vec3(1, -1, 1)) * M; M = glm::translate(mat4(1), vec3(0, (float)H, 0)) * M;
        const float s = .15f; auto S = [&](std::vector<vec2> v) { for (auto& a : v) a *= s; return v; };
        vec4 body = space ? vec4(.93f, .95f, .98f, alpha) : vec4(.361f, .110f, .404f, alpha), dark = space ? vec4(.62f, .68f, .77f, alpha) : body, red = space ? vec4(.93f, .28f, .22f, alpha) : body;
        if (flame) {
            float f = 1 + .22f * std::sin(time * 43) + .12f * std::sin(time * 71);
            shape(S({ { -.26f, -.82f }, { .26f, -.82f }, { .14f, -1.25f * f }, { 0, -1.65f * f }, { -.14f, -1.25f * f } }), M, { 1, .55f, .12f, .9f * alpha });
            shape(S({ { -.15f, -.82f }, { .15f, -.82f }, { 0, -1.2f * f } }), M, { 1, .93f, .6f, alpha });
        }
        shape(S({ { -.32f, -.05f }, { -.32f, -.75f }, { -.78f, -.75f } }), M, red);
        shape(S({ { .32f, -.05f }, { .32f, -.75f }, { .78f, -.75f } }), M, red);
        shape(S({ { -.26f, -.70f }, { .26f, -.70f }, { .32f, -.86f }, { -.32f, -.86f } }), M, dark);
        shape(S({ { -.38f, .55f }, { -.38f, -.72f }, { .38f, -.72f }, { .38f, .55f } }), M, body);
        if (space) shape(S({ { .12f, .55f }, { .12f, -.72f }, { .38f, -.72f }, { .38f, .55f } }), M, { .72f, .77f, .85f, alpha });
        shape(S({ { -.38f, .55f }, { .38f, .55f }, { .24f, .85f }, { 0, 1.15f }, { -.24f, .85f } }), M, red);
        if (!space) shape(S({ { -.2f, .58f }, { .2f, .58f }, { 0, .96f } }), M, { 1, 1, 1, alpha });       // white window of the original drawing
        else {
            std::vector<vec2> w, w2; for (int i = 0; i < 24; i++) { vec2 d(std::cos(i * PI / 12), std::sin(i * PI / 12)); w.push_back((vec2(0, .18f) + .2f * d) * s); w2.push_back((vec2(0, .18f) + .14f * d) * s); }
            shape(w, M, { .3f, .36f, .46f, alpha }); shape(w2, M, { .45f, .8f, 1, alpha });
        }
    }
    vec2 toScreen(int side, float th, float r = 1) const { float a = glm::radians(th); vec2 p = c[side] + unit * r * vec2(std::cos(a), std::sin(a)); return { p.x, H - p.y }; }
    static std::string num(float v) { char b[24]; snprintf(b, sizeof b, "%6.2f", v + 0.f); return b; }

    void matrixCard(float x, float y, float w, float h, float phi, bool left) {
        RGBA ink = space ? rgb(0xe9eff7) : rgb(0x2a1430), soft = space ? rgb(0x9fb0c6) : rgb(0x6b5872), acc = space ? rgb(0x67d0ff) : rgb(0x8a2f9c);
        ui.box(x, y, w, h, space ? rgb(0x101a2b, .92f) : rgb(0xf6f0f8), 12);
        ui.text(left ? "Nose toward the Earth" : "Nose along the orbit", x + 18, y + 12, 16, ink, 1);
        ui.text("M = T(centre) \xC2\xB7 Rz(\xCE\xB8) \xC2\xB7 T(r, 0) \xC2\xB7 Rz(\xCF\x86)", x + 18, y + 38, 15, acc, 2);
        char b[96]; snprintf(b, sizeof b, "\xCE\xB8 = %4.0f\xC2\xB0     \xCF\x86 = %3.0f\xC2\xB0     heading = %4.0f\xC2\xB0", theta, phi, std::fmod(theta + phi + 90 + 540, 360.f) - 180);
        ui.text(b, x + 18, y + 64, 14, ink, 2);
        ui.para(left ? "\xCF\x86 is fixed at 90\xC2\xB0. The orbit rotation carries the rocket and turns it with its tail outwards."
                     : "\xCF\x86 starts at 90\xC2\xB0 for lift-off and drops to 0\xC2\xB0. From then on the nose points along the tangent.", x + 18, y + 90, w - 250, 13, soft);
        mat4 m = rotZ(theta) * glm::translate(mat4(1), vec3(1, 0, 0)) * rotZ(phi);
        float mx = x + w - 210, my = y + 34;
        ui.text("T(centre) left out, r = 1", mx + 6, y + 13, 11, soft);
        for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) { float v = r == 2 ? (k == 2 ? 1.f : 0.f) : k == 2 ? m[3][r] : m[k][r]; ui.text(num(std::fabs(v) < .005f ? 0 : v), mx + k * 62, my + r * 27, 15, ink, 2); }
        for (float s : { 0.f, 1.f }) { float bx = mx - 4 + s * 198; ui.line(bx, my - 2, bx, my + 78, 2, soft); ui.line(bx, my - 2, bx + (s ? -6 : 6), my - 2, 2, soft); ui.line(bx, my + 78, bx + (s ? -6 : 6), my + 78, 2, soft); }
    }
    void draw() override {
        rt.bind(); RGBA bg = space ? rgb(0x050a14) : rgb(0xffffff);
        glClearColor(bg.r, bg.g, bg.b, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        RGBA ink = space ? rgb(0xf2f6fb) : rgb(0x5c1d6b), line = space ? rgb(0x7fa6cf, .65f) : rgb(0x5c1d6b);
        float bar = 58, card = 140, m = 20; panelW = (W - 3 * m) / 2; panelH = H - bar - card - 3 * m;
        unit = std::min(panelW * .36f, panelH * .375f);
        for (int s = 0; s < 2; s++) c[s] = { m + panelW / 2 + s * (panelW + m), H - (m + 34 + (panelH - 34) / 2) };
        ui.begin(W, H);
        if (space) for (int i = 0; i < 320; i++) {
            auto r = [&](float k) { float v = std::sin(i * k) * 43758.5f; return v - std::floor(v); };
            float tw = .55f + .45f * std::sin(time * (1 + 2 * r(3.3f)) + i); ui.circle(r(12.98f) * W, r(78.23f) * (H - bar), .5f + r(5.1f) * 1.1f, rgb(0xdbe8ff, tw * (.25f + .6f * r(9.7f))));
        }
        for (int s = 0; s < 2; s++) {
            vec2 k = toScreen(s, 0, 0);
            ui.text(s ? "I WANT THIS" : "CURRENTLY", k.x, m + 2, 24, ink, 1, 1);
            if (space) ui.ring(k.x, k.y, unit, rgb(0x7fa6cf, .4f), 1.5f); else ui.ring(k.x, k.y, unit, line, 1.6f);
        }
        ui.flush();
        for (int s = 0; s < 2; s++) {                         // the Earth
            mat4 M = glm::translate(mat4(1), vec3(c[s], 0)) * glm::scale(mat4(1), vec3(unit * .70f)), P = glm::ortho(0.f, (float)W, 0.f, (float)H);
            if (space) {
                std::vector<vec2> q = { { -1.4f, -1.4f }, { 1.4f, -1.4f }, { 1.4f, 1.4f }, { -1.4f, 1.4f } };
                glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, q.size() * 8, q.data(), GL_STREAM_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, nullptr);
                earth.use(); glUniformMatrix4fv(earth.u("M"), 1, 0, &M[0][0]); glUniformMatrix4fv(earth.u("P"), 1, 0, &P[0][0]); earth.f1("spin", time * .12f);
                glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_DEPTH_TEST); glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
            }
        }
        if (!space) for (int s = 0; s < 2; s++) { vec2 k = toScreen(s, 0, 0); ui.circle(k.x, k.y, unit * .70f, line); }
        float phi[2] = { 90, phiRight() };
        if (trail) for (int s = 0; s < 2; s++) {
            float span = std::min(110.f, lap > 0 ? 110.f : theta + 90);
            for (float a = 1; a < span; a += 2) { vec2 p = toScreen(s, theta - a), q = toScreen(s, theta - a - 2); ui.line(p.x, p.y, q.x, q.y, 4 * (1 - a / 110) + .6f, rgb(space ? 0xffa94d : 0xc77dd6, .85f * (1 - a / 110))); }
        }
        ui.flush();
        // The four poses shown on the slide: -90, -45, 0 and 45 degrees.
        if (ghosts) for (int s = 0; s < 2; s++) for (int i = 0; i < 4; i++) { float th = -90.f + 45 * i; rocket(model(s, th, s == 0 ? 90.f : (i == 0 && launch ? 90.f : 0.f)), space ? .30f : .28f, false); }
        for (int s = 0; s < 2; s++) rocket(model(s, theta, phi[s]), 1, speed > 0 && !paused);
        if (axes) for (int s = 0; s < 2; s++) {
            mat4 M = model(s, theta, phi[s]); vec4 o = M * vec4(0, 0, 0, 1), x = M * vec4(.36f, 0, 0, 1), y = M * vec4(0, .42f, 0, 1); vec2 k = toScreen(s, 0, 0);
            ui.line(k.x, k.y, o.x, H - o.y, 1.5f, rgb(space ? 0xffffff : 0x5c1d6b, .35f));
            ui.arrow(o.x, H - o.y, x.x, H - x.y, 3, rgb(0xff5a4f)); ui.arrow(o.x, H - o.y, y.x, H - y.y, 3, rgb(0x37c978));
            ui.text("local x", x.x + 6, H - x.y - 8, 12, rgb(0xff5a4f), 1); ui.text("nose", y.x + 6, H - y.y - 8, 12, rgb(0x37c978), 1);
        }
        for (int s = 0; s < 2; s++) matrixCard(m + s * (panelW + m), H - bar - card - m, panelW, card, phi[s], s == 0);
        RGBA base = space ? rgb(0x22304a) : rgb(0xe9ddee), acc = space ? rgb(0x2b7fd4) : rgb(0x7b2a8e), bi = space ? rgb(0xdfe8f4) : rgb(0x3b1746);
        float x = m, y = H - 50.f;
        auto B = [&](const char* s, float w, bool on) { bool r = ui.button(s, x, y, w, 34, on, base, acc, bi); x += w + 8; return r; };
        if (B(paused ? "Space  Play" : "Space  Pause", 122, paused)) paused = !paused;
        if (B("R  Restart", 96, false)) restart();
        if (B("G  Poses", 92, ghosts)) ghosts = !ghosts;
        if (B("T  Trail", 84, trail)) trail = !trail;
        if (B("A  Axes", 84, axes)) axes = !axes;
        if (B("L  Lift-off", 98, launch)) { launch = !launch; restart(); }
        if (B("C  Style", 88, !space)) space = !space;
        ui.text("Speed", x + 12, y + 7, 14, ink); ui.slider(x + 66, y + 17, 130, speed, 0, 160, base, acc);
        char b[32]; snprintf(b, sizeof b, "%.0f\xC2\xB0/s", speed); ui.text(b, x + 210, y + 7, 14, ink);
        ui.text("P: screenshot   F: full screen", W - m, y + 9, 12, space ? rgb(0x8fa2ba) : rgb(0x6b5872), 0, 2);
        drawToast();
        ui.end();
    }
    bool overUi(float, float) override { return true; }
};

int main(int argc, char** argv) { RocketApp a; return a.run(argc, argv, "Task 3 - Rocket orbiting the Earth"); }

// Task 4 (d) - Ball travelling along a helix.
#include "anim_app.h"

struct Helix : AnimApp {
    float R = 2, pitch = 1.5f, turns = 3, speed = 3.2f, u = 0, sgn = 1, r = .38f; bool frame = true, full_ = true; Mesh coil; float built[3] = { 0, 0, 0 }; glm::quat q{ 1, 0, 0, 0 };
    void setup() override {
        figure = "FIGURE 4.44 (d)"; heading = "Ball traveling along a helix";
        about = "A circle in two directions plus steady motion in the third. The ball keeps a constant speed along the curve.";
        param("Radius", &R, 1, 3, "%.1f m"); param("Rise per turn", &pitch, .6f, 2.6f, "%.1f m"); param("Turns", &turns, 1, 6, "%.1f"); param("Speed", &speed, 0, 8, "%.1f m/s");
        toggle("A  Curve frame", GLFW_KEY_A, &frame); toggle("T  Coil", GLFW_KEY_T, &full_);
        cam.yaw = 35; cam.pitch = 24; cam.dist = 14; cam.target = { 0, 2.9f, 0 }; st.radius = 9;
    }
    void restart() override { u = 0; sgn = 1; }
    float b() const { return pitch / (2 * PI); }
    vec3 P(float a) const { return { R * std::cos(a), .75f + b() * a, R * std::sin(a) }; }
    void step(float dt) override {
        float ds = speed * dt; u += sgn * ds / std::sqrt(R * R + b() * b());          // equal arc length per second
        float end = 2 * PI * turns; if (u > end) { u = end; sgn = -1; } if (u < 0) { u = 0; sgn = 1; }
        q = roll(q, tangent() * sgn, vec3(0, 1, 0), ds, r);
    }
    vec3 tangent() const { return glm::normalize(vec3(-R * std::sin(u), b(), R * std::cos(u))); }
    void scene() override {
        if (built[0] != R || built[1] != pitch || built[2] != turns) {
            std::vector<vec3> p; int n = (int)(turns * 72); for (int i = 0; i <= n; i++) p.push_back(P(2 * PI * turns * i / n));
            Builder k; k.tube(p, .055f, 12); coil.upload(k.v, k.i, GL_DYNAMIC_DRAW); built[0] = R; built[1] = pitch; built[2] = turns;
        }
        cam.target.y = .75f + pitch * turns / 2;
        if (full_) st.add(coil, mat4(1), dark);
        float top = .75f + pitch * turns; boxAt({ 0, top / 2, 0 }, { .04f, top / 2, .04f }, plate);
        ballAt(P(u), r, q, teal);
        live = { fmtv("x = R cos t     = %+.2f", R * std::cos(u)), fmtv("z = R sin t     = %+.2f", R * std::sin(u)), fmtv("y = y0 + c t    = %+.2f", P(u).y), fmtv("curvature R/(R\xC2\xB2+c\xC2\xB2) = %.2f", R / (R * R + b() * b())) };
    }
    void labels() override {
        if (!frame) return;
        vec3 p = P(u), t = tangent(), n = { -std::cos(u), 0, -std::sin(u) }, bn = glm::cross(t, n); vec2 a, e;
        auto arr = [&](vec3 d, uint32_t c, const char* s) { if (screen(p, a) && screen(p + d * 1.3f, e)) { ui.arrow(a.x, a.y, e.x, e.y, 3, rgb(c), 10); ui.text(s, e.x + 6, e.y - 9, 14, rgb(c), 1); } };
        arr(t, 0xe4572e, "T"); arr(n, 0x3f3d9e, "N"); arr(bn, 0x2e8b57, "B");
    }
    void tour(float t) override { cam.yaw = 35 + t * 7; cam.pitch = 24 + 10 * std::sin(t * .5f); if (t > 8) { turns = std::min(5.f, 3 + (t - 8) * .8f); pitch = 1.1f + .4f * std::max(0.f, 1 - (t - 8)); cam.dist = 15; } speed = 4.5f; }
};
int main(int argc, char** argv) { Helix a; return a.run(argc, argv, "Task 4 (d) - Ball traveling along a helix"); }

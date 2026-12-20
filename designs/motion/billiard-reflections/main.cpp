// Task 4 (g) - Pool table with one ball that bounces off the cushions.
#include "anim_app.h"

struct Pool : AnimApp {
    const float hx = 4.4f, hz = 2.4f, r = .22f, bed = 1.2f; float speed = 4, aim = 33, fr = 0, v = 0, cool = 0; vec2 p{ 0 }, d{ 1, 0 }; glm::quat q{ 1, 0, 0, 0 }; int hits = 0; bool path = true, aimLine = true; std::vector<vec3> trail;
    void setup() override {
        figure = "FIGURE 4.44 (g)"; heading = "Pool table with one ball";
        about = "The ball rolls without slipping and bounces off each cushion at the angle it came in.";
        param("Shot speed", &speed, 1, 9, "%.1f m/s"); param("Shot angle", &aim, 0, 360, "%.0f\xC2\xB0"); param("Friction", &fr, 0, 1.2f, "%.2f m/s\xC2\xB2");
        toggle("S  Shoot", GLFW_KEY_S, nullptr, [this] { shoot(); }); toggle("T  Path", GLFW_KEY_T, &path); toggle("A  Aim line", GLFW_KEY_A, &aimLine);
        cam.yaw = 24; cam.pitch = 36; cam.dist = 16; cam.target = { 0, .9f, 0 }; st.radius = 8;
    }
    void shoot() { float a = glm::radians(aim); d = { std::cos(a), -std::sin(a) }; v = speed; hits = 0; trail.clear(); trail.push_back(at()); cool = 0; }
    void restart() override { p = { -2.6f, 1.1f }; q = { 1, 0, 0, 0 }; shoot(); }
    vec3 at() const { return { p.x, bed + r, p.y }; }
    void step(float dt) override {
        if (v <= 0) return;
        float ds = v * dt; p += d * ds; q = roll(q, { d.x, 0, d.y }, { 0, 1, 0 }, ds, r); v = std::max(0.f, v - fr * dt);
        // Reflect about the cushion normal: only the component across the cushion changes sign.
        for (int i = 0; i < 2; i++) { float lim = (i ? hz : hx) - r; if (std::fabs(p[i]) > lim && p[i] * d[i] > 0) { p[i] = std::copysign(2 * lim - std::fabs(p[i]), p[i]); d[i] = -d[i]; hits++; trail.push_back(at()); if (trail.size() > 24) trail.erase(trail.begin()); } }
    }
    void scene() override {
        Material felt{ lin(0x1f8a70), .9f }, wood{ lin(0x7a4526), .35f }, cush{ lin(0x17705b), .85f }, brass{ lin(0xd9b36a), .25f, 1 };
        boxAt({ 0, bed - .1f, 0 }, { hx + .1f, .1f, hz + .1f }, felt);
        for (float s : { -1.f, 1.f }) {
            boxAt({ s * (hx + .12f), bed + .13f, 0 }, { .12f, .13f, hz + .24f }, cush); boxAt({ 0, bed + .13f, s * (hz + .12f) }, { hx + .24f, .13f, .12f }, cush);
            boxAt({ s * (hx + .45f), bed - .02f, 0 }, { .22f, .3f, hz + .67f }, wood); boxAt({ 0, bed - .02f, s * (hz + .45f) }, { hx + .23f, .3f, .22f }, wood);
            for (float z : { -1.f, 1.f }) boxAt({ s * (hx + .1f), (bed - .3f) / 2, z * (hz + .1f) }, { .2f, (bed - .3f) / 2, .2f }, wood);
            for (int i = -3; i <= 3; i++) if (i) st.add(ball, glm::translate(mat4(1), vec3(i * hx / 4, bed + .285f, s * (hz + .45f))) * glm::scale(mat4(1), vec3(.045f, .012f, .045f)), brass);
        }
        Material b = teal; b.rough = .1f; ballAt(at(), r, q, b);
        live = { fmtv("position  (%+.2f, %+.2f)", p.x, p.y), fmtv("direction (%+.2f, %+.2f)", d.x, d.y), fmtv("speed     %.2f m/s", v), "cushion hits: " + std::to_string(hits) };
    }
    void overlay() override {
        float y = bed + .012f;
        if (path && !trail.empty()) { std::vector<vec3> t; for (auto& a : trail) t.push_back({ a.x, y, a.z }); t.push_back({ p.x, y, p.y }); st.lines(t, { 1, .95f, .75f, .85f }, 2.5f); }
        if (aimLine && v > 0) {                               // predicted path: the next three cushions
            vec2 a = p, e = d; std::vector<vec3> t = { { a.x, y, a.y } };
            for (int k = 0; k < 3; k++) { float tx = e.x ? ((e.x > 0 ? 1 : -1) * (hx - r) - a.x) / e.x : 1e9f, tz = e.y ? ((e.y > 0 ? 1 : -1) * (hz - r) - a.y) / e.y : 1e9f, s = std::max(0.f, std::min(tx, tz)); a += e * s; if (tx < tz) e.x = -e.x; else e.y = -e.y; t.push_back({ a.x, y, a.y }); }
            st.lines(t, { 1, .55f, .3f, .55f }, 2);
        }
    }
    void tour(float t) override { cam.yaw = 24 + 5 * std::sin(t * .3f); cam.pitch = t > 8 ? 62.f : 36.f; static bool s = false; if (t > 8 && !s) { s = true; aim = 118; speed = 6; fr = .8f; shoot(); } }
};
int main(int argc, char** argv) { Pool a; return a.run(argc, argv, "Task 4 (g) - Pool table with one ball"); }

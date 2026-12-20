// Task 4 (b) - Ball rolling down a steep plane and then a gentler one.
#include "anim_app.h"

struct TwoPlanes : AnimApp {
    float a1 = 36, a2 = 10, r = .5f, s = 0, v = 0, wait = 0; const float L1 = 5.5f, L2 = 6; glm::quat q{ 1, 0, 0, 0 }; bool arrows = true, path = true;
    void setup() override {
        figure = "FIGURE 4.44 (b)"; heading = "Ball rolling down two planes";
        about = "The slope changes at the fold. The speed carries over, but the acceleration drops on the second plane.";
        param("First slope", &a1, 15, 50, "%.0f\xC2\xB0", true); param("Second slope", &a2, 0, 14, "%.0f\xC2\xB0", true);
        toggle("A  Arrow", GLFW_KEY_A, &arrows); toggle("T  Path", GLFW_KEY_T, &path);
        cam.yaw = 35; cam.pitch = 24; cam.dist = 17; cam.target = { 0, 1.5f, 0 }; st.radius = 10;
    }
    void restart() override { s = v = wait = 0; q = { 1, 0, 0, 0 }; }
    static vec3 D(float a) { a = glm::radians(a); return { std::cos(a), -std::sin(a), 0 }; }
    static vec3 N(float a) { a = glm::radians(a); return { std::sin(a), std::cos(a), 0 }; }
    vec3 fold() const { return { -.4f, L2 * std::sin(glm::radians(a2)) + .3f, 0 }; }
    // The centre stays one radius above both planes. Near the fold it turns early,
    // at distance r tan((a1 - a2) / 2) from the fold, so the ball never cuts into a plane.
    float early() const { return r * std::tan(glm::radians(a1 - a2) / 2); }
    float len1() const { return L1 - .7f - early(); }
    float len2() const { return L2 - .5f - early(); }
    vec3 centre(float d) const { vec3 k = fold() - D(a1) * early() + N(a1) * r; return d < len1() ? k - D(a1) * (len1() - d) : k + D(a2) * (d - len1()); }
    void step(float dt) override {
        if (s >= len1() + len2()) { wait += dt; if (wait > 1) restart(); return; }
        float an = s < len1() ? a1 : a2, a = 5.f / 7 * 9.81f * std::sin(glm::radians(an)), ds = v * dt + .5f * a * dt * dt;
        v += a * dt; s += ds; q = roll(q, D(an), N(an), ds, r);
    }
    void plane(vec3 a, float an, float L) {
        mat4 R = glm::translate(mat4(1), a + D(an) * (L / 2)) * glm::rotate(mat4(1), -glm::radians(an), vec3(0, 0, 1));
        boxAt({ 0, -.1f, 0 }, { L / 2, .1f, 2 }, plate, R); for (float z : { -2.f, 2.f }) boxAt({ 0, .03f, z }, { L / 2, .05f, .05f }, dark, R);
    }
    void scene() override {
        vec3 top = fold() - D(a1) * L1; plane(top, a1, L1); plane(fold(), a2, L2);
        for (float z : { -1.6f, 1.6f }) { float h = top.y - .62f; boxAt({ top.x + .35f, h / 2, z }, { .09f, h / 2, .09f }, dark); h = fold().y - .28f; if (h > .1f) boxAt({ fold().x, h / 2, z }, { .09f, h / 2, .09f }, dark); }
        ballAt(centre(s), r, q, teal);
        bool one = s < len1(); float a = 5.f / 7 * 9.81f * std::sin(glm::radians(one ? a1 : a2));
        live = { one ? "plane 1" : "plane 2", fmtv("a = 5/7 g sin \xCE\xB8 = %.2f m/s\xC2\xB2", wait > 0 ? 0 : a), fmtv("v             = %.2f m/s", wait > 0 ? 0 : v), fmtv("\xCF\x89 = v / r     = %.2f rad/s", wait > 0 ? 0 : v / r) };
    }
    void overlay() override { if (!path) return; std::vector<vec3> p; for (int i = 0; i <= 80; i++) p.push_back(centre((len1() + len2()) * i / 80) + vec3(0, 0, r * 1.02f)); st.lines(p, { .89f, .34f, .18f, .9f }, 2.5f); }
    void labels() override { vec2 a, b; vec3 p = centre(s), d = D(s < len1() ? a1 : a2) * (.25f + v * .3f); if (arrows && wait == 0 && screen(p, a) && screen(p + d, b)) { ui.arrow(a.x, a.y, b.x, b.y, 3, rgb(0xe4572e), 11); ui.text("v", b.x + 8, b.y - 8, 15, rgb(0xe4572e), 1); } }
    void tour(float t) override { cam.yaw = 35 - t * 3; slow = t > 5.5f && t < 9.5f; }
};
int main(int argc, char** argv) { TwoPlanes a; return a.run(argc, argv, "Task 4 (b) - Ball rolling down two planes"); }

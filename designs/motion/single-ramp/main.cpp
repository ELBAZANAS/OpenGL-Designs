// Task 4 (a) - Ball rolling down one inclined plane without slipping.
#include "anim_app.h"

struct OnePlane : AnimApp {
    float angle = 24, r = .55f, length = 9, s = 0, v = 0, wait = 0; glm::quat q{ 1, 0, 0, 0 }; bool arrows = true, marks = true; std::vector<float> stamps; float clock = 0;
    void setup() override {
        figure = "FIGURE 4.44 (a)"; heading = "Ball rolling down one plane";
        about = "A solid ball starts from rest. Gravity pulls it along the slope and friction makes it roll instead of slide.";
        param("Slope", &angle, 5, 45, "%.0f\xC2\xB0", true); param("Ball radius", &r, .3f, .9f, "%.2f m");
        toggle("A  Arrows", GLFW_KEY_A, &arrows); toggle("T  Time marks", GLFW_KEY_T, &marks);
        cam.yaw = 40; cam.pitch = 22; cam.dist = 16; cam.target = { 0, 1.6f, 0 }; st.radius = 9;
    }
    void restart() override { s = v = wait = clock = 0; q = { 1, 0, 0, 0 }; stamps = { 0 }; }
    vec3 dir() const { float a = glm::radians(angle); return { std::cos(a), -std::sin(a), 0 }; }
    vec3 nor() const { float a = glm::radians(angle); return { std::sin(a), std::cos(a), 0 }; }
    vec3 top() const { return -dir() * (length / 2) + vec3(0, length / 2 * std::sin(glm::radians(angle)) + .35f, 0); }
    void step(float dt) override {
        float run = length - 1.2f;
        if (s >= run) { wait += dt; if (wait > 1) restart(); return; }
        float a = 5.f / 7 * 9.81f * std::sin(glm::radians(angle));      // solid sphere: I = 2/5 m r^2
        float ds = v * dt + .5f * a * dt * dt; v += a * dt; s += ds; clock += dt;
        if (clock >= .25f) { clock -= .25f; stamps.push_back(s); }
        q = roll(q, dir(), nor(), ds, r);
    }
    vec3 at(float d) const { return top() + dir() * (.6f + d) + nor() * r; }
    void scene() override {
        mat4 R = glm::translate(mat4(1), top() + dir() * (length / 2)) * glm::rotate(mat4(1), -glm::radians(angle), vec3(0, 0, 1));
        boxAt({ 0, -.1f, 0 }, { length / 2, .1f, 2 }, plate, R);
        boxAt({ 0, .03f, 2 }, { length / 2, .05f, .05f }, dark, R); boxAt({ 0, .03f, -2 }, { length / 2, .05f, .05f }, dark, R);
        float h = top().y - .2f; if (h > .5f) for (float z : { -1.6f, 1.6f }) boxAt({ top().x + .35f, h / 2 - .12f, z }, { .09f, h / 2 - .12f, .09f }, dark);
        ballAt(at(s), r, q, teal);
        if (marks) for (float d : stamps) { Material m{ lin(0xe4572e), .4f }; st.add(ball, glm::translate(mat4(1), top() + dir() * (.6f + d) + nor() * .02f + vec3(0, 0, 1.2f)) * glm::scale(mat4(1), vec3(.07f)), m); }
        live = { fmtv("a = 5/7 g sin \xCE\xB8 = %.2f m/s\xC2\xB2", 5.f / 7 * 9.81f * std::sin(glm::radians(angle))), fmtv("v = a t       = %.2f m/s", v), fmtv("\xCF\x89 = v / r     = %.2f rad/s", v / r), fmtv("s = a t\xC2\xB2 / 2  = %.2f m", s) };
    }
    void labels() override {
        if (!arrows) return;
        vec3 p = at(s); vec2 a, b;
        auto arr = [&](vec3 e, uint32_t c, const char* n) { if (screen(p, a) && screen(p + e, b) && glm::length(a - b) > 8) { ui.arrow(a.x, a.y, b.x, b.y, 3, rgb(c), 11); ui.text(n, b.x + 8, b.y - 8, 15, rgb(c), 1); } };
        arr(dir() * (.25f + v * .35f), 0xe4572e, "v"); arr(vec3(0, -1.5f, 0), 0x3f3d9e, "mg");
    }
    void tour(float t) override { cam.yaw = 40 - t * 3.5f; slow = t > 6 && t < 10; angle = t < 10 ? 24.f : 34.f; static bool d = false; if (t >= 10 && !d) { d = true; restart(); } }
};
int main(int argc, char** argv) { OnePlane a; return a.run(argc, argv, "Task 4 (a) - Ball rolling down one plane"); }

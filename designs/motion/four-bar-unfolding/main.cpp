// Task 4 (e) - Four hinged segments that open from a square into a straight line.
#include "anim_app.h"

struct Segments : AnimApp {
    const float L = 1.5f, R = .10f, Y0 = 1;   // Y0 keeps the half-open chain above the floor
    float u = 0, dir = 1, hold = 0, speed = 1; bool stages = true, arcs = true, manual = false; Mesh rod;
    void setup() override {
        figure = "FIGURE 4.44 (e)"; heading = "From a square to a line";
        about = "Four equal segments joined by three hinges. Every hinge turns by the same angle, from 90\xC2\xB0 down to 0\xC2\xB0.";
        param("Opening", &u, 0, 1, "%.2f"); param("Speed", &speed, .2f, 3, "%.1fx");
        toggle("G  Stages", GLFW_KEY_G, &stages); toggle("T  Tip path", GLFW_KEY_T, &arcs); toggle("O  Hold opening", GLFW_KEY_O, &manual);
        Builder b; b.lathe({ { 0, 0 }, { R, 0 }, { R, L }, { 0, L } }, 32); rod = b.mesh();
        cam.yaw = 8; cam.pitch = 10; cam.dist = 19; cam.target = { 5, 3, 0 }; st.radius = 12; st.center = { 5, 2, 0 };
    }
    void restart() override { u = 0; dir = 1; hold = .8f; }
    float ease() const { return u * u * (3 - 2 * u); }
    void step(float dt) override {
        if (manual || ui.active) return;
        if (hold > 0) { hold -= dt; return; }
        u += dir * speed * dt / 3; if (u >= 1) { u = 1; dir = -1; hold = 1; } if (u <= 0) { u = 0; dir = 1; hold = 1; }
    }
    // Each segment is drawn in the coordinate frame of the one before it.
    vec3 chain(float alphaDeg, vec3 at, const Material* m, float a = 1) {
        mat4 M = glm::translate(mat4(1), at);
        for (int i = 0; i < 4; i++) {
            if (i) M = M * glm::rotate(mat4(1), -glm::radians(alphaDeg), vec3(0, 0, 1));
            if (m) {
                Material k = *m, j{ lin(0xe4572e), .3f }; k.alpha = j.alpha = a; if (i == 0) j = Material{ lin(0x35464f), .3f }, j.alpha = a;
                st.add(rod, M, k); st.add(ball, M * glm::scale(mat4(1), vec3(i ? .17f : .2f)), j);
            }
            M = M * glm::translate(mat4(1), vec3(0, L, 0));
        }
        if (m) { Material t{ lin(0xf0b429), .3f }; t.alpha = a; st.add(ball, M * glm::scale(mat4(1), vec3(.15f)), t); }
        return vec3(M[3]);
    }
    void scene() override {
        float al = 90 * (1 - ease()); vec3 at(0, Y0, 0);
        chain(al, at, &teal); boxAt({ 0, .08f, 0 }, { .5f, .08f, .5f }, dark); boxAt({ 0, Y0 / 2, 0 }, { .09f, Y0 / 2, .09f }, dark);
        if (stages) { int i = 0; for (float g : { 90.f, 72.f, 38.f, 0.f }) chain(g, { 2.6f + (i == 1 ? 2.3f : i == 2 ? 4.7f : i == 3 ? 9.6f : 0), Y0, -3.2f }, &plate, .5f), i++; }
        vec3 tip = chain(al, at, nullptr);
        live = { fmtv("hinge angle \xCE\xB1 = %.1f\xC2\xB0", al), "M(i+1) = M(i) T(0,L) Rz(\xE2\x88\x92\xCE\xB1)", fmtv("tip = (%.2f, %.2f)", tip.x, tip.y - Y0), fmtv("gap start to tip = %.2f m", glm::length(tip - at)) };
    }
    void overlay() override { if (!arcs) return; std::vector<vec3> p; for (int i = 0; i <= 90; i++) p.push_back(chain((float)(90 - i), { 0, Y0, 0 }, nullptr)); st.lines(p, { .94f, .65f, .1f, .95f }, 2.5f); }
    void tour(float t) override { cam.yaw = 8 + 10 * std::sin(t * .35f); speed = 1.1f; stages = t < 12; }
};
int main(int argc, char** argv) { Segments a; return a.run(argc, argv, "Task 4 (e) - Four segments from a square to a line"); }

// Task 4 (f) - A sun, one planet and two moons built from nested transformations.
#include "anim_app.h"

struct MiniSolar : AnimApp {
    float a = 0, speed = 1, tiltA = 62, tiltB = -38; bool rings = true, axes = false, follow = false; float spin = 0;
    void setup() override {
        figure = "FIGURE 4.44 (f)"; heading = "Sun, planet and two moons";
        about = "The moons live in the planet's coordinate frame, so they travel around the sun with it. Their orbits cross at an angle.";
        param("Speed", &speed, 0, 4, "%.1fx"); param("Moon 1 orbit tilt", &tiltA, -90, 90, "%.0f\xC2\xB0"); param("Moon 2 orbit tilt", &tiltB, -90, 90, "%.0f\xC2\xB0");
        toggle("T  Orbits", GLFW_KEY_T, &rings); toggle("B  Follow planet", GLFW_KEY_B, &follow);
        cam.yaw = 20; cam.pitch = 28; cam.dist = 17; cam.target = { 0, 2.6f, 0 }; st.radius = 10; st.center = { 0, 2, 0 };
    }
    void restart() override { a = spin = 0; }
    void step(float dt) override { a += speed * .55f * dt; spin += speed * dt; }
    mat4 planetFrame() const { return glm::translate(mat4(1), vec3(0, 2.8f, 0)) * glm::rotate(mat4(1), a, vec3(0, 1, 0)) * glm::translate(mat4(1), vec3(5.2f, 0, 0)); }
    mat4 moonFrame(int i, float ang) const { return planetFrame() * glm::rotate(mat4(1), -a, vec3(0, 1, 0)) * glm::rotate(mat4(1), glm::radians(i ? tiltB : tiltA), vec3(i ? 0 : 1, 0, i ? 1 : 0)) * glm::rotate(mat4(1), ang, vec3(0, 1, 0)) * glm::translate(mat4(1), vec3(i ? 1.95f : 1.45f, 0, 0)); }
    float moonAng(int i) const { return i ? -spin * 1.7f : spin * 2.6f; }
    void scene() override {
        vec3 p = vec3(planetFrame()[3]); if (follow) cam.target = p; else cam.target = { 0, 2.6f, 0 };
        Material sun{ lin(0xffb52e), .3f }; sun.emit = 2.1f; st.add(ball, glm::scale(glm::translate(mat4(1), vec3(0, 2.8f, 0)), vec3(1.5f)), sun);
        st.add(ball, planetFrame() * glm::rotate(mat4(1), spin, vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(.8f)), [&] { Material m = teal; m.pattern = 1; return m; }());
        Material m1{ lin(0xe4572e), .35f }, m2{ lin(0x9aa7b1), .5f };
        st.add(ball, moonFrame(0, moonAng(0)) * glm::scale(mat4(1), vec3(.27f)), m1); st.add(ball, moonFrame(1, moonAng(1)) * glm::scale(mat4(1), vec3(.33f)), m2);
        live = { "Planet = Ry(a) T(5.2)", "Moon = Planet Ry(\xE2\x88\x92" "a) R(tilt)", "       Ry(m) T(r)", fmtv("a = %.0f\xC2\xB0", std::fmod(glm::degrees(a), 360.f)) };
    }
    void overlay() override {
        if (!rings) return;
        std::vector<vec3> o; for (int i = 0; i <= 160; i++) { float k = 2 * PI * i / 160; o.push_back({ 5.2f * std::cos(k), 2.8f, 5.2f * std::sin(k) }); } st.lines(o, { .2f, .28f, .33f, .7f }, 2);
        for (int m = 0; m < 2; m++) { std::vector<vec3> p; for (int i = 0; i <= 100; i++) p.push_back(vec3(moonFrame(m, 2 * PI * i / 100)[3])); st.lines(p, m ? vec4(.45f, .5f, .55f, .9f) : vec4(.89f, .34f, .18f, .8f), 2); }
    }
    void tour(float t) override { follow = t > 7.5f && t < 12; cam.dist = follow ? 9.f : 17.f; cam.yaw = 20 + t * 4; speed = 1.4f; }
};
int main(int argc, char** argv) { MiniSolar a; return a.run(argc, argv, "Task 4 (f) - Sun, planet and two moons"); }

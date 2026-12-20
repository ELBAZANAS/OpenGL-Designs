// Task 4 (c) - Ball bouncing on a moving box. Seen from the box the ball only goes
// up and down; seen from the floor the two motions add up to a chain of parabolas.
#include "anim_app.h"

struct Bounce : AnimApp {
    float height = 2.6f, speed = 1.6f, r = .45f, t0 = 0, X = 0; bool follow = false, ghosts = true, path = true; std::vector<vec3> trail; float acc = 0;
    void setup() override {
        figure = "FIGURE 4.44 (c)"; heading = "Ball bouncing on a box";
        about = "The box glides to the left while the ball bounces on it. Switch the view to see the same motion from the box.";
        param("Bounce height", &height, .8f, 4, "%.1f m"); param("Box speed", &speed, 0, 4, "%.1f m/s");
        toggle("B  View from box", GLFW_KEY_B, &follow, [this] { trail.clear(); }); toggle("T  Path", GLFW_KEY_T, &path); toggle("G  Ghost boxes", GLFW_KEY_G, &ghosts);
        cam.yaw = 14; cam.pitch = 15; cam.dist = 15; st.radius = 10;
    }
    void restart() override { t0 = 0; X = 0; trail.clear(); }
    float period() const { return 2 * std::sqrt(2 * height / 9.81f); }
    float y(float t) const { float T = period(); return 4 * height * t / T * (1 - t / T); }          // free fall between two contacts
    void step(float dt) override {
        float T = period(); t0 = std::fmod(t0 + dt, T); X -= speed * dt; acc += dt;
        if (acc > .016f) { acc = 0; trail.push_back({ follow ? 0 : X, y(t0), 0 }); if (trail.size() > 260) trail.erase(trail.begin()); }
    }
    vec3 base(float x) const { return { x, 1.6f + r, 0 }; }
    void scene() override {
        cam.target = cam.sTarget = { X + (follow ? 0 : 1.4f), 2.1f, 0 }; st.center = cam.target;
        boxAt({ X, .8f, 0 }, { .85f, .8f, .85f }, plate);
        boxAt({ X, 1.6f, 0 }, { .87f, .03f, .87f }, dark);
        ballAt(base(X) + vec3(0, y(t0), 0), r, { 1, 0, 0, 0 }, teal, false);
        if (ghosts && !follow && speed > .2f) for (int k = 1; k <= 3; k++) {       // where box and ball were at the last contacts
            float x = X + speed * (t0 + (k - 1) * period()); if (x - X > 9) break; Material g = plate, b = teal; g.alpha = .32f / k + .06f; b.alpha = g.alpha + .1f;
            if (x - X < .05f) continue; boxAt({ x, .8f, 0 }, { .85f, .8f, .85f }, g); st.add(ball, glm::translate(mat4(1), base(x)) * glm::scale(mat4(1), vec3(r)), b);
        }
        float T = period(), vy = 9.81f * (T / 2 - t0);
        live = { fmtv("height  y = %.2f m", y(t0)), fmtv("ball  v_y = %+.2f m/s", vy), fmtv("box   v_x = %+.2f m/s", -speed), fmtv("period  T = 2\xE2\x88\x9A(2h/g) = %.2f s", T) };
    }
    void overlay() override { if (!path) return; std::vector<vec3> p; for (auto& a : trail) p.push_back(a + vec3(follow ? X : 0, 1.6f + r, 0)); st.lines(p, { .89f, .34f, .18f, .95f }, 3); }
    void tour(float t) override { bool f = t > 7.5f && t < 12; if (f != follow) { follow = f; trail.clear(); } cam.yaw = 14 + 8 * std::sin(t * .4f); speed = 1.6f; height = t > 12 ? 1.5f : 2.6f; }
};
int main(int argc, char** argv) { Bounce a; return a.run(argc, argv, "Task 4 (c) - Ball bouncing on a box"); }

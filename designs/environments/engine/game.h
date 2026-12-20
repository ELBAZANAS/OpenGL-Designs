// The walk-around game shared by both classrooms: player, collisions, loose
// objects, time of day, menus, guided tour, recording and the self test.
#pragma once
#include "world.h"
#include <GLFW/glfw3.h>

struct Input { bool f = 0, b = 0, l = 0, r = 0, run = 0, crouch = 0, jump = 0, lmb = 0, rmb = 0; float dx = 0, dy = 0; };

struct Game {
    GLFWwindow* win = nullptr; Renderer R; UI ui; MsaaTarget rt; CaptureArgs cap; Sounds snd;
    int W = 1280, H = 720; float time = 0; const char* title = "Classroom"; const char* subtitle = ""; RGBA accent = rgb(0xff8a2a);
    // Player
    vec3 pos{ 0 }, vel{ 0 }, eyeNow{ 0, 1.6f, 0 }; float yaw = 0, pitch = 0, eyeH = 1.62f, bob = 0, stepD = 0, sens = .11f, fov = 62, zoom = 0, fade = 0;
    float turnT = 0; bool ground = true, seated = false; Seat seat; Input in; std::function<void()> fadeDo;
    // World
    std::vector<Col> cols; std::vector<Act> acts; std::vector<Prop> props; std::vector<Door> doors; std::vector<std::pair<Node*, vec3>> stars; std::vector<ViewP> views;
    Board board; bool hasBoard = false, aimBoard = false; int held = -1, aimAct = -1, pen = 0, starsFound = 0, score = 0; std::vector<vec3> pens; float penR = 5;
    float worldH = 3, hoopR = 0; vec3 bMin{ -50 }, bMax{ 50 }, hoop{ 0, -9, 0 };
    float homeHour = 10, hour = 10, hourTo = 10, cloud = .1f, rainK = 0, blinds = 0, blindsTo = 0; int weather = 0; bool timeRuns = false, lights = true; std::map<int, bool> group; std::map<int, vec3> bulbCol;
    // Interface
    bool menu = true, entered = false, hud = true, map = true, help = true, full = false, quit = false, touring = false, autoQ = true;
    float tourT = 0, toastT = 0, fps = 60, slowT = 0; std::string toastMsg; std::vector<Key> tour; std::vector<std::pair<float, std::function<void()>>> events; size_t evI = 0; double lastX = 0, lastY = 0;

    virtual ~Game() {}
    virtual void build() = 0;                // materials, models, solid boxes and actions
    virtual void tick(float dt) = 0;         // things that only this classroom animates
    virtual void hotkey(int) {}
    virtual std::vector<std::pair<std::string, std::string>> extraKeys() { return {}; }

    // Wall clocks show the hour of the room. The second hand keeps ticking in real time.
    double clockSeconds() const { return std::floor(hour * 60.0 + .001) * 60 + std::fmod(std::floor((double)time), 60.0); }
    // ------------------------------------------------------------ used while building
    void solid(vec3 c, vec3 h, float y = 0) { cols.push_back({ c, h, y }); }
    void act(Node* n, mat4 M, vec3 h, const std::string& s, std::function<void()> f) { acts.push_back({ n, M, h, [s] { return s; }, f }); }
    void actf(Node* n, mat4 M, vec3 h, std::function<std::string()> s, std::function<void()> f) { acts.push_back({ n, M, h, s, f }); }
    void addProp(Node* n, const char* name, vec3 p, float r, bool flat, float bounce, float y = 0) {
        Prop q; q.n = n; q.name = name; q.p = q.home = p; q.r = r; q.flat = flat; q.bounce = bounce; q.q = q.homeQ = glm::angleAxis(glm::radians(y), vec3(0, 1, 0));
        n->X = T(p) * glm::mat4_cast(q.q); props.push_back(q);
    }
    void addSeat(vec3 eye, float y, vec3 out, vec3 boxC, vec3 boxH, float boxYaw = 0) {
        Seat s{ eye, y, out }; act(nullptr, T(boxC) * RY(boxYaw), boxH, "Sit down", [this, s] { seat = s; seated = true; turnT = .8f; vel = vec3(0); snd.play("step"); });
    }
    // The door model extends along its local +x from the hinge. yaw0 is its closed direction.
    void addDoor(Node* n, vec3 hinge, float yaw0, vec3 half, float open) {
        Door d; d.n = n; d.base = T(hinge) * RY(yaw0); d.hinge = hinge; d.half = half; d.yaw0 = yaw0; d.open = open; d.col = (int)cols.size();
        n->X = d.base; cols.push_back({ hinge, half, yaw0 }); doors.push_back(d); size_t k = doors.size() - 1;
        actf(n, T({ half.x, half.y, 0 }), half + vec3(0, 0, .06f), [this, k] { return doors[k].want == 0 ? "Open the door" : "Close the door"; },
             [this, k] { doors[k].want = doors[k].want == 0 ? 1.f : 0.f; snd.play("door"); });
    }
    void addStar(int mat, vec3 p) {
        Model m; Pen q{ &m }; q.mat = mat; Builder& b = q.b(); std::vector<vec2> s;
        for (int i = 0; i < 10; i++) { float a = PI / 2 + i * PI / 5, r = i % 2 ? .034f : .075f; s.push_back({ r * std::cos(a), r * std::sin(a) }); }
        for (float side : { -1.f, 1.f }) for (int i = 0; i < 10; i++) {
            vec3 A(s[i], 0), C(s[(i + 1) % 10], 0), O(0, 0, side * .022f), n = glm::normalize(glm::cross(C - A, O - A)); if (n.z * side < 0) n = -n;
            uint32_t k = (uint32_t)b.v.size(); for (vec3 v : { A, C, O }) b.v.push_back({ v, n, { 0, 0 } }); for (uint32_t t : { 0, 1, 2 }) b.i.push_back(k + t);
        }
        Node* n = R.addNode(m, T(p)); n->cast = false; stars.push_back({ n, p });
        act(n, mat4(1), vec3(.11f), "Take the star", [this, n] {
            n->show = false; starsFound++; snd.play("star");
            toast(starsFound == (int)stars.size() ? "You found every star. Well done!" : "Star " + std::to_string(starsFound) + " of " + std::to_string(stars.size()));
        });
    }
    void toast(const std::string& s) { toastMsg = s; toastT = 2.4f; }
    void setLights(bool v) { lights = v; for (auto& g : group) g.second = v; snd.play("click"); }
    void goTo(const ViewP& v) {
        fadeDo = [this, v] { pos = v.feet; yaw = v.yaw; pitch = v.pitch; seated = false; vel = vec3(0); };
        fade = .5f;
    }

    // ------------------------------------------------------------ sky and sunlight for an hour of the day
    static Sky skyAt(float h, float cl) {
        Sky s; float el = std::sin((h - 6) / 14 * PI) * 43;
        if (h < 6 || h > 20) el = -12 * std::min(1.f, std::min(std::fabs(h - 6), std::min(std::fabs(h - 20), std::fabs(h + 4))) * .8f);
        float az = glm::radians((h - 13) / 7 * 78), e = glm::radians(std::max(el, 1.5f)), k = ss(-1, 9, el), hi = ss(3, 26, el), d = ss(-7, 12, el), dusk = std::exp(-std::pow((el - 3) / 8, 2.f));
        s.sunDir = glm::normalize(vec3(std::cos(e) * std::cos(az), std::sin(e), std::cos(e) * std::sin(az)));
        s.sunCol = glm::mix(vec3(1, .40f, .13f), vec3(1, .93f, .83f), hi) * (9.f + 8 * hi) * k;
        s.top = glm::mix(vec3(.010f, .018f, .05f), vec3(.30f, .66f, 1.45f), d) * (1 - .35f * dusk);
        s.low = glm::mix(vec3(.022f, .032f, .07f), vec3(1.15f, 1.48f, 1.88f), d); s.low = glm::mix(s.low, vec3(2.0f, .92f, .48f) * (.25f + .75f * d), dusk * .85f);
        s.night = 1 - ss(-9, 0, el);
        if (el < -3) { s.sunDir = glm::normalize(vec3(.80f, .52f, -.30f)); s.sunCol = vec3(.30f, .42f, .72f) * ss(-3, -9, el) * .55f; }      // moonlight
        s.cloud = cl; s.sunCol *= std::pow(1 - cl, 1.6f); vec3 grey(glm::dot(s.low, vec3(.33f)));
        s.low = glm::mix(s.low, grey * vec3(.80f, .86f, .92f) * .62f, cl * .9f); s.top = glm::mix(s.top, grey * vec3(.62f, .70f, .80f) * .62f, cl * .9f);
        return s;
    }
    void updateSky(float dt, bool force = false) {
        static const float CL[3] = { .10f, .72f, .92f };
        if (timeRuns) hourTo += dt * .25f;
        float gap = hourTo - hour, stepH = std::min(std::fabs(gap), dt * std::max(1.2f, std::fabs(gap) * 1.5f));
        hour += std::copysign(stepH, gap); if (hour >= 24) { hour -= 24; hourTo -= 24; }
        float oldCloud = cloud, oldBlinds = blinds;
        cloud = approach(cloud, CL[weather], dt * .35f); R.rainK = rainK = approach(rainK, weather == 2 ? 1.f : 0.f, dt * .5f); R.sky = skyAt(hour, cloud);
        bool lamp = false;
        for (auto& l : R.lamps) { float t = !group.count(l.group) || group[l.group] ? 1.f : 0.f; if (l.on != t) { l.on = approach(l.on, t, dt * 5); lamp = true; } if (l.bulb >= 0 && bulbCol.count(l.bulb)) R.mats[l.bulb].emit = bulbCol[l.bulb] * (.02f + .98f * l.on); }
        blinds = approach(blinds, blindsTo, dt * .6f); R.skyOpen = 1 - .85f * blinds;
        if (lamp || force || cloud != oldCloud || blinds != oldBlinds || std::fabs(gap) > 1e-4f) R.relight(2);
    }

    // ------------------------------------------------------------ walking
    static vec2 toLocal(const Col& c, vec3 p) { float y = glm::radians(c.yaw), dx = p.x - c.c.x, dz = p.z - c.c.z; return { dx * std::cos(y) - dz * std::sin(y), dx * std::sin(y) + dz * std::cos(y) }; }
    static vec3 toWorld(const Col& c, vec2 l) { float y = glm::radians(c.yaw); return { l.x * std::cos(y) + l.y * std::sin(y), 0, -l.x * std::sin(y) + l.y * std::cos(y) }; }
    void resolve(float radius, float feet, float head) {                          // push the player's circle out of every box
        for (int it = 0; it < 4; it++) for (auto& c : cols) {
            if (!c.on || c.c.y + c.h.y <= feet + .34f || c.c.y - c.h.y >= head) continue;
            vec2 l = toLocal(c, pos), q(std::clamp(l.x, -c.h.x, c.h.x), std::clamp(l.y, -c.h.z, c.h.z)), d = l - q, push; float L = glm::length(d);
            if (L >= radius) continue;
            if (L > 1e-5f) push = d / L * (radius - L);
            else { float px = c.h.x - std::fabs(l.x), pz = c.h.z - std::fabs(l.y); push = px < pz ? vec2(std::copysign(px + radius, l.x), 0) : vec2(0, std::copysign(pz + radius, l.y)); }
            pos += toWorld(c, push);
        }
    }
    // Height of whatever is under the feet. Low things can be stepped on.
    float floorAt(vec3 p, float feet) const {
        float g = 0;
        for (auto& c : cols) { float top = c.c.y + c.h.y; if (!c.on || top > feet + .34f || top <= g) continue; vec2 l = toLocal(c, p); if (std::fabs(l.x) < c.h.x + .12f && std::fabs(l.y) < c.h.z + .12f) g = top; }
        return g;
    }
    void move(float dt) {
        yaw += in.dx * sens; pitch = std::clamp(pitch - in.dy * sens, -86.f, 86.f); bool walk = in.f || in.b || in.l || in.r;
        if (seated) {
            if (walk || in.jump) { seated = false; pos = seat.out; vel = vec3(0); }
            if (turnT > 0) { turnT -= dt; yaw += std::remainder(seat.yaw - yaw, 360.f) * (1 - std::exp(-dt * 7)); pitch += (-4 - pitch) * (1 - std::exp(-dt * 7)); }   // turn to face the desk
            eyeNow += (seat.eye - eyeNow) * (1 - std::exp(-dt * 7)); return;
        }
        float a = glm::radians(yaw); vec3 F(std::sin(a), 0, -std::cos(a)), S(std::cos(a), 0, std::sin(a)), w = F * float(in.f - in.b) + S * float(in.r - in.l); if (glm::length(w) > 0) w = glm::normalize(w);
        bool low = in.crouch;
        if (!low && eyeH < 1.4f) for (auto& c : cols) if (c.on && c.c.y - c.h.y > pos.y + .9f && c.c.y - c.h.y < pos.y + 1.75f) { vec2 l = toLocal(c, pos); if (std::fabs(l.x) < c.h.x + .24f && std::fabs(l.y) < c.h.z + .24f) low = true; }   // no room to stand up
        float speed = low ? 1.2f : in.run ? 4.6f : 2.5f, k = 1 - std::exp(-dt * (ground ? 12.f : 3.f)); vel.x += (w.x * speed - vel.x) * k; vel.z += (w.z * speed - vel.z) * k;
        if (in.jump && ground) { vel.y = 3.9f; ground = false; }
        float head = low ? 1.05f : 1.75f; vec3 from = pos; int n = std::max(1, (int)std::ceil(glm::length(vec2(vel.x, vel.z)) * dt / .05f));
        for (int i = 0; i < n; i++) { pos.x += vel.x * dt / n; pos.z += vel.z * dt / n; resolve(.24f, pos.y, pos.y + head); }
        float g = floorAt(pos, pos.y); vel.y -= 11 * dt; pos.y += vel.y * dt;
        if (pos.y + head > worldH) { pos.y = worldH - head; vel.y = std::min(vel.y, 0.f); }
        if (pos.y <= g) { if (!ground && vel.y < -2) snd.play("step"); pos.y = g; vel.y = 0; ground = true; }
        else if (pos.y > g + .06f) ground = false;
        else if (vel.y < 0) { pos.y = g; ground = true; vel.y = 0; }
        pos = glm::clamp(pos, bMin, bMax); float moved = glm::length(vec2(pos.x - from.x, pos.z - from.z));
        if (ground) { stepD += moved; bob += moved; if (stepD > (in.run ? 1.15f : .78f)) { stepD = 0; snd.play("step"); } }
        eyeH += ((low ? .92f : 1.62f) - eyeH) * (1 - std::exp(-dt * 10));
        vec3 e = pos + vec3(0, eyeH + std::sin(bob * 7.5f) * .016f, 0); eyeNow.x = e.x; eyeNow.z = e.z; eyeNow.y += (e.y - eyeNow.y) * (1 - std::exp(-dt * 16));
        for (size_t i = 0; i < props.size(); i++) {                               // walking into a ball kicks it
            Prop& p = props[i]; if ((int)i == held || p.flat || p.p.y - p.r > pos.y + .5f) continue;
            vec2 d(p.p.x - pos.x, p.p.z - pos.z); float L = glm::length(d); if (L >= .24f + p.r || L < 1e-4f) continue;
            d /= L; float s = std::max(1.f, glm::length(vec2(vel.x, vel.z)) * 1.5f); p.v += vec3(d.x * s, s * .24f, d.y * s); p.rest = false; p.p.x = pos.x + d.x * (.24f + p.r); p.p.z = pos.z + d.y * (.24f + p.r);
        }
    }

    // ------------------------------------------------------------ loose objects
    void physics(float dt) {
        Cam c = camera(); vec3 d = c.dir();
        if (held >= 0) {
            Prop& p = props[held]; vec3 right = glm::normalize(glm::cross(d, vec3(0, 1, 0))), t = c.p + d * (.62f + p.r) + right * .20f - vec3(0, .20f, 0); p.v = vec3(0); p.p += (t - p.p) * (1 - std::exp(-dt * 18));
            p.q = glm::slerp(p.q, glm::angleAxis(glm::radians(-c.yaw), vec3(0, 1, 0)) * (p.flat ? glm::angleAxis(glm::radians(50.f), vec3(1, 0, 0)) : quat(1, 0, 0, 0)), 1 - std::exp(-dt * 10));
        }
        for (size_t i = 0; i < props.size(); i++) {
            Prop& p = props[i];
            if ((int)i != held && !p.rest) {
                const int N = 4; float h = dt / N, before = p.p.y; bool touch = false;
                auto hit = [&](vec3 n, float depth) {
                    p.p += n * depth; float vn = glm::dot(p.v, n); touch = true;
                    if (vn < 0) { vec3 vt = p.v - n * vn; if (vn < -1.1f) snd.play(p.flat ? "click" : "bounce"); p.v = vt * (p.flat ? .90f : .997f) - n * vn * (vn < -.5f ? p.bounce : 0.f); }
                    if (!p.flat) p.w = glm::cross(n, p.v) / p.r;
                };
                for (int s = 0; s < N; s++) {
                    p.v.y -= 9.8f * h; p.p += p.v * h;
                    if (p.p.y < p.r) hit({ 0, 1, 0 }, p.r - p.p.y);
                    if (p.p.y > worldH - p.r) hit({ 0, -1, 0 }, p.p.y - worldH + p.r);
                    for (auto& b : cols) {
                        if (!b.on) continue;
                        vec2 l = toLocal(b, p.p); vec3 L(l.x, p.p.y - b.c.y, l.y), q = glm::clamp(L, -b.h, b.h), e = L - q, n; float m = glm::length(e), depth; if (m >= p.r) continue;
                        if (m > 1e-5f) { n = e / m; depth = p.r - m; }
                        else { vec3 a = b.h - glm::abs(L); int k = a.y <= a.x && a.y <= a.z ? 1 : a.x < a.z ? 0 : 2; n = vec3(0); n[k] = L[k] < 0 ? -1.f : 1.f; depth = a[k] + p.r; }
                        vec3 wn = toWorld(b, { n.x, n.z }); hit(vec3(wn.x, n.y, wn.z), depth);
                    }
                }
                if (hoopR > 0 && before > hoop.y && p.p.y <= hoop.y && glm::length(vec2(p.p.x - hoop.x, p.p.z - hoop.z)) < hoopR) { score++; toast("Score! " + std::to_string(score)); snd.play("star"); }
                if (p.flat && touch) { p.w *= std::exp(-dt * 14); vec3 f = p.q * vec3(1, 0, 0); p.q = glm::slerp(p.q, glm::angleAxis(std::atan2(-f.z, f.x), vec3(0, 1, 0)), 1 - std::exp(-dt * 14)); }
                else if (touch) p.v *= std::exp(-dt * .55f);
                float wl = glm::length(p.w); if (wl > .01f) p.q = glm::normalize(glm::angleAxis(wl * dt, p.w / wl) * p.q);
                if (touch && glm::length(p.v) < .06f && (!p.flat || std::fabs((p.q * vec3(0, 1, 0)).y) > .999f)) { p.v = p.w = vec3(0); p.rest = true; }
                p.p = glm::clamp(p.p, bMin + vec3(0, p.r, 0), bMax + vec3(0, 1, 0));
            }
            mat4 X = T(p.p) * glm::mat4_cast(p.q); if (memcmp(&X, &p.n->X, 64)) p.n->X = X;
        }
    }
    void pickUp(int i) { held = i; props[i].rest = false; snd.play("page"); }
    void drop(float speed) { if (held < 0) return; Prop& p = props[held]; vec3 d = camera().dir(); p.v = d * speed + vec3(vel.x, speed * .22f, vel.z); p.w = vec3(d.z, 1, -d.x) * speed; p.rest = false; held = -1; }

    // ------------------------------------------------------------ looking at things
    Cam camera() const { Cam c; c.p = eyeNow; c.yaw = yaw; c.pitch = pitch; c.fov = fov * (1 - .62f * ease(zoom)); return c; }
    void aim() {
        aimAct = -1; aimBoard = false; for (auto& a : acts) if (a.n) a.n->hover = 0;
        for (auto& p : props) p.n->hover = 0;
        if (menu || touring) return;
        Cam c = camera(); vec3 d = c.dir(); float best = 1e9f; int prop = -1;
        for (size_t i = 0; i < acts.size(); i++) {
            const Act& a = acts[i]; if (a.n && !a.n->show) continue;
            mat4 I = glm::inverse(a.n ? a.n->X * a.M : a.M); vec3 o(I * vec4(c.p, 1)), q(I * vec4(d, 0)), t0 = (-a.h - o) / q, t1 = (a.h - o) / q, lo = glm::min(t0, t1), hi = glm::max(t0, t1);
            float n = std::max(lo.x, std::max(lo.y, lo.z)), f = std::min(hi.x, std::min(hi.y, hi.z)); if (n > f || f < 0) continue;
            n = std::max(n, 0.f); if (n < a.reach && n < best) { best = n; aimAct = (int)i; }
        }
        if (held < 0) for (size_t i = 0; i < props.size(); i++) {
            Prop& p = props[i]; vec3 o = c.p - p.p; float r = std::max(p.r * (p.flat ? 3.2f : 1.15f), .07f), b = glm::dot(o, d), q = b * b - glm::dot(o, o) + r * r;
            if (q < 0) continue; float t = -b - std::sqrt(q); if (t > 0 && t < 2.5f && t - .12f < best) { best = t - .12f; prop = (int)i; }
        }
        if (prop >= 0) { aimAct = 100000 + prop; props[prop].n->hover = 1; } else if (aimAct >= 0 && acts[aimAct].n) acts[aimAct].n->hover = 1;
        vec2 uv; float t; board.drawing = board.drawing && (in.lmb || in.rmb);
        if (hasBoard && held < 0 && board.hit(c.p, d, uv, t) && t < 3.2f && t < best) { aimBoard = true; aimAct = -1; if (in.lmb || in.rmb) board.stroke(uv, in.rmb ? 40.f : penR, pens[pen], in.rmb); } else board.drawing = false;
    }
    std::string prompt() { return aimAct >= 100000 ? "Pick up " + props[aimAct - 100000].name : aimAct >= 0 ? acts[aimAct].label() : ""; }
    void use() {
        if (held >= 0) drop(.6f); else if (aimAct >= 100000) pickUp(aimAct - 100000); else if (aimAct >= 0) acts[aimAct].use(); else if (seated) { seated = false; pos = seat.out; }
    }

    // ------------------------------------------------------------ one simulation step
    void update(float dt) {
        time += dt; toastT -= dt;
        if (fade > 0) { float f = fade; fade -= dt; if (f > .25f && fade <= .25f && fadeDo) { fadeDo(); fadeDo = nullptr; eyeNow = pos + vec3(0, eyeH, 0); } }
        if (!menu && !touring) move(dt);
        zoom = approach(zoom, !menu && !touring && in.rmb && !aimBoard && held < 0 ? 1.f : 0.f, dt * 5);
        for (auto& d : doors) {
            bool still = d.ang == d.want; d.ang = approach(d.ang, d.want, dt * 1.4f); float a = d.open * ease(d.ang); d.n->X = d.base * RY(a);
            Col& c = cols[d.col]; c.yaw = d.yaw0 + a; vec3 m = toWorld(c, { d.half.x, 0 }); c.c = d.hinge + vec3(m.x, d.half.y, m.z); c.on = still;      // a moving door never traps the player
        }
        physics(dt); aim(); if (hasBoard) board.update(dt);
        for (size_t i = 0; i < stars.size(); i++) if (stars[i].first->show) stars[i].first->X = T(stars[i].second + vec3(0, std::sin(time * 2 + i) * .02f, 0)) * RY(time * 90 + i * 40.f);
        updateSky(dt); tick(dt);
    }

    // ------------------------------------------------------------ interface
    std::string clock() const { char b[16]; int m = int(hour * 60 + .5f) % 1440; snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60); return b; }
    void drawHud() {
        RGBA ink = rgb(0xffffff), dim = rgb(0xffffff, .74f), dark = rgb(0x0c1016, .64f); static const char* WN[3] = { "Clear", "Cloudy", "Rain" };
        ui.box(16, 14, ui.textW(title, 18, 1) + 36, 56, dark, 10); ui.text(title, 32, 18, 18, ink, 1); ui.text(clock() + "   " + WN[weather], 32, 43, 14, dim);
        if (!stars.empty()) { std::string s = "Stars " + std::to_string(starsFound) + "/" + std::to_string(stars.size()) + (hoopR > 0 ? "    Score " + std::to_string(score) : ""); float w = ui.textW(s, 14, 1) + 28; ui.box(W - 16 - w, 14, w, 30, dark, 8); ui.text(s, W - 30.f, 19, 14, ink, 1, 2); }
        if (map) {                                                                // plan of the room drawn from the solid boxes
            float mw = 150, k = mw / (R.roomMax.x - R.roomMin.x + .4f), mh = k * (R.roomMax.z - R.roomMin.z + .4f), X = W - 16 - mw, Y = 54; ui.box(X, Y, mw, mh, dark, 8);
            auto P2 = [&](vec3 p) { return vec2(X + (p.x - R.roomMin.x + .2f) * k, Y + (p.z - R.roomMin.z + .2f) * k); };
            for (auto& c : cols) {
                if (!c.on || c.h.y < .08f || c.c.y - c.h.y > 1.3f || c.c.x - c.h.x < R.roomMin.x - .3f || c.c.x + c.h.x > R.roomMax.x + .3f || c.c.z - c.h.z < R.roomMin.z - .3f || c.c.z + c.h.z > R.roomMax.z + .3f) continue;
                float y = glm::radians(c.yaw), L = std::fabs(c.h.x - c.h.z), t = std::min(c.h.x, c.h.z); vec3 a = c.h.x > c.h.z ? vec3(std::cos(y), 0, -std::sin(y)) : vec3(std::sin(y), 0, std::cos(y)); vec2 p = P2(c.c - a * L), q = P2(c.c + a * L);
                if (glm::length(q - p) < .5f) q.x += .5f; ui.line(p.x, p.y, q.x, q.y, std::max(1.5f, 2 * t * k), rgb(0xffffff, .26f));
            }
            vec2 p = P2(touring ? R.cam.p : pos); float a = glm::radians(touring ? R.cam.yaw : yaw);
            for (float o : { -.45f, .45f }) ui.line(p.x, p.y, p.x + 17 * std::sin(a + o), p.y - 17 * std::cos(a + o), 1.5f, RGBA{ accent.r, accent.g, accent.b, .8f });
            ui.circle(p.x, p.y, 4.5f, accent);
        }
        if (!touring) {
            float cx = W / 2.f, cy = H / 2.f;
            if (aimBoard) { vec3 c = pens[pen]; ui.circle(cx, cy, in.rmb ? 14.f : 6.f, in.rmb ? rgb(0xffffff, .35f) : RGBA{ c.x, c.y, c.z, 1 }); ui.ring(cx, cy, in.rmb ? 15.f : 7.5f, rgb(0x000000, .6f), 1.5f); }
            else { ui.circle(cx, cy, 3.2f, rgb(0x000000, .35f)); ui.circle(cx, cy, 2.1f, aimAct >= 0 ? accent : rgb(0xffffff, .92f)); }
            std::string p = held >= 0 ? "Left click  Throw      E  Put down" : aimBoard ? "Left  Write     Right  Erase     Wheel  Colour     X  Clear     N  Next lesson" : prompt();
            if (!p.empty()) {
                bool e = held < 0 && !aimBoard; float w = ui.textW(p, 15, 1) + (e ? 64 : 32), x = cx - w / 2, y = cy + 46; ui.box(x, y, w, 34, rgb(0x0c1016, .78f), 9);
                if (e) { ui.box(x + 8, y + 6, 24, 22, accent, 5); ui.text("E", x + 20, y + 7, 14, rgb(0x14181e), 1, 1); } ui.text(p, x + (e ? 44 : 16), y + 7, 15, ink, 1);
            }
            if (help) { std::string h = seated ? "Press any movement key to stand up" : "WASD  Walk     Mouse  Look     Shift  Run     E  Use     T  Time     L  Lights     G  Tour     Esc  Menu and all keys"; float w = ui.textW(h, 14) + 32; ui.box(cx - w / 2, H - 46.f, w, 30, dark, 8); ui.text(h, cx, H - 41.f, 14, dim, 0, 1); }
        }
        if (toastT > 0) { float a = std::min(1.f, toastT * 2), w = ui.textW(toastMsg, 18, 1) + 40; ui.box(W / 2.f - w / 2, 26, w, 42, rgb(0x0c1016, .78f * a), 10); ui.text(toastMsg, W / 2.f, 35, 18, rgb(0xffffff, a), 1, 1); }
    }
    void drawMenu() {
        RGBA ink = rgb(0xffffff), dim = rgb(0xffffff, .70f), base = rgb(0xffffff, .13f), track = rgb(0xffffff, .20f); ui.box(0, 0, (float)W, (float)H, rgb(0x080b10, .42f));
        std::vector<std::pair<std::string, std::string>> k = { { "W A S D", "Walk" }, { "Mouse", "Look around" }, { "Shift / Ctrl", "Run / crouch" }, { "Space", "Jump" }, { "E", "Use, sit, pick up" }, { "Left click", "Write on the board, throw" }, { "Right click", "Erase, or zoom in" }, { "N / X", "Next lesson / clear board" }, { "L / B", "Lights / blinds" }, { "T / Y", "Time of day / weather" }, { "1 - 6", "Camera positions" }, { "G", "Guided tour" }, { "M / H", "Map / hide the interface" }, { "P / F", "Screenshot / full screen" }, { "K / R", "Sound / reset the room" } };
        for (auto& e : extraKeys()) k.push_back(e);
        float w = 860, h = 566, x = (W - w) / 2, y = std::max(8.f, (H - h) / 2); ui.shadow(x, y + 6, w, h, 18, 26, .45f); ui.box(x, y, w, h, rgb(0x10151d, .94f), 18); ui.text(title, x + 40, y + 26, 32, ink, 1); ui.text(subtitle, x + 41, y + 69, 15, dim);
        float yy = y + 114, row = std::min(24.f, 420.f / k.size()); for (auto& e : k) { ui.text(e.first, x + 41, yy, 14, accent, 1); ui.text(e.second, x + 160, yy, 14, ink); yy += row; }
        float sx = x + 470, sw = 336, sy = y + 112; char b[48];
        auto sl = [&](const char* n, const std::string& v, float& val, float lo, float hi) { ui.text(n, sx, sy, 14, ink); ui.text(v, sx + sw, sy, 14, accent, 1, 2); bool c = ui.slider(sx + 8, sy + 30, sw - 16, val, lo, hi, track, accent); sy += 50; return c; };
        float hh = hour; if (sl("Time of day", clock(), hh, 0, 23.9f)) { hourTo = hour = hh; R.relight(3); }
        snprintf(b, sizeof b, "%.0f%%", sens / .11f * 100); sl("Mouse speed", b, sens, .03f, .3f); snprintf(b, sizeof b, "%.0f\xC2\xB0", fov); sl("Field of view", b, fov, 45, 95); snprintf(b, sizeof b, "%.0f%%", R.ev * 100); sl("Brightness", b, R.ev, .5f, 1.8f);
        static const char* Q[3] = { "Fast", "Balanced", "Best" }; ui.text("Picture quality", sx, sy, 14, ink); for (int i = 0; i < 3; i++) if (ui.button(Q[i], sx + i * 114, sy + 24, 108, 30, R.quality == i, base, accent, ink)) { R.quality = i; autoQ = false; } sy += 66;
        static const char* WN[3] = { "Clear", "Cloudy", "Rain" }; ui.text("Weather", sx, sy, 14, ink); for (int i = 0; i < 3; i++) if (ui.button(WN[i], sx + i * 114, sy + 24, 108, 30, weather == i, base, accent, ink)) weather = i; sy += 66;
        if (ui.button(timeRuns ? "Clock is running" : "Let time run", sx, sy, 165, 32, timeRuns, base, accent, ink)) timeRuns = !timeRuns;
        if (ui.button(lights ? "Lights on" : "Lights off", sx + 171, sy, 165, 32, lights, base, accent, ink)) setLights(!lights);
        if (ui.button(entered ? "Continue" : "Enter the classroom", sx, y + h - 64, 220, 40, true, base, accent, ink)) setMenu(false);
        if (ui.button("Quit", sx + 228, y + h - 64, 108, 40, false, base, accent, ink)) quit = true;
        snprintf(b, sizeof b, "%.0f frames per second", fps); ui.text(b, x + w - 54, y + 36, 13, dim, 0, 2);
    }
    void draw(float dt) {
        Cam c = camera(); if (touring) c = tourCam(tourT); else if (menu && !entered) c = tourCam(std::fmod(time * .4f, std::max(1.f, tour.back().t)));
        rt.resize(W, H, 1); R.render(rt, c, dt); ui.begin(W, H);
        if (fade > 0) ui.box(0, 0, (float)W, (float)H, rgb(0x000000, std::clamp((1 - std::fabs(fade - .25f) / .25f) * 1.6f, 0.f, 1.f)));
        if (menu) drawMenu(); else if (hud) drawHud();
        ui.end(); rt.resolve();
    }

    // ------------------------------------------------------------ guided tour: a smooth path through the key points
    Cam tourCam(float t) const {
        Cam c; if (tour.empty()) return c; int n = (int)tour.size(), i = 0; while (i + 2 < n && tour[i + 1].t < t) i++;
        const Key &a = tour[std::max(i - 1, 0)], &b = tour[i], &d = tour[std::min(i + 1, n - 1)], &e = tour[std::min(i + 2, n - 1)]; float h = std::max(d.t - b.t, .01f), u = std::clamp((t - b.t) / h, 0.f, 1.f);
        auto mix = [&](vec3 pa, vec3 pb, vec3 pd, vec3 pe) {
            vec3 m0 = ((pd - pb) / h + (pb - pa) / std::max(b.t - a.t, .01f)) * .5f, m1 = ((pe - pd) / std::max(e.t - d.t, .01f) + (pd - pb) / h) * .5f; if (i == 0) m0 = vec3(0); if (i + 2 >= n) m1 = vec3(0);
            float u2 = u * u, u3 = u2 * u; return pb * (2 * u3 - 3 * u2 + 1) + m0 * h * (u3 - 2 * u2 + u) + pd * (-2 * u3 + 3 * u2) + m1 * h * (u3 - u2);
        };
        c.p = mix(a.p, b.p, d.p, e.p); vec3 l = glm::normalize(mix(a.look, b.look, d.look, e.look) - c.p); c.yaw = glm::degrees(std::atan2(l.x, -l.z)); c.pitch = glm::degrees(std::asin(l.y)); c.fov = b.fov + (d.fov - b.fov) * ease(u); return c;
    }
    void startTour() { touring = true; tourT = 0; evI = 0; seated = false; resetRoom(); }
    void stepTour(float dt) {
        if (!touring) return; tourT += dt; while (evI < events.size() && events[evI].first <= tourT) events[evI++].second();
        if (tourT > tour.back().t && !cap.active()) { touring = false; resetRoom(); }
    }
    virtual void resetRoom() {
        for (auto& p : props) { p.p = p.home; p.q = p.homeQ; p.v = p.w = vec3(0); p.rest = true; } held = -1; for (auto& d : doors) d.want = 0;
        hourTo = homeHour; if (hour > homeHour + .5f) hour = homeHour; weather = 0; blindsTo = 0; for (auto& g : group) g.second = true; lights = true; timeRuns = false;
    }

    // ------------------------------------------------------------ window, keys, main loop
    void setMenu(bool m) { menu = m; if (!m) { entered = true; touring = false; } in = Input(); glfwSetInputMode(win, GLFW_CURSOR, m ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED); glfwGetCursorPos(win, &lastX, &lastY); }
    static Game* self(GLFWwindow* w) { return (Game*)glfwGetWindowUserPointer(w); }
    void onKey(int k) {
        if (k == GLFW_KEY_ESCAPE || k == GLFW_KEY_TAB) { if (touring) touring = false; else setMenu(!menu); return; }
        if (k == GLFW_KEY_ENTER && menu) { setMenu(false); return; }
        if (k == GLFW_KEY_P) { auto n = nextShotName(); auto d = readRGB(rt.rfbo, W, H); toast(paint::savePNG(n, d.data(), W, H) ? "Saved " + n : "Could not save " + n); return; }
        if (k == GLFW_KEY_F || k == GLFW_KEY_F11) {
            static int ox = 80, oy = 80, ow = 1280, oh = 720; full = !full;
            if (full) { glfwGetWindowPos(win, &ox, &oy); glfwGetWindowSize(win, &ow, &oh); GLFWmonitor* m = glfwGetPrimaryMonitor(); const GLFWvidmode* v = glfwGetVideoMode(m); glfwSetWindowMonitor(win, m, 0, 0, v->width, v->height, v->refreshRate); }
            else glfwSetWindowMonitor(win, nullptr, ox, oy, ow, oh, 0);
            return;
        }
        if (menu) return;
        if (touring && k != GLFW_KEY_H && k != GLFW_KEY_M) { touring = false; if (k == GLFW_KEY_G) return; }
        if (k >= GLFW_KEY_1 && k < GLFW_KEY_1 + (int)views.size()) { goTo(views[k - GLFW_KEY_1]); toast(views[k - GLFW_KEY_1].name); return; }
        switch (k) {
        case GLFW_KEY_E: use(); break;
        case GLFW_KEY_L: setLights(!lights); toast(lights ? "Lights on" : "Lights off"); break;
        case GLFW_KEY_B: blindsTo = blindsTo > .5f ? 0.f : 1.f; break;
        case GLFW_KEY_T: { float n = std::floor(hourTo / 3 + 1) * 3; if (n == 18) n = 18.9f; hourTo = n; char b[40]; snprintf(b, sizeof b, "Time %02d:%02d", (int)std::fmod(n + .001f, 24.f), n == 18.9f ? 54 : 0); toast(b); break; }
        case GLFW_KEY_Y: weather = (weather + 1) % 3; toast(weather == 0 ? "Clear sky" : weather == 1 ? "Cloudy" : "Rain"); break;
        case GLFW_KEY_N: if (hasBoard) { board.show(board.lesson + 1, true); toast(board.names[board.lesson]); } break;
        case GLFW_KEY_X: if (hasBoard) board.clear(); break;
        case GLFW_KEY_G: startTour(); break;
        case GLFW_KEY_M: map = !map; break;
        case GLFW_KEY_H: if (hud && help) help = false; else if (hud) hud = false; else hud = help = true; break;
        case GLFW_KEY_K: snd.on = !snd.on; toast(snd.on ? "Sound on" : "Sound off"); break;
        case GLFW_KEY_R: resetRoom(); toast("Room reset"); break;
        default: hotkey(k);
        }
    }
    void start() {
        R.init(); snd.init(); build(); for (auto& l : R.lamps) { if (l.bulb >= 0) bulbCol[l.bulb] = R.mats[l.bulb].emit; if (!group.count(l.group)) group[l.group] = true; }
        hour = hourTo; R.sky = skyAt(hour, cloud); R.shadows(); R.buildProxy(); R.settle(); eyeNow = pos + vec3(0, eyeH, 0); if (hasBoard) board.show(0, false); tick(0);
    }
    int run(int argc, char** argv) {
        cap = CaptureArgs::parse(argc, argv); std::vector<float> at; int test = 0; bool showHud = false, showMenu = false;
        for (int i = 1; i < argc; i++) { std::string s = argv[i]; if (s == "--at") while (i + 1 < argc && at.size() < 6) at.push_back((float)atof(argv[++i])); else if (s == "--selftest" && i + 1 < argc) test = atoi(argv[++i]); else if (s == "--hud") showHud = true; else if (s == "--menu") showMenu = true; else if (s == "--off") lights = false; }
        bool hidden = cap.active() || test; if (!glfwInit()) { fprintf(stderr, "GLFW could not start.\n"); return 1; }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        if (hidden) { glfwWindowHint(GLFW_VISIBLE, 0); glfwWindowHint(GLFW_FOCUSED, 0); W = cap.w; H = cap.h; snd.on = false; }
        win = glfwCreateWindow(hidden ? 64 : 1440, hidden ? 64 : 810, title, nullptr, nullptr); if (!win) { fprintf(stderr, "A graphics card with OpenGL 3.3 is required.\n"); return 1; }
        glfwMakeContextCurrent(win); if (!gladLoadGL(glfwGetProcAddress)) return 1;
        if (!hidden) { glClearColor(.05f, .06f, .08f, 1); glClear(GL_COLOR_BUFFER_BIT); glfwSwapBuffers(win); }
        ui.init(); bool dark = !lights; start(); if (dark) { setLights(false); for (auto& l : R.lamps) l.on = 0; } checkGL("start");
        if (test) return selfTest(test);
        if (cap.active()) {
            float dt = 1.f / cap.fps; menu = showMenu; hud = showHud;
            if (at.size() >= 5) {                                                 // a still picture from a given place: x y z yaw pitch hour
                pos = { at[0], 0, at[2] }; eyeNow = { at[0], at[1], at[2] }; yaw = at[3]; pitch = at[4]; entered = true; if (at.size() > 5) hour = hourTo = at[5]; updateSky(0, true); R.shadows(); R.settle();
                for (int i = 0; i < 12; i++) { time += dt; tick(dt); updateSky(dt); if (hasBoard) board.update(dt); physics(dt); aim(); draw(dt); } cap.emit(rt.rfbo, W, H);
            } else {
                startTour(); updateSky(0, true); int n = int((cap.shot ? cap.at : cap.seconds) * cap.fps);
                for (int i = 0; i <= n; i++) { stepTour(dt); update(dt); if (cap.record || i > n - 40) draw(dt); if (cap.record && i < n) cap.emit(rt.rfbo, W, H); } if (cap.shot) cap.emit(rt.rfbo, W, H);
            }
            checkGL(title); glfwTerminate(); return 0;
        }
        glfwSetWindowSizeLimits(win, 960, 600, GLFW_DONT_CARE, GLFW_DONT_CARE); glfwSwapInterval(1); glfwSetWindowUserPointer(win, this); if (glfwRawMouseMotionSupported()) glfwSetInputMode(win, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
        glfwSetKeyCallback(win, [](GLFWwindow* w, int k, int, int a, int) { if (a == GLFW_PRESS) self(w)->onKey(k); });
        glfwSetScrollCallback(win, [](GLFWwindow* w, double, double d) { Game* g = self(w); if (g->aimBoard) g->pen = (g->pen + (d > 0 ? 1 : (int)g->pens.size() - 1)) % (int)g->pens.size(); });
        glfwSetWindowFocusCallback(win, [](GLFWwindow* w, int f) { if (!f && !self(w)->menu) self(w)->setMenu(true); });
        glfwSetMouseButtonCallback(win, [](GLFWwindow* w, int b, int a, int) {
            Game* g = self(w);
            if (b == GLFW_MOUSE_BUTTON_LEFT) { g->ui.down = a != 0; if (a) g->ui.pressed = true; if (a && !g->menu && g->held >= 0) g->drop(7.5f); else g->in.lmb = a && !g->menu; }
            else if (b == GLFW_MOUSE_BUTTON_RIGHT) g->in.rmb = a && !g->menu;
        });
        double last = glfwGetTime(); setMenu(true);
        while (!glfwWindowShouldClose(win) && !quit) {
            glfwPollEvents(); double now = glfwGetTime(); float real = float(now - last), dt = std::min(real, .05f); last = now; fps += (1 / std::max(real, 1e-4f) - fps) * .05f; double x, y; glfwGetCursorPos(win, &x, &y); ui.mx = (float)x; ui.my = (float)y;
            bool play = !menu && !touring; auto K = [&](int k) { return play && glfwGetKey(win, k) == GLFW_PRESS; };
            in.f = K(GLFW_KEY_W) || K(GLFW_KEY_UP); in.b = K(GLFW_KEY_S) || K(GLFW_KEY_DOWN); in.l = K(GLFW_KEY_A) || K(GLFW_KEY_LEFT); in.r = K(GLFW_KEY_D) || K(GLFW_KEY_RIGHT); in.run = K(GLFW_KEY_LEFT_SHIFT); in.crouch = K(GLFW_KEY_LEFT_CONTROL) || K(GLFW_KEY_C); in.jump = K(GLFW_KEY_SPACE);
            in.dx = play ? float(x - lastX) * (1 - .6f * zoom) : 0; in.dy = play ? float(y - lastY) * (1 - .6f * zoom) : 0; lastX = x; lastY = y;
            glfwGetFramebufferSize(win, &W, &H); if (W < 8 || H < 8) { glfwWaitEvents(); continue; }
            stepTour(dt); update(dt); draw(dt); rt.blitTo(0, W, H); glfwSwapBuffers(win);
            if (autoQ && time > 3) { slowT = fps < 34 ? slowT + real : 0; if (slowT > 2.5f && R.quality) { R.quality--; slowT = 0; fps = 60; toast("Picture quality lowered to keep it smooth"); } }
        }
        glfwTerminate(); return 0;
    }

    bool blocked(vec3 p) const { for (auto& c : cols) { if (!c.on || c.c.y + c.h.y <= p.y + .34f || c.c.y - c.h.y >= p.y + 1.75f) continue; vec2 l = toLocal(c, p), q(std::clamp(l.x, -c.h.x, c.h.x), std::clamp(l.y, -c.h.z, c.h.z)); if (glm::length(l - q) < .24f) return true; } return false; }
    // Walks over every place that can be reached on foot, then tries each seat, usable thing and loose object once.
    int reachTest(float dt) {
        resetRoom(); in = Input(); seated = false; for (auto& d : doors) d.want = 1; for (int i = 0; i < 180; i++) update(dt);
        const float G = .12f; std::map<std::pair<int, int>, vec3> seen; std::vector<std::pair<int, int>> todo; vec3 st = views[0].feet; st.y = floorAt(st, .2f); seen[{ 0, 0 }] = st; todo.push_back({ 0, 0 });
        while (!todo.empty()) { auto k = todo.back(); todo.pop_back(); vec3 a = seen[k]; for (auto o : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) { std::pair<int, int> n{ k.first + o.first, k.second + o.second }; if (seen.count(n)) continue; vec3 p(st.x + n.first * G, a.y, st.z + n.second * G); if (p.x < bMin.x || p.z < bMin.z || p.x > bMax.x || p.z > bMax.z || blocked(p)) continue; p.y = floorAt(p, a.y); if (blocked(p)) continue; seen[n] = p; todo.push_back(n); } }
        int fail = 0, sat = 0, ok = 0, thrown = 0, nStar = 0; auto stand = [&](vec3 p, vec3 to) { seated = false; held = -1; pos = p; vel = vec3(0); ground = true; eyeH = 1.62f; eyeNow = p + vec3(0, 1.62f, 0); vec3 d = glm::normalize(to - eyeNow); yaw = glm::degrees(std::atan2(d.x, -d.z)); pitch = std::clamp(glm::degrees(std::asin(d.y)), -86.f, 86.f); aim(); };
        auto find = [&](vec3 to, int want) { for (auto& s : seen) { if (glm::length(vec2(s.second.x - to.x, s.second.z - to.z)) > 2.4f) continue; stand(s.second, to); if (aimAct == want && !aimBoard) return true; } return false; };
        for (size_t i = 0; i < acts.size(); i++) {
            if (acts[i].n && !acts[i].n->show) continue; std::string name = acts[i].label(); mat4 M = acts[i].n ? acts[i].n->X * acts[i].M : acts[i].M; vec3 to(M[3]);
            if (!find(to, (int)i)) { fail++; printf("cannot reach: %s at %.2f %.2f %.2f\n", name.c_str(), to.x, to.y, to.z); continue; }
            use(); ok++; if (name == "Take the star") nStar++;
            if (name == "Sit down") {
                for (int f = 0; f < 60; f++) update(dt); float turn = std::fabs(std::remainder(yaw - seat.yaw, 360.f)); bool good = seated && glm::length(eyeNow - seat.eye) < .02f && turn < 2; in.f = true; update(dt); in.f = false; vec3 a = pos; for (int f = 0; f < 60; f++) update(dt);
                if (!good || seated || glm::length(vec2(pos.x - a.x, pos.z - a.z)) > .30f) { fail++; printf("bad seat at %.2f %.2f %.2f: turn %.1f, moved %.2f\n", to.x, to.y, to.z, turn, glm::length(pos - a)); } else sat++;
            } else for (int f = 0; f < 5; f++) update(dt);
        }
        for (size_t i = 0; i < props.size(); i++) {
            resetRoom(); if (!find(props[i].p, 100000 + (int)i)) { fail++; printf("cannot reach: %s\n", props[i].name.c_str()); continue; }
            use(); for (int f = 0; f < 40; f++) update(dt); if (held != (int)i) { fail++; printf("did not pick up %s\n", props[i].name.c_str()); continue; } pitch = 10; vec3 a = props[i].p; drop(7.5f); int f = 0; for (; f < 60 * 15 && !props[i].rest; f++) update(dt); vec3 b = props[i].p;
            if (glm::length(b - a) < .5f || !props[i].rest || b.y < 0) { fail++; printf("bad throw: %s went %.2f m, %s\n", props[i].name.c_str(), glm::length(b - a), props[i].rest ? "resting" : "still moving"); } else thrown++;
        }
        printf("reach test: %d floor points, %d of %d things used, %d seats, %d of %d stars, %d of %d objects thrown, %d problems\n", (int)seen.size(), ok, (int)acts.size(), sat, nStar, (int)stars.size(), thrown, (int)props.size(), fail); return fail;
    }
    // Plays the game with random keys and checks that neither the player nor a loose object ever ends up inside something.
    int selfTest(int seconds) {
        menu = false; entered = true; unsigned s = 12345; auto rnd = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; };
        float dt = 1 / 60.f, maxStep = 0, maxY = 0; int bad = 0, uses = 0, sits = 0, throws = 0; double walked = 0; vec3 prev = pos; std::map<std::string, int> used;
        for (int f = 0; f < seconds * 60; f++) {
            if (f % 40 == 0) { in = Input(); in.f = rnd() < .75f; in.b = !in.f && rnd() < .5f; in.l = rnd() < .25f; in.r = !in.l && rnd() < .25f; in.run = rnd() < .5f; in.crouch = rnd() < .12f; in.jump = rnd() < .2f; in.dx = (rnd() - .5f) * 26; in.dy = (rnd() - .5f) * 6; pitch = -35 + 45 * rnd(); }
            bool jumped = false;
            if (f % 23 == 0 && rnd() < .8f) { std::string p = prompt(); if (!p.empty() || held >= 0) { used[held >= 0 ? "Put down" : p]++; uses++; jumped = seated; use(); } if (held >= 0 && rnd() < .7f) { drop(7.5f); throws++; } }
            if (seated) sits++; if (f % 600 == 599) { static const int KS[] = { GLFW_KEY_L, GLFW_KEY_B, GLFW_KEY_T, GLFW_KEY_Y, GLFW_KEY_N, GLFW_KEY_V, GLFW_KEY_U, GLFW_KEY_O }; onKey(KS[(f / 600) % 8]); }
            if (rnd() < .0015f) { const ViewP& v = views[int(rnd() * views.size()) % views.size()]; pos = v.feet; vel = vec3(0); seated = false; jumped = true; }
            in.lmb = aimBoard && f % 60 < 30; bool was = seated; update(dt); in.dx *= .9f; in.dy *= .9f; if (!seated && !was && !jumped) maxStep = std::max(maxStep, glm::length(pos - prev)); walked += glm::length(pos - prev); prev = pos; maxY = std::max(maxY, pos.y);
            if (!seated) for (auto& c : cols) if (c.on) { vec2 l = toLocal(c, pos); if (c.h.x - std::fabs(l.x) > .03f && c.h.z - std::fabs(l.y) > .03f && pos.y + .4f < c.c.y + c.h.y && pos.y + .9f > c.c.y - c.h.y && bad++ < 12) printf("inside a box at %.2f %.2f %.2f (box %.2f %.2f %.2f, size %.2f %.2f %.2f)\n", pos.x, pos.y, pos.z, c.c.x, c.c.y, c.c.z, c.h.x, c.h.y, c.h.z); }
            for (auto& p : props) if ((!(p.p.x == p.p.x) || p.p.y < -.05f) && bad++ < 12) printf("%s left the world\n", p.name.c_str());
        }
        printf("walked %.0f m, longest step %.3f m, highest %.2f m, %d actions, %d throws, %.0f s seated, %d stars, %d problems\n", walked, maxStep, maxY, uses, throws, sits / 60.f, starsFound, bad); for (auto& u : used) printf("  %4d  %s\n", u.second, u.first.c_str());
        bad += reachTest(dt);
        glfwSwapInterval(0); resetRoom(); touring = true;
        for (int q = 2; q >= 0; q--) { R.quality = q; for (int i = 0; i < 10; i++) draw(dt); glFinish(); double t = glfwGetTime(); for (int i = 0; i < 60; i++) { tourT = std::fmod(i * .9f, tour.back().t); draw(dt); } glFinish(); printf("quality %d: %.1f ms per frame at %dx%d\n", q, (glfwGetTime() - t) / 60 * 1000, W, H); }
        checkGL("self test"); glfwTerminate(); return bad ? 1 : 0;
    }
};

// Models used by both classrooms. Each function draws with a Pen whose origin is
// on the floor (or on the table top) at the middle of the object, front towards +z.
#pragma once
#include "game.h"
#include "art.h"
#include <ctime>

namespace kit {
inline float rnd() { static float s = 3; s += 1; return hash1(s * 1.713f); }
inline float rnd(float a, float b) { return a + (b - a) * rnd(); }

// One-piece plastic school chair on a bent tube frame.
inline void shellChair(Pen p, int shell, int leg, int foot) {
    static const vec2 Q[] = { { .205f, .425f }, { .19f, .445f }, { .10f, .448f }, { .0f, .440f }, { -.10f, .442f }, { -.165f, .462f }, { -.195f, .515f }, { -.212f, .60f }, { -.232f, .70f }, { -.250f, .795f }, { -.262f, .835f } };   // side profile: z, y
    p.use(shell).shell(14, 22, .009f, [](float u, float v) {
        float f = v * 10; int i = std::min((int)f, 9); f -= i; vec2 a = Q[std::max(i - 1, 0)], b = Q[i], c = Q[i + 1], d = Q[std::min(i + 2, 10)];
        vec2 q = .5f * ((2.f * b) + (c - a) * f + (2.f * a - 5.f * b + 4.f * c - d) * f * f + (3.f * b - a - 3.f * c + d) * f * f * f); float x = u * 2 - 1, w = .205f - .030f * ss(.55f, 1, v) + .012f * std::sin(v * PI), back = ss(.45f, .7f, v);
        float corner = std::pow(std::fabs(x), 8.f); return vec3(x * w, q.y + x * x * .022f * (1 - back) - corner * .03f * ss(.86f, 1, v) - corner * .012f * (1 - ss(0, .1f, v)), q.x + x * x * .045f * back - corner * .02f * (1 - ss(0, .12f, v)));
    });
    for (float s : { -1.f, 1.f }) {
        p.use(leg).tube(Pen::bend({ { s * .195f, .012f, .205f }, { s * .165f, .425f, .13f }, { s * .165f, .425f, -.12f }, { s * .200f, .012f, -.215f } }, .05f), .0105f, 8);
        p.use(foot).cyl({ s * .195f, 0, .205f }, { s * .194f, .03f, .200f }, .016f, .014f, 10); p.use(foot).cyl({ s * .200f, 0, -.215f }, { s * .198f, .03f, -.208f }, .016f, .014f, 10);
    }
    p.use(leg).tube({ { -.166f, .425f, .08f }, { .166f, .425f, .08f } }, .009f, 8); p.use(leg).tube({ { -.166f, .425f, -.08f }, { .166f, .425f, -.08f } }, .009f, 8);
}
// Table with a wooden top, a book tray and a tube frame.
inline void desk(Pen p, float w, float d, float h, int top, int edge, int leg, int foot, bool tray) {
    p.use(top).box({ 0, h - .011f, 0 }, { w / 2, .011f, d / 2 }, .004f); p.use(edge).box({ 0, h - .0125f, 0 }, { w / 2 + .0015f, .0075f, d / 2 + .0015f }, .003f);
    float X = w / 2 - .05f, Z = d / 2 - .05f;
    for (float s : { -1.f, 1.f }) {
        p.use(leg).tube(Pen::bend({ { s * X, .012f, Z }, { s * X, h - .04f, Z }, { s * X, h - .04f, -Z }, { s * X, .012f, -Z } }, .05f), .014f, 10); p.use(leg).tube({ { s * X, .10f, Z }, { s * X, .10f, -Z } }, .010f, 8);
        for (float z : { -Z, Z }) p.use(foot).cyl({ s * X, 0, z }, { s * X, .035f, z }, .020f, .018f, 12);
    }
    p.use(leg).box({ 0, h - .035f, -Z }, { X, .014f, .010f }, .003f); p.use(leg).box({ 0, h - .035f, Z - .02f }, { X, .012f, .008f }, .003f);
    if (tray) for (float s : { -1.f, 1.f }) { float x = s * w / 4; p.use(leg).box({ x, h - .125f, -.03f }, { w / 4 - .08f, .004f, d / 2 - .09f }, .002f); for (float e : { -1.f, 1.f }) p.use(leg).box({ x + e * (w / 4 - .08f), h - .085f, -.03f }, { .003f, .044f, d / 2 - .09f }, .002f); p.use(leg).box({ x, h - .085f, -d / 2 + .06f }, { w / 4 - .08f, .044f, .003f }, .002f); }
}
// Closed book lying flat. Spine along local z at -x.
inline void book(Pen p, float w, float h, float d, int cover, int pages) {
    p.use(cover).box({ 0, .0014f, 0 }, { w / 2, .0014f, d / 2 }, .001f); p.use(cover).box({ 0, h - .0014f, 0 }, { w / 2, .0014f, d / 2 }, .001f); p.use(cover).box({ -w / 2 + .001f, h / 2, 0 }, { .0022f, h / 2, d / 2 }, .002f); p.use(pages).box({ .0f, h / 2, 0 }, { w / 2 - .004f, h / 2 - .0026f, d / 2 - .004f }, .0005f);
}
inline void openBook(Pen p, int cover, int paper, int print) {
    for (float s : { -1.f, 1.f }) { auto f = [s](float u, float v) { float x = u; return vec3(s * (.002f + x * .148f), .004f + .016f * std::sin(std::min(1.f, x * 1.25f) * PI * .62f) * (1 - x * .55f), (s > 0 ? v - .5f : .5f - v) * -.21f); }; p.use(paper).shell(10, 2, .003f, f); p.use(print).shell(10, 2, .0005f, [f](float u, float v) { return f(.07f + u * .86f, .06f + v * .88f) + vec3(0, .0022f, 0); }); }
    p.use(cover).box({ 0, .0012f, 0 }, { .156f, .0012f, .110f }, .001f);
}
inline void laptop(Pen p, int body, int keys, int screen, float open = 108) {
    p.use(body).box({ 0, .008f, 0 }, { .16f, .007f, .11f }, .004f); for (int r = 0; r < 5; r++) for (int k = 0; k < 13; k++) p.use(keys).box({ -.135f + k * .0225f, .0155f, -.080f + r * .0205f }, { .0098f, .0012f, .0088f }, .001f);
    p.use(keys).box({ 0, .0153f, .062f }, { .045f, .0004f, .028f }, .0002f); Pen l = p.mul(T({ 0, .014f, -.108f }) * RX(90 - open)); l.use(body).box({ 0, .108f, 0 }, { .16f, .108f, .0035f }, .003f); l.use(keys).box({ 0, .110f, .0032f }, { .154f, .098f, .0008f }, .0005f); l.use(screen).panel({ 0, .112f, .0046f }, .296f, .186f);
}
inline void mug(Pen p, int m, int drink) { p.use(m).lathe({ { 0, 0 }, { .036f, 0 }, { .040f, .004f }, { .041f, .092f }, { .0395f, .095f }, { .037f, .092f }, { .036f, .010f }, { 0, .008f } }, 24); if (drink >= 0) p.use(drink).cyl({ 0, .070f, 0 }, { 0, .074f, 0 }, .037f, .037f, 24); std::vector<vec3> h; for (int i = 0; i <= 12; i++) { float a = -PI / 2 + PI * i / 12; h.push_back({ .038f + .030f * std::cos(a), .048f + .030f * std::sin(a), 0 }); } p.use(m).tube(h, .0055f, 8); }
inline void bottle(Pen p, int body, int cap) { p.use(body).lathe({ { 0, 0 }, { .032f, 0 }, { .035f, .004f }, { .035f, .155f }, { .030f, .175f }, { .019f, .188f }, { .019f, .20f } }, 20); p.use(cap).cyl({ 0, .192f, 0 }, { 0, .222f, 0 }, .022f, .021f, 20); }
inline void pencil(Pen p, vec3 at, float yaw, int body, int wood, int metal) { Pen q = p.mul(T(at) * RY(yaw)); q.use(body).cyl({ -.075f, .004f, 0 }, { .06f, .004f, 0 }, .004f, .004f, 6); q.use(wood).cyl({ .06f, .004f, 0 }, { .078f, .004f, 0 }, .004f, .0006f, 6); q.use(metal).cyl({ -.088f, .004f, 0 }, { -.075f, .004f, 0 }, .0042f, .0042f, 8); }
inline void penPot(Pen p, int pot, const std::vector<int>& cols) { p.use(pot).lathe({ { 0, 0 }, { .038f, 0 }, { .040f, .10f }, { .037f, .10f }, { .035f, .005f }, { 0, .005f } }, 20); for (size_t i = 0; i < cols.size() * 2; i++) { float a = i * 2.4f; p.use(cols[i % cols.size()]).cyl({ .012f * std::cos(a), .006f, .012f * std::sin(a) }, { .032f * std::cos(a + .5f), .165f + .012f * (i % 3), .032f * std::sin(a + .5f) }, .0038f, .0038f, 6); } }
inline void deskLamp(Pen p, int metal, int glow) { p.use(metal).lathe({ { 0, 0 }, { .085f, 0 }, { .088f, .006f }, { .080f, .016f }, { 0, .020f } }, 28); p.use(metal).tube(Pen::bend({ { 0, .01f, 0 }, { -.04f, .26f, 0 }, { .13f, .44f, 0 } }, .03f), .007f, 10); p.use(metal).ball({ -.04f, .26f, 0 }, .014f, 14); Pen h = p.mul(T({ .145f, .435f, 0 }) * RZ(-38)); h.use(metal).lathe({ { .020f, .045f }, { .022f, .03f }, { .030f, .01f }, { .070f, -.085f }, { .067f, -.085f }, { .027f, .008f }, { 0, .012f } }, 28); h.use(glow).ball({ 0, -.045f, 0 }, .027f, 16); }

// Leaves are curved sheets around a stem.
inline void leafy(Pen p, int leaf, int stem, float h, int n, float size, float droop, int seed) {
    for (int i = 0; i < n; i++) {
        float a = i * 2.39996f + seed, t = (i + .5f) / n, y = h * (.25f + .75f * t), L = size * (1.15f - .5f * t) * (.85f + .3f * hash1(i + seed * 7.f)), out = .02f + .30f * size * (1 - t); vec3 d(std::cos(a), 0, std::sin(a)), s(-d.z, 0, d.x), root = vec3(0, y * .55f, 0), base = d * out + vec3(0, y, 0); float lift = .7f - droop + t * .9f;
        p.use(stem).tube({ root, root * .4f + base * .6f + vec3(0, .02f, 0), base }, .0035f, 6);
        p.use(leaf).shell(4, 8, .0012f, [=](float u, float v) { float x = (u - .5f) * 2, w = L * .30f * std::pow(std::sin(std::min(v * .97f + .03f, 1.f) * PI), .75f) * (1.12f - v * .35f); return base + d * (L * v * (1 - .18f * v)) + vec3(0, L * (lift * v - (droop + .55f) * v * v) + std::fabs(x) * w * .28f, 0) + s * (x * w); });
    }
}
inline void grassy(Pen p, int leaf, float h, int n, int seed) {              // upright sword-shaped leaves
    for (int i = 0; i < n; i++) { float a = i * 2.39996f + seed, r = .012f + .05f * std::sqrt(i / (float)n), L = h * (.65f + .45f * hash1(i * 3.f + seed)), lean = .05f + .30f * (i / (float)n); vec3 d(std::cos(a), 0, std::sin(a)), s(-d.z, 0, d.x);
        p.use(leaf).shell(2, 8, .0022f, [=](float u, float v) { float x = (u - .5f) * 2, w = .026f * (1 - std::pow(v, 3.f)) * (.75f + .5f * std::sin(v * PI)); return d * (r + lean * L * v * v) + vec3(0, L * v, 0) + s * (x * w) + d * (x * x * w * .4f); }); }
}
inline void pot(Pen p, float r, float h, int m, int soil) { p.use(m).lathe({ { 0, 0 }, { r * .72f, 0 }, { r * .76f, .006f }, { r, h * .93f }, { r * 1.03f, h * .95f }, { r * 1.03f, h }, { r * .94f, h }, { r * .90f, h * .86f } }, 32); p.use(soil).cyl({ 0, h * .84f, 0 }, { 0, h * .88f, 0 }, r * .91f, r * .91f, 28); }

// A row of upright books filling a shelf from x0 to x1.
inline void bookRow(Pen p, float x0, float x1, float y, float depth, float maxH, const std::vector<int>& covers, int pages, int band) {
    float x = x0; while (x < x1 - .02f) {
        if (rnd() < .06f) { x += rnd(.03f, .10f); continue; } float t = rnd(.016f, .045f), h = std::min(maxH, rnd(.19f, .29f)), d = std::min(depth, rnd(.13f, .19f)); if (x + t > x1) break; int c = covers[int(rnd() * covers.size()) % covers.size()]; float lean = rnd() < .08f ? 7.f : 0;
        Pen q = p.mul(T({ x + t / 2, y, 0 }) * RZ(lean)); q.use(c).box({ 0, h / 2, d / 2 - .0015f }, { t / 2, h / 2, .0016f }, .0015f); for (float s : { -1.f, 1.f }) q.use(c).box({ s * (t / 2 - .0012f), h / 2, 0 }, { .0012f, h / 2, d / 2 }, .001f); q.use(pages).box({ 0, h / 2, -.002f }, { t / 2 - .0024f, h / 2 - .004f, d / 2 - .004f }, .0005f);
        if (band >= 0 && rnd() < .6f) q.use(band).box({ 0, h * .80f, d / 2 + .0003f }, { t / 2 - .001f, .008f, .0006f }, .0003f); x += t + .0015f;
    }
}
inline void picture(Pen p, float w, float h, int frame, int mat, float t = .022f) {       // framed picture on a wall, facing +z
    float e = t * .8f; p.use(frame).box({ 0, h / 2 + e, .012f }, { w / 2 + 2 * e, e, .014f }, .004f); p.use(frame).box({ 0, -h / 2 - e, .012f }, { w / 2 + 2 * e, e, .014f }, .004f); for (float s : { -1.f, 1.f }) p.use(frame).box({ s * (w / 2 + e), 0, .012f }, { e, h / 2, .014f }, .004f); p.use(mat).panel({ 0, 0, .010f }, w, h);
}
// Wall clock with moving hands. Local +z faces the room.
struct Clock { Node *h, *m, *s; mat4 X; float zone; };
inline Clock clock(Renderer& R, Pen p, const mat4& X, float r, int rim, int face, int hand, int second, int glass, float zone) {
    p = p.mul(X); std::vector<vec3> c; for (int i = 0; i < 48; i++) { float a = i * 2 * PI / 48; c.push_back({ r * std::cos(a), r * std::sin(a), .020f }); } p.use(rim).tube(c, r * .075f, 12, true); p.use(rim).cyl({ 0, 0, 0 }, { 0, 0, .016f }, r, r, 40); p.use(face).panel({ 0, 0, .0185f }, r * 1.96f, r * 1.96f);
    auto mk = [&](float len, float w, float z, int m) { Model q; Pen a{ &q }; a.use(m).box({ 0, len * .40f, z }, { w, len * .60f, .0014f }, .001f); a.use(m).cyl({ 0, 0, z - .003f }, { 0, 0, z + .004f }, w * 2.2f, w * 2.2f, 14); Node* n = R.addNode(q, X); n->cast = false; return n; };
    (void)glass; return { mk(r * .52f, r * .030f, .024f, hand), mk(r * .78f, r * .021f, .027f, hand), mk(r * .84f, r * .008f, .030f, second), X, zone };
}
inline void setClock(Clock& c, double secs) { float s = (float)std::fmod(secs, 60.0), m = (float)std::fmod(secs / 60, 60.0), h = (float)std::fmod(secs / 3600 + c.zone + 48, 12.0); c.s->X = c.X * RZ(-std::floor(s) * 6); c.m->X = c.X * RZ(-m * 6); c.h->X = c.X * RZ(-h * 30); }
inline double localSeconds() { SYSTEMTIME t; GetLocalTime(&t); return t.wHour * 3600.0 + t.wMinute * 60 + t.wSecond; }

// Globe: the stand is drawn with the pen, the ball is returned as a node that can spin.
inline Node* globe(Renderer& R, Pen p, const mat4& X, float r, int map, int metal, int base) {
    Pen q = p.mul(X); q.use(base).lathe({ { 0, 0 }, { r * .62f, 0 }, { r * .64f, .010f }, { r * .55f, .022f }, { r * .20f, .034f }, { r * .11f, .06f }, { r * .10f, r * .50f }, { 0, r * .52f } }, 32); float cy = r * 1.62f + .02f; std::vector<vec3> arc; for (int i = 0; i <= 28; i++) { float a = glm::radians(-113.5f + i * 180.f / 28); arc.push_back({ r * 1.10f * std::cos(a), cy + r * 1.10f * std::sin(a), 0 }); } q.use(metal).tube(arc, r * .032f, 10); q.use(metal).cyl({ 0, r * .48f, 0 }, { 0, cy - r * 1.08f, 0 }, r * .05f, r * .05f, 12);
    Model m; Pen g{ &m }; g.use(map).b().grid(64, 32, [&](float u, float v) { float a = 2 * PI * u, t = PI * v - PI / 2; vec3 n(std::cos(t) * std::cos(a), std::sin(t), -std::cos(t) * std::sin(a)); return Vtx{ n * r, n, { u, v } }; }); g.use(metal).cyl({ 0, -r * 1.06f, 0 }, { 0, r * 1.06f, 0 }, r * .02f, r * .02f, 8); return R.addNode(m, X * T({ 0, cy, 0 }) * RZ(-23.4f));
}
inline void socket(Pen p, int plate, int dark) { p.use(plate).box({ 0, 0, .005f }, { .043f, .043f, .005f }, .004f); for (float s : { -1.f, 1.f }) p.use(dark).cyl({ s * .011f, 0, .009f }, { s * .011f, 0, .0105f }, .004f, .004f, 8); }
inline void bin(Pen p, float r, float h, int m, int in) { p.use(m).lathe({ { 0, .004f }, { r * .80f, .004f }, { r * .82f, 0 }, { r, h }, { r * 1.03f, h + .006f }, { r * .97f, h }, { r * .79f, .012f }, { 0, .012f } }, 32); if (in >= 0) for (int i = 0; i < 6; i++) p.use(in).pillow({ r * .4f * std::cos(i * 2.f), .05f + .025f * i, r * .4f * std::sin(i * 2.f) }, { .045f, .040f, .045f }, .8f, .9f, 10); }

// Crumpled paper ball and a ball with painted lines, as loose objects.
inline Node* paperBall(Renderer& R, int paper, float r) { Model m; Pen p{ &m }; p.use(paper).b().grid(20, 12, [&](float u, float v) { float a = 2 * PI * u, t = PI * v - PI / 2; vec3 n(std::cos(t) * std::cos(a), std::sin(t), -std::cos(t) * std::sin(a)); float k = 1 - .28f * std::fabs(std::sin(n.x * 7 + n.y * 4) * std::cos(n.z * 8 - n.y * 5)); return Vtx{ n * r * k, glm::normalize(n + .5f * vec3(std::sin(n.y * 19), std::sin(n.z * 23), std::sin(n.x * 21))), { u, v } }; }); return R.addNode(m); }
inline Node* ballNode(Renderer& R, int skin, int line, float r) { Model m; Pen p{ &m }; p.use(skin).ball({ 0, 0, 0 }, r, 36); for (int k = 0; k < 4; k++) { std::vector<vec3> c; for (int i = 0; i < 48; i++) { float a = 2 * PI * i / 48, w = r * .998f; c.push_back(k == 0 ? vec3(w * std::cos(a), 0, w * std::sin(a)) : k == 1 ? vec3(0, w * std::cos(a), w * std::sin(a)) : vec3((k == 2 ? 1.f : -1.f) * r * (.62f + .13f * std::cos(2 * a)), 0, 0)); if (k > 1) { float x = c.back().x, q = std::sqrt(std::max(0.f, w * w - x * x)); c.back() = { x, q * std::cos(a), q * std::sin(a) }; } } p.use(line).tube(c, r * .016f, 6, true); } return R.addNode(m); }
inline Node* bookNode(Renderer& R, int cover, int pages, float w = .16f, float h = .03f, float d = .22f) { Model m; Pen p{ &m }; book(p.at({ 0, -h / 2, 0 }), w, h, d, cover, pages); return R.addNode(m); }

// Bean bag: a soft drop leaning back, with a dent to sit in.
inline void beanBag(Pen p, int m) {
    auto s = p.use(m).scope(); const int N = 56; auto f = [](float u, float v) { float a = 2 * PI * u, y = .74f * v, R = .44f * std::pow(std::sin(PI * (.10f + .86f * v)), .62f) * (1 - .42f * v), c = std::cos(a), q = std::sin(a); float front = std::max(0.f, q), dent = front * std::exp(-std::pow((v - .62f) / .24f, 2.f)) * .24f, fold = .012f * std::sin(a * 6 + v * 5) * v; if (v <= 0) R = 0; if (v >= 1) R = 0; return vec3((R + fold) * c, y + .02f * std::sin(a * 3) * v * (1 - v), (R + fold) * q - dent - .20f * v * v); };
    s.b.grid(N, 40, [&](float u, float v) { float e = .01f, w = std::clamp(v, .012f, .988f); vec3 n = glm::cross(f(u, w + e * .9f) - f(u, w - e * .9f), f(u + e, w) - f(u - e, w)); vec3 q = f(u, v); n = glm::normalize(n); vec3 o = q - vec3(0, .3f, -.1f * v); if (glm::dot(n, o) < 0) n = -n; return Vtx{ q, n, { u * 2, v } }; });
}

// ---------------------------------------------------------------- outside
// Tree: bent trunk, branches and cards with painted leaf clusters that face outwards.
inline void tree(Pen p, float h, int bark, int leaves, int seed, float crown = 1) {
    auto H = [&](float k) { return hash1(seed * 13.7f + k); }; vec3 top(H(1) * .4f - .2f, h * .52f, H(2) * .4f - .2f); p.use(bark).cyl({ 0, -.3f, 0 }, top * .5f, h * .034f, h * .026f, 12, false); p.use(bark).cyl(top * .5f, top, h * .026f, h * .018f, 12, false); std::vector<vec3> blobs; vec3 c = vec3(top.x, h * .72f, top.z); blobs.push_back(c);
    for (int i = 0; i < 8; i++) { float a = i * 2.4f + H(3.f + i) * .6f, r = h * crown * (.17f + .08f * H(20.f + i)), y = h * (.56f + .34f * H(40.f + i)); vec3 e(top.x + r * std::cos(a), y, top.z + r * std::sin(a)); p.use(bark).cyl(top * (.8f + .2f * H(60.f + i)), e, h * .012f, h * .004f, 7, false); blobs.push_back(e); }
    Builder& b = p.use(leaves).b(); size_t from = b.v.size(); int n = 0;
    for (auto& q : blobs) for (int i = 0; i < 46; i++) { float u = H(100 + n * 3.1f) * 2 - 1, a = H(101 + n * 3.1f) * 2 * PI, s = std::sqrt(1 - u * u), r = h * .135f * (.55f + .5f * H(102 + n * 3.1f)); vec3 d(s * std::cos(a), u, s * std::sin(a)), o = q + d * r * vec3(1.1f, .85f, 1.1f), nrm = glm::normalize((o - c) / vec3(1, .9f, 1) + d * h * .05f + vec3(0, h * .06f, 0)); float z = h * .085f; vec3 r1(H(n + 300.f) - .5f, H(n + 400.f) - .5f, H(n + 500.f) - .5f), t = glm::normalize(glm::cross(d + r1, vec3(.3f, 1, .2f))), w = glm::normalize(glm::cross(t, d + r1)); uint32_t k = (uint32_t)b.v.size(); for (vec2 m : { vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, 1) }) b.v.push_back({ o + t * z * m.x + w * z * m.y, nrm, m * .5f + .5f }); for (uint32_t j : { 0, 1, 2, 0, 2, 3 }) b.i.push_back(k + j); n++; }
    b.transform(p.X, from);
}
inline GLuint leafCards(uint32_t a, uint32_t b) {
    paint::Canvas c(256, 256); c.clear(paint::hex(b, 0)); for (int i = 0; i < 64; i++) { float x = 26 + hash1(i * 1.7f) * 204, y = 26 + hash1(i * 2.9f + 5) * 204, g = hash1(i * 5.1f) * 6.28f, L = 25 + hash1(i * 3.3f) * 12; vec2 d(std::cos(g), std::sin(g)), s(-d.y, d.x); float t = hash1(i * 7.7f); RGBA q = mixc(rgb(a), rgb(b), t); paint::Col k{ uint8_t(q.r * 255), uint8_t(q.g * 255), uint8_t(q.b * 255), 255 };
        c.blob({ { x, y }, { x + d.x * L * .5f + s.x * L * .28f, y + d.y * L * .5f + s.y * L * .28f }, { x + d.x * L, y + d.y * L }, { x + d.x * L * .5f - s.x * L * .28f, y + d.y * L * .5f - s.y * L * .28f } }, k); c.line(x, y, x + d.x * L * .9f, y + d.y * L * .9f, 1.2f, paint::hex(b)); }
    auto d = c.rgba(); for (size_t i = 0; i < d.size(); i += 4) if (d[i + 3] < 8) { d[i] = uint8_t(b >> 16); d[i + 1] = uint8_t(b >> 8); d[i + 2] = uint8_t(b); } return Renderer::picture(d.data(), c.w, c.h);
}
inline void bush(Pen p, float r, int leaves, int seed) { Builder& b = p.use(leaves).b(); size_t from = b.v.size(); for (int i = 0; i < 70; i++) { auto H = [&](float k) { return hash1(seed * 7.1f + i * 4.7f + k); }; float u = H(1), a = H(2) * 2 * PI, s = std::sqrt(1 - u * u); vec3 d(s * std::cos(a), u, s * std::sin(a)), o = d * r * (.6f + .4f * H(3)); float z = r * .42f; vec3 f = d + vec3(H(4) - .5f, H(5) - .5f, H(6) - .5f), t = glm::normalize(glm::cross(f, vec3(.2f, 1, .3f))), w = glm::normalize(glm::cross(t, f)); uint32_t k = (uint32_t)b.v.size(); for (vec2 m : { vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, 1) }) b.v.push_back({ o + t * z * m.x + w * z * m.y, glm::normalize(d + vec3(0, .5f, 0)), m * .5f + .5f }); for (uint32_t j : { 0, 1, 2, 0, 2, 3 }) b.i.push_back(k + j); } b.transform(p.X, from); }
} // namespace kit

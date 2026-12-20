// Modelling helpers: every object in the classrooms is built from these shapes.
// Units are metres. Texture coordinates are metres too, so a material looks the
// same size on every object.
#pragma once
#include "app3d.h"

inline float hash1(float n) { float x = std::sin(n * 127.1f) * 43758.5453f; return x - std::floor(x); }
inline mat4 T(vec3 p) { return glm::translate(mat4(1), p); }
inline mat4 RX(float d) { return glm::rotate(mat4(1), glm::radians(d), vec3(1, 0, 0)); }
inline mat4 RY(float d) { return glm::rotate(mat4(1), glm::radians(d), vec3(0, 1, 0)); }
inline mat4 RZ(float d) { return glm::rotate(mat4(1), glm::radians(d), vec3(0, 0, 1)); }
inline mat4 S3(vec3 s) { return glm::scale(mat4(1), s); }

struct Model { std::map<int, Builder> parts; };              // triangles grouped by material

struct Pen {
    Model* m; mat4 X = mat4(1); int mat = 0;
    static float& seed() { static float s = 1; return s; }
    Pen at(vec3 p, float yaw = 0) const { Pen q = *this; q.X = X * T(p) * RY(yaw); return q; }
    Pen mul(const mat4& a) const { Pen q = *this; q.X = X * a; return q; }
    Pen use(int k) const { Pen q = *this; q.mat = k; return q; }
    Builder& b() const { return m->parts[mat]; }
    struct Scope { Builder& b; size_t from; const mat4& X; ~Scope() { b.transform(X, from); } };
    Scope scope() const { Builder& q = b(); return { q, q.v.size(), X }; }

    // Box with softened edges. The flat faces keep flat normals and the narrow
    // bevel blends between them, so edges catch the light like real furniture.
    void box(vec3 c, vec3 h, float r = .004f) const {
        auto s = scope(); Builder& B = s.b; r = std::min(r, .45f * std::min(h.x, std::min(h.y, h.z)));
        uint32_t id[3][2][2][2]; vec2 off(hash1(seed()) * 3, hash1(seed() + .5f) * 3); seed() += 1;
        for (int k = 0; k < 3; k++) for (int a = 0; a < 2; a++) for (int p = 0; p < 2; p++) for (int q = 0; q < 2; q++) {
            int u = (k + 1) % 3, v = (k + 2) % 3; vec3 P, N(0);
            P[k] = (a ? 1 : -1) * h[k]; P[u] = (p ? 1 : -1) * (h[u] - r); P[v] = (q ? 1 : -1) * (h[v] - r); N[k] = a ? 1.f : -1.f;
            int l = h[u] >= h[v] ? u : v, o = l == u ? v : u;                                      // grain runs along the longer side
            id[k][a][p][q] = (uint32_t)B.v.size(); B.v.push_back({ c + P, N, vec2(P[l], P[o]) + off + vec2(k * .37f, k * .21f) });
        }
        auto tri = [&](uint32_t x, uint32_t y, uint32_t z) {
            vec3 n = glm::cross(B.v[y].p - B.v[x].p, B.v[z].p - B.v[x].p); if (glm::dot(n, B.v[x].n + B.v[y].n + B.v[z].n) < 0) std::swap(y, z);
            for (uint32_t t : { x, y, z }) B.i.push_back(t);
        };
        for (int k = 0; k < 3; k++) for (int a = 0; a < 2; a++) { auto& f = id[k][a]; tri(f[0][0], f[1][0], f[1][1]); tri(f[0][0], f[1][1], f[0][1]); }
        for (int k = 0; k < 3; k++) for (int a = 0; a < 2; a++) for (int e = 0; e < 2; e++) {       // edge between +-k and +-j
            int j = (k + 1) % 3; uint32_t p0 = id[k][a][e][0], p1 = id[k][a][e][1], q0 = id[j][e][0][a], q1 = id[j][e][1][a];
            tri(p0, p1, q1); tri(p0, q1, q0);
        }
        for (int x = 0; x < 2; x++) for (int y = 0; y < 2; y++) for (int z = 0; z < 2; z++) tri(id[0][x][y][z], id[1][y][z][x], id[2][z][x][y]);
    }
    void span(vec3 a, vec3 b, float r = .004f) const { box((a + b) * .5f, glm::abs(b - a) * .5f, r); }         // box from corner to corner

    void cyl(vec3 a, vec3 b, float r0, float r1 = -1, int n = 16, bool caps = true) const {
        if (r1 < 0) r1 = r0; auto s = scope(); vec3 d = glm::normalize(b - a), u = glm::normalize(glm::cross(std::fabs(d.y) > .9f ? vec3(1, 0, 0) : vec3(0, 1, 0), d)), w = glm::cross(d, u); float L = glm::length(b - a);
        s.b.grid(n, 1, [&](float t, float v) { float g = 2 * PI * t; vec3 m = u * std::cos(g) + w * std::sin(g); float r = r0 + (r1 - r0) * v; return Vtx{ a + d * L * v + m * r, glm::normalize(m + d * ((r0 - r1) / L)), { v * L, t * 2 * PI * r0 } }; });
        if (caps) for (int e = 0; e < 2; e++) { float r = e ? r1 : r0; if (r < 1e-5f) continue; vec3 c = e ? b : a, nn = e ? d : -d; s.b.grid(n, 1, [&](float t, float v) { float g = 2 * PI * t * (e ? -1 : 1); vec3 m = u * std::cos(g) + w * std::sin(g); return Vtx{ c + m * r * v, nn, vec2(std::cos(g), std::sin(g)) * r * v }; }); }
    }
    void ball(vec3 c, float r, int n = 24) const { auto s = scope(); s.b.sphere(c, r, n, n / 2); }
    void lathe(std::vector<vec2> p, int n = 28) const { auto s = scope(); size_t f = s.b.v.size(); s.b.lathe(p, n); for (size_t k = f; k < s.b.v.size(); k++) s.b.v[k].uv *= vec2(.6f, .3f); }
    void tube(const std::vector<vec3>& p, float r, int n = 10, bool closed = false) const {
        auto s = scope(); s.b.tube(p, r, n, closed);
        if (!closed) for (int e = 0; e < 2; e++) s.b.sphere(e ? p.back() : p.front(), r, n, 6);
    }
    // Points joined with rounded corners, for bent metal tubes.
    static std::vector<vec3> bend(const std::vector<vec3>& p, float r, int n = 5, bool closed = false) {
        std::vector<vec3> o; int c = (int)p.size();
        for (int i = 0; i < c; i++) {
            if (!closed && (i == 0 || i == c - 1)) { o.push_back(p[i]); continue; }
            vec3 q = p[i], a = p[(i + c - 1) % c], b = p[(i + 1) % c]; float k = std::min(r, .48f * std::min(glm::length(a - q), glm::length(b - q)));
            vec3 s = q + glm::normalize(a - q) * k, e = q + glm::normalize(b - q) * k;
            for (int j = 0; j <= n; j++) { float t = j / (float)n; o.push_back(s * (1 - t) * (1 - t) + q * 2.f * t * (1 - t) + e * t * t); }
        }
        return o;
    }
    // Curved sheet with thickness from a position function over the unit square.
    void shell(int nu, int nv, float t, const std::function<vec3(float, float)>& f) const {
        auto s = scope(); Builder& B = s.b;
        auto nor = [&](float u, float v) { float e = .004f; vec3 a = f(std::min(u + e, 1.f), v) - f(std::max(u - e, 0.f), v), b = f(u, std::min(v + e, 1.f)) - f(u, std::max(v - e, 0.f)); return glm::normalize(glm::cross(a, b)); };
        for (int e = 0; e < 2; e++) { float g = e ? -1.f : 1.f; B.grid(nu, nv, [&](float u, float v) { if (e) u = 1 - u; vec3 n = nor(u, v); return Vtx{ f(u, v) + n * g * t * .5f, n * g, { u * .5f, v * .5f } }; }); }
        auto rim = [&](int n, const std::function<vec2(float)>& q, vec2 out) {
            B.grid(n, 2, [&](float a, float b) { vec2 w = q(a); vec3 m = nor(w.x, w.y), c = f(w.x, w.y), o = f(std::clamp(w.x - out.x * .02f, 0.f, 1.f), std::clamp(w.y - out.y * .02f, 0.f, 1.f)); vec3 d = glm::normalize(c - o); float g = (b - .5f) * PI; return Vtx{ c + (m * -std::sin(g) + d * std::cos(g)) * t * .5f, m * -std::sin(g) + d * std::cos(g), { a * .5f, b * t } }; });
        };
        rim(nu, [](float a) { return vec2(a, 0); }, { 0, -1 }); rim(nu, [](float a) { return vec2(1 - a, 1); }, { 0, 1 });
        rim(nv, [](float a) { return vec2(0, 1 - a); }, { -1, 0 }); rim(nv, [](float a) { return vec2(1, a); }, { 1, 0 });
    }
    // Rounded cushion-like solid (superellipsoid); smaller e = boxier.
    void pillow(vec3 c, vec3 h, float e1 = .45f, float e2 = .45f, int n = 28) const {
        auto s = scope(); auto P = [](float x, float e) { return (x < 0 ? -1.f : 1.f) * std::pow(std::fabs(x), e); };
        s.b.grid(n, n / 2, [&](float u, float v) { float a = 2 * PI * u, t = PI * v - PI / 2; float ct = std::cos(t), st = std::sin(t), ca = std::cos(a), sa = std::sin(a);
            vec3 p(P(ct, e1) * P(ca, e2), P(st, e1), -P(ct, e1) * P(sa, e2)), m(P(ct, 2 - e1) * P(ca, 2 - e2) / h.x, P(st, 2 - e1) / h.y, -P(ct, 2 - e1) * P(sa, 2 - e2) / h.z);
            if (glm::length(m) < 1e-6f) m = vec3(0, st, 0); return Vtx{ c + p * h, glm::normalize(m), { u * .8f, v * .4f } }; });
    }
    // Picture rectangle facing local +z with texture coordinates 0..1.
    void panel(vec3 c, float w, float h) const { auto s = scope(); uint32_t k = (uint32_t)s.b.v.size(); for (vec2 q : { vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, 1) }) s.b.v.push_back({ c + vec3(q.x * w / 2, q.y * h / 2, 0), { 0, 0, 1 }, q * .5f + .5f }); for (uint32_t t : { 0, 1, 2, 0, 2, 3 }) s.b.i.push_back(k + t); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d) const { auto s = scope(); vec3 n = glm::normalize(glm::cross(b - a, c - a)); vec3 ad = glm::abs(n); uint32_t k = (uint32_t)s.b.v.size(); for (vec3 p : { a, b, c, d }) s.b.v.push_back({ p, n, ad.y > .7f ? vec2(p.x, p.z) : ad.x > .7f ? vec2(p.z, p.y) : vec2(p.x, p.y) }); for (uint32_t t : { 0, 1, 2, 0, 2, 3 }) s.b.i.push_back(k + t); }
};

// An opening in a wall: a window or a door, optionally with a round top.
struct Hole { float a0, a1, y0, y1; bool arch = false; };
// Wall of given thickness. Local frame: the wall runs along +x from 0 to L, its
// inner face looks towards +z, its outer face is at z = -t.
inline void wall(const Pen& in, const Pen& out, const Pen& reveal, float L, float H, float t, std::vector<Hole> holes) {
    std::sort(holes.begin(), holes.end(), [](const Hole& a, const Hole& b) { return a.a0 < b.a0; });
    auto q = [&](float x0, float x1, float y0, float y1) { if (x1 - x0 < 1e-4f || y1 - y0 < 1e-4f) return; in.quad({ x0, y0, 0 }, { x1, y0, 0 }, { x1, y1, 0 }, { x0, y1, 0 }); out.quad({ x1, y0, -t }, { x0, y0, -t }, { x0, y1, -t }, { x1, y1, -t }); };
    float x = 0;
    for (auto& h : holes) {
        q(x, h.a0, 0, H); q(h.a0, h.a1, 0, h.y0); x = h.a1;
        reveal.quad({ h.a0, h.y0, -t }, { h.a0, h.y0, 0 }, { h.a0, h.y1, 0 }, { h.a0, h.y1, -t }); reveal.quad({ h.a1, h.y0, 0 }, { h.a1, h.y0, -t }, { h.a1, h.y1, -t }, { h.a1, h.y1, 0 });
        if (h.y0 > .01f) reveal.quad({ h.a0, h.y0, 0 }, { h.a0, h.y0, -t }, { h.a1, h.y0, -t }, { h.a1, h.y0, 0 });
        if (!h.arch) { q(h.a0, h.a1, h.y1, H); reveal.quad({ h.a0, h.y1, -t }, { h.a0, h.y1, 0 }, { h.a1, h.y1, 0 }, { h.a1, h.y1, -t }); continue; }
        float r = (h.a1 - h.a0) / 2, cx = (h.a0 + h.a1) / 2; const int n = 24;                    // half-circle top above y1
        for (int i = 0; i < n; i++) {
            float g0 = PI - PI * i / n, g1 = PI - PI * (i + 1) / n; vec2 a(cx + r * std::cos(g0), h.y1 + r * std::sin(g0)), b(cx + r * std::cos(g1), h.y1 + r * std::sin(g1));
            in.quad({ a.x, a.y, 0 }, { b.x, b.y, 0 }, { b.x, H, 0 }, { a.x, H, 0 }); out.quad({ b.x, b.y, -t }, { a.x, a.y, -t }, { a.x, H, -t }, { b.x, H, -t });
            reveal.quad({ a.x, a.y, -t }, { a.x, a.y, 0 }, { b.x, b.y, 0 }, { b.x, b.y, -t });
        }
    }
    q(x, L, 0, H);
}

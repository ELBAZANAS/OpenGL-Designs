// Real-time renderer for the classrooms (OpenGL 3.3).
// Order of one frame: sun shadow map, ceiling shadow map, bounced-light probes,
// reflection cube map, floor mirror, depth, ambient occlusion, the lit scene in HDR,
// light shafts, bloom, automatic exposure and tone mapping.
#pragma once
#include "geom.h"
#include "shaders.h"

// Procedural texture layers, see TEX_FS.
enum Tex { NONE = -1, PLASTIC, WOOD, STRIP, HERRING, PLASTER, CEIL, CARPET, CLOTH, CHALK, BRICK, METAL, CORK, VINYL, PAGES, GRASS, LEATHER, LEAF, CONCRETE, TERRAZZO, TEXN };

struct Surface {
    vec3 tint{ .5f }; float rough = .6f; int layer = NONE; float uvs = 1, bump = .5f, metal = 0;
    float coat = 0, alpha = 1, trans = 0; vec3 emit{ 0 }; int decalMode = 0; GLuint decal = 0;
    bool outside = false, mirror = false, cast = true;
    Surface& c(float v) { coat = v; return *this; }
    Surface& m(float v) { metal = v; return *this; }
    Surface& t(float v) { trans = v; return *this; }
    Surface& a(float v) { alpha = v; return *this; }
    Surface& e(vec3 v) { emit = v; return *this; }
    Surface& out() { outside = true; return *this; }
    Surface& nocast() { cast = false; return *this; }
    Surface& mir() { mirror = true; return *this; }
    Surface& dec(GLuint t, int mode = 1) { decal = t; decalMode = mode; return *this; }
};
inline Surface surf(uint32_t hex, float rough, int layer = NONE, float uvs = 1, float bump = .5f) { Surface s; s.tint = lin(hex); s.rough = rough; s.layer = layer; s.uvs = uvs; s.bump = bump; return s; }

struct Node { std::vector<std::pair<int, Mesh>> parts; mat4 X = mat4(1); bool show = true, cast = true; float hover = 0; };
struct Lamp { vec3 p; vec2 half; vec3 col; bool omni = false; int group = 0; float on = 1; int bulb = -1; };   // bulb: material that glows with this lamp
struct Sky { vec3 sunDir{ 0, 1, 0 }, sunCol{ 0 }, top{ 1 }, low{ 1 }; float cloud = 0, night = 0; };
struct Cam { vec3 p{ 0, 1.6f, 0 }; float yaw = 0, pitch = 0, fov = 62, roll = 0; vec3 dir() const { float y = glm::radians(yaw), q = glm::radians(pitch); return { std::sin(y) * std::cos(q), std::sin(q), -std::cos(y) * std::cos(q) }; } };
struct ProxyV { vec3 p, n; vec4 c; };

struct Renderer {
    Program proxy, skyP, sh, scene, depth, ao, aoBlur, vol, dust, rain, down, upP, expo, fin, tex, res;
    std::vector<Surface> mats; std::vector<std::pair<int, Mesh>> stat; std::vector<Node*> nodes; std::vector<Lamp> lamps; Sky sky;
    vec3 roomMin{ -4 }, roomMax{ 4 }, envPos{ 0, 1.6f, 0 }; float topY = 3, zoneX = -1e3f;
    int quality = 2; float ev = 1, dustDens = .018f, sat = 1.06f, rainK = 0, skyTime = 0, skyOpen = 1; vec3 wb{ 1 }; bool firstFrame = true;
    int W = 0, H = 0, RW = 0, RH = 0;
    struct PB { vec3 c, h; float yaw; int mat; }; std::vector<PB> boxes; std::vector<int> proxyMats;
    GLuint texA = 0, texN = 0;
    static constexpr int NX = 8, NY = 4, NZ = 9, PR = 12; int giLeft = 0, slice = 0, face = 0; bool envFull = true;
    mat4 V, P, VP, sunM, topM; Cam cam; float dt = 0;

    // ------------------------------------------------------------ setup
    int add(const Surface& s) { mats.push_back(s); return (int)mats.size() - 1; }
    void addModel(const Model& m) { for (auto& p : m.parts) if (!p.second.i.empty()) stat.push_back({ p.first, p.second.mesh() }); }
    Node* addNode(const Model& m, const mat4& X = mat4(1)) { Node* n = new Node; for (auto& p : m.parts) if (!p.second.i.empty()) n->parts.push_back({ p.first, p.second.mesh() }); n->X = X; nodes.push_back(n); return n; }
    void proxyBox(vec3 c, vec3 h, float yaw, int mat) { boxes.push_back({ c, h, yaw, mat }); }
    static GLuint tex2D(int w, int h, GLint in, GLenum f, GLenum t, GLint filt = GL_LINEAR, bool mips = false) {
        GLuint id; glGenTextures(1, &id); glBindTexture(GL_TEXTURE_2D, id); glTexImage2D(GL_TEXTURE_2D, 0, in, w, h, 0, f, t, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips ? GL_LINEAR_MIPMAP_LINEAR : filt); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (mips) glGenerateMipmap(GL_TEXTURE_2D); return id;
    }
    static GLuint fboFor(GLuint color, GLuint dep = 0) { GLuint f; glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); if (color) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0); else { glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE); } if (dep) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, dep, 0); return f; }
    // A painted picture (poster, board, book cover) as a texture.
    static GLuint picture(const uint8_t* d, int w, int h) {
        GLuint id; glGenTextures(1, &id); glBindTexture(GL_TEXTURE_2D, id); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, d); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); return id;
    }
    static GLuint picture(paint::Canvas& c) { auto d = c.rgba(); return picture(d.data(), c.w, c.h); }

    GLuint evao = 0, sunT = 0, sunF = 0, topT = 0, topF = 0, atlasT = 0, atlasD = 0, atlasF = 0, shT[3] = {}, shTmp[3] = {}, shF = 0, cubeT[2] = {}, cubeD = 0, cubeF = 0, pvao = 0, pvbo = 0, dvao = 0, rvao = 0, expT[2] = {}, expF[2] = {}; int pcount = 0, expI = 0, cubeI = 0;
    static constexpr int SUNR = 4096, TOPR = 1024, CUBE = 256, COLS = 24, DUST = 2600, RAIN = 2600;
    void init() {
        std::string H_ = GL_HEAD, N = H_ + GL_NOISE, L = N + GL_SKY + GL_LIGHT;
        proxy.build("proxy", PROXY_VS, L + PROXY_FS); skyP.build("sky", FULLSCREEN_VS, N + GL_SKY + SKY_FS); sh.build("probes", FULLSCREEN_VS, SH_FS); scene.build("scene", SCENE_VS, L + SCENE_FS); depth.build("depth", DEPTH_VS, DEPTH_FS);
        ao.build("ao", FULLSCREEN_VS, AO_FS); aoBlur.build("ao blur", FULLSCREEN_VS, AOBLUR_FS); vol.build("light shafts", FULLSCREEN_VS, L + VOL_FS); dust.build("dust", L + DUST_VS, DUST_FS); rain.build("rain", RAIN_VS, RAIN_FS);
        res.build("resolve", FULLSCREEN_VS, RESOLVE_FS); down.build("bloom down", FULLSCREEN_VS, DOWN_FS); upP.build("bloom up", FULLSCREEN_VS, UP_FS); expo.build("exposure", FULLSCREEN_VS, EXPO_FS); fin.build("final", FULLSCREEN_VS, N + FINAL_FS); tex.build("textures", FULLSCREEN_VS, N + TEX_FS);
        for (Program* p : { &proxy, &scene, &vol, &dust }) { p->use(); int k = 0; for (const char* n : { "texA", "texN", "decal", "aoMap", "mirror", "env", "sunMap", "topMap", "shR", "shG", "shB", "dep" }) p->i1(n, k++); }
        glGenVertexArrays(1, &evao);
        makeTextures();
        sunT = tex2D(SUNR, SUNR, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); sunF = fboFor(0, sunT);
        topT = tex2D(TOPR, TOPR, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST); topF = fboFor(0, topT);
        int rows = (NX * NY * 2 + COLS - 1) / COLS;     // the atlas holds one slice of probes
        atlasT = tex2D(COLS * 6 * PR, rows * PR, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_NEAREST); atlasD = tex2D(COLS * 6 * PR, rows * PR, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST); atlasF = fboFor(atlasT, atlasD);
        std::vector<float> zero(NX * NY * NZ * 4, 0.f);
        for (int i = 0; i < 3; i++) {
            glGenTextures(1, &shT[i]); glBindTexture(GL_TEXTURE_3D, shT[i]); glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA16F, NX, NY, NZ, 0, GL_RGBA, GL_FLOAT, zero.data());
            for (GLenum w : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R }) glTexParameteri(GL_TEXTURE_3D, w, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            shTmp[i] = tex2D(NX, NY, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_NEAREST);
        }
        glGenFramebuffers(1, &shF); glBindFramebuffer(GL_FRAMEBUFFER, shF); GLenum db[3]; for (int i = 0; i < 3; i++) { glFramebufferTexture2D(GL_FRAMEBUFFER, db[i] = GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, shTmp[i], 0); } glDrawBuffers(3, db);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS); glGenTextures(2, cubeT);
        for (GLuint t : cubeT) { glBindTexture(GL_TEXTURE_CUBE_MAP, t); for (int f = 0; f < 6; f++) glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA16F, CUBE, CUBE, 0, GL_RGBA, GL_FLOAT, nullptr); glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glGenerateMipmap(GL_TEXTURE_CUBE_MAP); }
        cubeD = tex2D(CUBE, CUBE, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT); glGenFramebuffers(1, &cubeF);
        for (int i = 0; i < 2; i++) { expT[i] = tex2D(1, 1, GL_R16F, GL_RED, GL_FLOAT, GL_NEAREST); expF[i] = fboFor(expT[i]); }
        std::vector<vec4> d; for (int i = 0; i < std::max(DUST, RAIN); i++) d.push_back({ hash1(i + .1f), hash1(i + .3f), hash1(i + .6f), hash1(i + .8f) });
        GLuint b; glGenVertexArrays(1, &dvao); glBindVertexArray(dvao); glGenBuffers(1, &b); glBindBuffer(GL_ARRAY_BUFFER, b); glBufferData(GL_ARRAY_BUFFER, d.size() * 16, d.data(), GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, 0, 0, nullptr);
        std::vector<vec4> r; for (int i = 0; i < RAIN; i++) { r.push_back(d[i]); r.push_back(d[i]); }
        glGenVertexArrays(1, &rvao); glBindVertexArray(rvao); glGenBuffers(1, &b); glBindBuffer(GL_ARRAY_BUFFER, b); glBufferData(GL_ARRAY_BUFFER, r.size() * 16, r.data(), GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, 0, 0, nullptr);
        glGenVertexArrays(1, &pvao); glGenBuffers(1, &pvbo); glBindVertexArray(0);
    }
    void makeTextures() {
        const int R = 1024; GLuint f; glGenFramebuffers(1, &f);
        for (GLuint* t : { &texA, &texN }) {
            glGenTextures(1, t); glBindTexture(GL_TEXTURE_2D_ARRAY, *t); glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, t == &texA ? GL_SRGB8_ALPHA8 : GL_RGBA8, R, R, TEXN, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, f); glViewport(0, 0, R, R); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glBindVertexArray(evao); tex.use(); tex.f1("texel", 1.f / R);
        for (int k = 0; k < TEXN; k++) { glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, texA, 0, k); glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, texN, 0, k); GLenum b[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 }; glDrawBuffers(2, b); tex.i1("kind", k); glDrawArrays(GL_TRIANGLES, 0, 3); }
        for (GLuint t : { texA, texN }) { glBindTexture(GL_TEXTURE_2D_ARRAY, t); glGenerateMipmap(GL_TEXTURE_2D_ARRAY); } glDeleteFramebuffers(1, &f);
    }
    // Simplified room for the bounced light: wall batches as they are, furniture as boxes.
    std::vector<std::pair<int, Builder>> shellParts;
    void addShell(const Model& m) { for (auto& p : m.parts) shellParts.push_back({ p.first, p.second }); addModel(m); }
    void buildProxy() {
        std::vector<ProxyV> v; auto col = [&](int m) { const Surface& s = mats[m]; float e = std::max(s.emit.x, std::max(s.emit.y, s.emit.z)); return e > 0 && s.trans <= 0 ? vec4(s.emit / e, 1 + e) : vec4(s.tint * (s.metal > .5f ? .7f : 1.f), 1); };
        for (auto& p : shellParts) { if (mats[p.first].alpha < .99f || mats[p.first].outside) continue; vec4 c = col(p.first); for (uint32_t i : p.second.i) v.push_back({ p.second.v[i].p, p.second.v[i].n, c }); }
        for (auto& b : boxes) { Builder q; q.box(b.c, b.h); mat4 X = T(b.c) * RY(b.yaw) * T(-b.c); q.transform(X); vec4 c = col(b.mat); for (uint32_t i : q.i) v.push_back({ q.v[i].p, q.v[i].n, c }); }
        pcount = (int)v.size(); glBindVertexArray(pvao); glBindBuffer(GL_ARRAY_BUFFER, pvbo); glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(ProxyV), v.data(), GL_STATIC_DRAW);
        for (int i = 0; i < 3; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, i == 2 ? 4 : 3, GL_FLOAT, 0, sizeof(ProxyV), (void*)(size_t)(i * 12)); }
    }
    void relight(int passes = 3) { giLeft = std::max(giLeft, passes * NZ); }

    // ------------------------------------------------------------ frame targets
    GLuint msF = 0, msC = 0, msD = 0, hdrT = 0, hdrF = 0, depT = 0, depF = 0, aoT[2] = {}, aoF[2] = {}, volT = 0, volF = 0, mirT = 0, mirD = 0, mirF = 0; static constexpr int BL = 6; GLuint blT[BL] = {}, blF[BL] = {}; int blW[BL], blH[BL], madeQ = -1, samples = 4;
    void resize(int w, int h) {
        if (w == W && h == H && madeQ == quality) return;
        if (W) { GLuint f[] = { msF, hdrF, depF, aoF[0], aoF[1], volF, mirF }; glDeleteFramebuffers(7, f); glDeleteFramebuffers(BL, blF); GLuint t[] = { hdrT, depT, aoT[0], aoT[1], volT, mirT, mirD }; glDeleteTextures(7, t); glDeleteTextures(BL, blT); glDeleteTextures(1, &msC); glDeleteTextures(1, &msD); }
        W = w; H = h; madeQ = quality; float s = quality == 0 ? .7f : 1; RW = std::max(8, int(w * s)); RH = std::max(8, int(h * s)); int ms = quality == 2 ? 4 : quality == 1 ? 2 : 1; samples = ms;
        glGenFramebuffers(1, &msF); glBindFramebuffer(GL_FRAMEBUFFER, msF); glGenTextures(1, &msC); glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msC); glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, ms, GL_RGBA16F, RW, RH, GL_TRUE); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, msC, 0);
        glGenTextures(1, &msD); glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msD); glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, ms, GL_DEPTH_COMPONENT32F, RW, RH, GL_TRUE); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msD, 0);
        hdrT = tex2D(RW, RH, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_LINEAR, true); hdrF = fboFor(hdrT); depT = tex2D(RW, RH, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST); depF = fboFor(0, depT);
        for (int i = 0; i < 2; i++) { aoT[i] = tex2D(RW, RH, GL_R8, GL_RED, GL_UNSIGNED_BYTE); aoF[i] = fboFor(aoT[i]); }
        volT = tex2D(RW / 2, RH / 2, GL_RGBA16F, GL_RGBA, GL_FLOAT); volF = fboFor(volT); mirT = tex2D(RW / 2, RH / 2, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_LINEAR, true); mirD = tex2D(RW / 2, RH / 2, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT); mirF = fboFor(mirT, mirD);
        for (int i = 0, a = RW / 2, b = RH / 2; i < BL; i++, a = std::max(a / 2, 2), b = std::max(b / 2, 2)) { blW[i] = a; blH[i] = b; blT[i] = tex2D(a, b, GL_RGBA16F, GL_RGBA, GL_FLOAT); blF[i] = fboFor(blT[i]); }
        for (GLuint f : { aoF[0], volF, mirF }) { glBindFramebuffer(GL_FRAMEBUFFER, f); glClearColor(f == aoF[0] ? 1.f : 0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); } firstFrame = true;
    }
    static void M4(const Program& p, const char* n, const mat4& m) { glUniformMatrix4fv(p.u(n), 1, 0, &m[0][0]); }
    static void V3(const Program& p, const char* n, vec3 v) { glUniform3f(p.u(n), v.x, v.y, v.z); }
    void bindT(int unit, GLenum target, GLuint t) { glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(target, t); }
    void skyU(const Program& p) { V3(p, "sunDir", sky.sunDir); V3(p, "sunCol", sky.sunCol); V3(p, "skyTop", sky.top); V3(p, "skyLow", sky.low); p.f1("cloud", sky.cloud); p.f1("night", sky.night); p.f1("skyTime", skyTime); }
    void lightU(const Program& p) {
        p.use(); skyU(p); M4(p, "sunM", sunM); M4(p, "topM", topM); V3(p, "roomMin", roomMin); V3(p, "roomMax", roomMax); p.f1("giOn", 1); p.f1("topY", topY); p.f1("zoneX", zoneX);
        float a[64], b[64], c[64]; int n = std::min<int>(16, (int)lamps.size()); for (int i = 0; i < n; i++) { const Lamp& l = lamps[i]; vec4 q(l.p, l.omni), k(l.col * l.on, 0), h(l.half, 0, 0); memcpy(a + i * 4, &q[0], 16); memcpy(b + i * 4, &k[0], 16); memcpy(c + i * 4, &h[0], 16); }
        p.i1("nLamp", n); if (n) { glUniform4fv(p.u("lampP"), n, a); glUniform4fv(p.u("lampC"), n, b); glUniform4fv(p.u("lampS"), n, c); }
        bindT(0, GL_TEXTURE_2D_ARRAY, texA); bindT(1, GL_TEXTURE_2D_ARRAY, texN); bindT(3, GL_TEXTURE_2D, aoT[0]); bindT(4, GL_TEXTURE_2D, mirT); bindT(5, GL_TEXTURE_CUBE_MAP, cubeT[1 - cubeI]); bindT(6, GL_TEXTURE_2D, sunT); bindT(7, GL_TEXTURE_2D, topT); for (int i = 0; i < 3; i++) bindT(8 + i, GL_TEXTURE_3D, shT[i]); bindT(11, GL_TEXTURE_2D, depT); bindT(2, GL_TEXTURE_2D, mirT);
    }
    void full() { glBindVertexArray(evao); glDrawArrays(GL_TRIANGLES, 0, 3); }
    void drawSky(const mat4& v, const mat4& p) { skyP.use(); skyU(skyP); M4(skyP, "inv", glm::inverse(p * mat4(mat3(v)))); glDisable(GL_DEPTH_TEST); full(); glEnable(GL_DEPTH_TEST); }
    void setMat(const Surface& s, bool mirrorOn) {
        const Program& p = scene; V3(p, "tint", s.tint); V3(p, "emit", s.emit); p.f1("rough", s.rough); p.f1("metal", s.metal); p.f1("uvs", s.uvs); p.f1("bump", s.bump); p.f1("alpha", s.alpha); p.f1("trans", s.trans); p.f1("coat", s.coat); p.i1("layer", s.layer); p.i1("decalMode", s.decalMode); p.f1("outside", s.outside); p.f1("useMirror", mirrorOn && s.mirror);
        if (s.decalMode) bindT(2, GL_TEXTURE_2D, s.decal);
    }
    // pass 0 = depth only for shadows, 1 = depth of the view, 2 = solid colour, 3 = glass
    void drawAll(const Program& p, int pass, bool mirrorPass = false, bool mirrorOn = false) {
        auto ok = [&](int m) { const Surface& s = mats[m]; bool glass = s.alpha < .99f; if (pass == 3) return glass; if (glass) return false; if (mirrorPass && s.mirror) return false; if (pass == 0) return s.cast && !s.outside; if (pass == 1) return s.decalMode != 4; return true; };
        M4(p, "M", mat4(1)); if (pass >= 2) p.f1("hover", 0);
        for (auto& b : stat) if (ok(b.first)) { if (pass >= 2) setMat(mats[b.first], mirrorOn); b.second.draw(); }
        for (Node* n : nodes) if (n->show && (pass || n->cast)) { M4(p, "M", n->X); if (pass >= 2) p.f1("hover", n->hover); for (auto& b : n->parts) if (ok(b.first)) { if (pass >= 2) setMat(mats[b.first], mirrorOn); b.second.draw(); } }
    }
    size_t shadowKey = 0;
    void shadows() {
        size_t k = 0; auto mix = [&](const void* d, size_t n) { const uint32_t* q = (const uint32_t*)d; for (size_t i = 0; i < n / 4; i++) k = k * 1099511628211ull ^ q[i]; }; mix(&sky.sunDir, 12); for (Node* n : nodes) if (n->cast) { mix(&n->X, 64); k = k * 31 + n->show; }
        vec3 c = (roomMin + roomMax) * .5f; float R = glm::length(roomMax - roomMin) * .5f + .6f;
        sunM = glm::ortho(-R, R, -R, R, 0.f, 2 * R) * glm::lookAt(c + sky.sunDir * R, c, std::fabs(sky.sunDir.y) > .98f ? vec3(1, 0, 0) : vec3(0, 1, 0));
        float hx = (roomMax.x - roomMin.x) * .5f, hz = (roomMax.z - roomMin.z) * .5f; topM = glm::ortho(-hx, hx, -hz, hz, 0.f, topY + .02f) * glm::lookAt(vec3(c.x, topY, c.z), vec3(c.x, 0, c.z), vec3(0, 0, -1));
        if (k == shadowKey) return; shadowKey = k;
        glEnable(GL_DEPTH_TEST); glDepthMask(1); depth.use(); glBindFramebuffer(GL_FRAMEBUFFER, sunF); glViewport(0, 0, SUNR, SUNR); glClear(GL_DEPTH_BUFFER_BIT); M4(depth, "VP", sunM); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2); drawAll(depth, 0); glDisable(GL_POLYGON_OFFSET_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, topF); glViewport(0, 0, TOPR, TOPR); glClear(GL_DEPTH_BUFFER_BIT); M4(depth, "VP", topM); drawAll(depth, 0);
    }
    static mat4 faceView(int f, vec3 p) { static const vec3 D[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } }, U[6] = { { 0, -1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, -1, 0 }, { 0, -1, 0 } }; return glm::lookAt(p, p + D[f], U[f]); }
    void probes() {
        if (giLeft <= 0) return; giLeft--; mat4 pr = glm::perspective(glm::radians(90.f), 1.f, .03f, 60.f);
        glBindFramebuffer(GL_FRAMEBUFFER, atlasF); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); vec3 in(.16f);
        std::vector<mat4> vs(NX * NY * 6); std::vector<vec3> ps(NX * NY);
        for (int i = 0; i < NX * NY; i++) { vec3 f(i % NX / (float)(NX - 1), i / NX / (float)(NY - 1), slice / (float)(NZ - 1)); ps[i] = glm::clamp(roomMin + (roomMax - roomMin) * f, roomMin + in, roomMax - in); for (int k = 0; k < 6; k++) vs[i * 6 + k] = faceView(k, ps[i]); }
        auto view = [&](int i, int k) { glViewport((i % COLS) * 6 * PR + k * PR, (i / COLS) * PR, PR, PR); };
        skyP.use(); skyU(skyP); V3(skyP, "skyTop", sky.top * skyOpen); V3(skyP, "skyLow", sky.low * skyOpen); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glBindVertexArray(evao); for (int i = 0; i < NX * NY; i++) for (int k = 0; k < 6; k++) { view(i, k); M4(skyP, "inv", glm::inverse(pr * mat4(mat3(vs[k])))); glDrawArrays(GL_TRIANGLES, 0, 3); }
        glEnable(GL_DEPTH_TEST); lightU(proxy); proxy.f1("showLamps", 0); glBindVertexArray(pvao); for (int i = 0; i < NX * NY; i++) { V3(proxy, "eye", ps[i]); for (int k = 0; k < 6; k++) { view(i, k); M4(proxy, "VP", pr * vs[i * 6 + k]); glDrawArrays(GL_TRIANGLES, 0, pcount); } }
        // The atlas only holds this slice, so the shader is told the slice index for the fetch of old values only.
        glBindFramebuffer(GL_FRAMEBUFFER, shF); glViewport(0, 0, NX, NY); glDisable(GL_DEPTH_TEST); sh.use(); sh.tex("atlas", 0, atlasT); sh.tex("pR", 1, shT[0], GL_TEXTURE_3D); sh.tex("pG", 2, shT[1], GL_TEXTURE_3D); sh.tex("pB", 3, shT[2], GL_TEXTURE_3D); sh.i1("slice", slice); sh.i1("res", PR); sh.i1("nx", NX); sh.i1("ny", NY); sh.f1("keep", envFull ? 0.f : .25f); full();
        for (int i = 0; i < 3; i++) { glReadBuffer(GL_COLOR_ATTACHMENT0 + i); bindT(0, GL_TEXTURE_3D, shT[i]); glCopyTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, slice, 0, 0, NX, NY); } glReadBuffer(GL_COLOR_ATTACHMENT0);
        slice = (slice + 1) % NZ;
    }
    void camU(const Program& p, const mat4& vp, vec3 eye, vec4 clip, int w, int h, bool useAO) { M4(p, "VP", vp); V3(p, "eye", eye); V3(p, "envPos", envPos); glUniform4fv(p.u("clip"), 1, &clip[0]); p.f2("res", (float)w, (float)h); p.f1("useAO", useAO); }
    void cube(int f) {
        glBindFramebuffer(GL_FRAMEBUFFER, cubeF); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, cubeT[cubeI], 0); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, cubeD, 0);
        glViewport(0, 0, CUBE, CUBE); glClear(GL_DEPTH_BUFFER_BIT); mat4 v = faceView(f, envPos), p = glm::perspective(glm::radians(90.f), 1.f, .08f, 120.f); glDisable(GL_BLEND); drawSky(v, p); lightU(scene); camU(scene, p * v, envPos, vec4(0, 0, 0, 1), CUBE, CUBE, false); drawAll(scene, 2);
        if (f == 5) { glBindTexture(GL_TEXTURE_CUBE_MAP, cubeT[cubeI]); glGenerateMipmap(GL_TEXTURE_CUBE_MAP); cubeI = 1 - cubeI; }
    }
    void settle() { envFull = true; for (int k = 0; k < 5; k++) { for (int i = 0; i < NZ; i++) { giLeft = 1; probes(); } envFull = false; } for (int k = 0; k < 2; k++) for (int f = 0; f < 6; f++) cube(f); giLeft = 0; firstFrame = true; }   // used at start-up

    // ------------------------------------------------------------ one frame into `rt`
    void render(const MsaaTarget& rt, const Cam& c, float step) {
        cam = c; dt = step; skyTime += step; resize(rt.w, rt.h);
        vec3 d = cam.dir(), up = glm::normalize(vec3(0, 1, 0) + glm::normalize(glm::cross(d, vec3(0, 1, 0))) * std::tan(glm::radians(cam.roll))); V = glm::lookAt(cam.p, cam.p + d, up); P = glm::perspective(glm::radians(cam.fov), RW / (float)RH, .05f, 220.f); VP = P * V;
        glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDepthFunc(GL_LEQUAL); shadows(); if (giLeft > 0) { probes(); if (quality) probes(); cube(face); face = (face + 1) % 6; } else if (face) { cube(face); face = (face + 1) % 6; }
        glEnable(GL_CLIP_DISTANCE0);
        if (quality) {                                              // the floor as a mirror: the room drawn upside down
            mat4 F = V * S3({ 1, -1, 1 }); glBindFramebuffer(GL_FRAMEBUFFER, mirF); glViewport(0, 0, RW / 2, RH / 2); glClear(GL_DEPTH_BUFFER_BIT); drawSky(F, P); lightU(scene); bindT(4, GL_TEXTURE_2D, hdrT); camU(scene, P * F, vec3(cam.p.x, -cam.p.y, cam.p.z), vec4(0, 1, 0, -.004f), RW / 2, RH / 2, false); drawAll(scene, 2, true); bindT(4, GL_TEXTURE_2D, mirT); glGenerateMipmap(GL_TEXTURE_2D);
        }
        glDisable(GL_CLIP_DISTANCE0); glEnable(GL_DEPTH_TEST); glBindFramebuffer(GL_FRAMEBUFFER, depF); glViewport(0, 0, RW, RH); glClear(GL_DEPTH_BUFFER_BIT); depth.use(); M4(depth, "VP", VP); drawAll(depth, 1);
        if (quality) {
            glDisable(GL_DEPTH_TEST); glBindFramebuffer(GL_FRAMEBUFFER, aoF[1]); ao.use(); ao.tex("dep", 0, depT); M4(ao, "P", P); M4(ao, "iP", glm::inverse(P)); ao.f2("res", (float)RW, (float)RH); full();
            glBindFramebuffer(GL_FRAMEBUFFER, aoF[0]); aoBlur.use(); aoBlur.tex("ao", 0, aoT[1]); aoBlur.tex("dep", 1, depT); aoBlur.f2("res", (float)RW, (float)RH); full();
        }
        glBindFramebuffer(GL_FRAMEBUFFER, msF); glViewport(0, 0, RW, RH); glClear(GL_DEPTH_BUFFER_BIT); drawSky(V, P); lightU(scene); camU(scene, VP, cam.p, vec4(0, 0, 0, 1), RW, RH, quality > 0); drawAll(scene, 2, false, quality > 0);
        glEnable(GL_BLEND); glDepthMask(0);
        if (rainK > 0) { glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); rain.use(); M4(rain, "VP", VP); rain.f1("t", skyTime); V3(rain, "org", { roomMax.x + .45f, 0, (roomMin.z + roomMax.z) / 2 }); V3(rain, "c", sky.low * 1.1f + vec3(.02f)); glBindVertexArray(rvao); glLineWidth(1); glDrawArrays(GL_LINES, 0, int(RAIN * rainK) * 2); scene.use(); lightU(scene); }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawAll(scene, 3);
        if (sky.sunCol.x + sky.sunCol.z > .02f && quality) { glBlendFunc(GL_ONE, GL_ONE); glEnable(GL_PROGRAM_POINT_SIZE); lightU(dust); M4(dust, "VP", VP); V3(dust, "eye", cam.p); dust.f1("px", RH * P[1][1] * .5f); glBindVertexArray(dvao); glDrawArrays(GL_POINTS, 0, DUST); }
        glDepthMask(1); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, hdrF); glViewport(0, 0, RW, RH); res.use(); res.tex("t", 12, msC, GL_TEXTURE_2D_MULTISAMPLE); res.i1("n", samples); full(); bindT(0, GL_TEXTURE_2D, hdrT); glGenerateMipmap(GL_TEXTURE_2D);
        glBindFramebuffer(GL_FRAMEBUFFER, volF); glViewport(0, 0, RW / 2, RH / 2); if (quality) { lightU(vol); M4(vol, "inv", glm::inverse(VP)); V3(vol, "eye", cam.p); vol.f1("dens", dustDens); full(); } else { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
        down.use(); for (int i = 0; i < BL; i++) { glBindFramebuffer(GL_FRAMEBUFFER, blF[i]); glViewport(0, 0, blW[i], blH[i]); down.tex("t", 0, i ? blT[i - 1] : hdrT); down.f2("px", 1.f / (i ? blW[i - 1] : RW), 1.f / (i ? blH[i - 1] : RH)); down.f1("cut", i == 0); full(); }
        upP.use(); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); for (int i = BL - 1; i > 0; i--) { glBindFramebuffer(GL_FRAMEBUFFER, blF[i - 1]); glViewport(0, 0, blW[i - 1], blH[i - 1]); upP.tex("t", 0, blT[i]); upP.f2("px", 1.f / blW[i], 1.f / blH[i]); full(); } glDisable(GL_BLEND);
        expI = 1 - expI; glBindFramebuffer(GL_FRAMEBUFFER, expF[expI]); glViewport(0, 0, 1, 1); expo.use(); expo.tex("t", 0, hdrT); expo.tex("last", 1, expT[1 - expI]); expo.f1("k", 1 - std::exp(-step * 1.8f)); expo.f1("first", firstFrame); full(); firstFrame = false;
        rt.bind(); fin.use(); fin.tex("t", 0, hdrT); fin.tex("bloom", 1, blT[0]); fin.tex("vol", 2, volT); fin.tex("expo", 3, expT[expI]); fin.f1("ev", ev); V3(fin, "wb", wb); fin.f1("bloomK", .045f); fin.f1("time", skyTime); fin.f1("vig", .55f); fin.f1("sat", sat); fin.f2("res", (float)W, (float)H); full(); glActiveTexture(GL_TEXTURE0);
    }
};

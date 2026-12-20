// Task 6 - Interactive solar system: procedural planets, rings, moon, asteroid belt,
// comet, HDR glow, real orbital periods, labels, planet info and a follow camera.
#include "app3d.h"
#include "planets.h"

struct SolarApp : App3D {
    Program planet, sun, ring, sky, rock, line, glow, atmo, bright, blur, comp; Mesh ball, ringMesh, rockMesh; GLuint lvao = 0, lvbo = 0, inst = 0, empty = 0;
    GLuint hfbo = 0, hcol = 0, hdep = 0, rfbo = 0, rtex = 0, bfbo[2] = {}, btex[2] = {}; int hw = 0, hh = 0;
    double days = 1500; float speed = 6, day = 0; bool paths = true, labels = true, belt = true, light = false, facts = true, realTime = false; int focus = 0; static constexpr int ROCKS = 2600; mat4 V, P; vec3 eye; float cardH = 0; bool fast = false;

    static const char* VS() { return R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 t; uniform mat4 M,V,P; uniform mat3 N; out vec3 wp,wn,op; out vec2 uv;
void main(){ vec4 w=M*vec4(p,1); wp=w.xyz; op=p; uv=t; wn=N*n; gl_Position=P*V*w; })"; }
    void init() override {
        std::string H_ = std::string("#version 330 core\n") + NOISE, FS = "#version 330 core\nout vec2 uv; void main(){ uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(uv*2.0-1.0,0.0,1.0); }";
        planet.build("planet", VS(), H_ + PLANET_FS);
        sun.build("sun", VS(), H_ + R"(in vec3 wp,wn,op; out vec4 o; uniform vec3 eye; uniform float time,bright;
void main(){ vec3 p=normalize(op); float t=time*0.10; vec3 q=p*4.0; vec3 w=vec3(fbm(q+t,5),fbm(q+5.0-t,5),fbm(q+9.0+t*0.5,5)); float a=fbm(q*1.2+2.6*w,6), g=fbm(p*26.0+w*3.0+t,4);
 float k=smoothstep(0.25,0.72,a)*0.75+g*0.35; vec3 c=mix(vec3(0.75,0.10,0.01),vec3(1.0,0.46,0.06),smoothstep(0.15,0.55,k)); c=mix(c,vec3(1.0,0.90,0.52),smoothstep(0.55,0.92,k));
 float spot=smoothstep(0.70,0.76,fbm(p*2.6+3.0+t*0.1,5)); c*=1.0-0.7*spot; float m=max(dot(normalize(wn),normalize(eye-wp)),0.0); c*=0.50+0.75*sqrt(m); o=vec4(c*mix(2.3,1.3,bright),1); })");
        ring.build("ring", VS(), H_ + R"(in vec3 wp,wn,op; in vec2 uv; out vec4 o; uniform vec3 center,eye,sunPos; uniform float pr,bright; uniform int style;
void main(){ float r=uv.x; vec3 L=normalize(sunPos-wp); vec3 m=center-wp; float t=dot(m,L), q=length(m-L*t); float sh=t>0.0?smoothstep(pr*0.97,pr*1.03,q):1.0;
 float a; vec3 c; if(style==0){ float d=fbm(vec3(r*42.0,1.0,2.0),5); a=0.25+1.0*d; a*=smoothstep(0.0,0.04,r)*smoothstep(1.0,0.985,r); a*=mix(0.30,1.0,smoothstep(0.20,0.27,r)); a*=1.0-0.93*smoothstep(0.665,0.675,r)*smoothstep(0.735,0.725,r); a*=1.0-0.7*smoothstep(0.925,0.93,r)*smoothstep(0.945,0.94,r);
   c=mix(vec3(0.46,0.37,0.27),vec3(0.93,0.84,0.66),fbm(vec3(r*17.0,5.0,1.0),4)*1.35); }
 else { a=0.0; for(int i=0;i<4;i++){ float k=0.25+0.24*float(i); a+=smoothstep(0.020,0.0,abs(r-k)); } a*=0.35; c=vec3(0.55,0.62,0.66); }
 float f=abs(dot(normalize(wn),L)); o=vec4(c*((0.55+0.9*f)*sh*0.85+mix(0.01,0.5,bright)),clamp(a,0.0,0.96)); })");
        sky.build("sky", FS, H_ + R"(in vec2 uv; out vec4 o; uniform mat4 inv; uniform float bright;
float stars(vec3 d,float s,float th){ vec3 p=d*s, i=floor(p), f=fract(p)-0.5; float h=hash(i); if(h<th) return 0.0; vec3 j=vec3(hash(i+1.3),hash(i+2.7),hash(i+4.1))-0.5; return smoothstep(0.16,0.0,length(f-j*0.6))*(h-th)/(1.0-th); }
void main(){ vec4 q=inv*vec4(uv*2.0-1.0,1,1); vec3 d=normalize(q.xyz); if(bright>0.5){ o=vec4(mix(vec3(1.5,1.9,2.4),vec3(3.2,3.6,4.0),uv.y),1); return; }
 float s=stars(d,90.0,0.955)*0.9+stars(d,170.0,0.95)*0.6+stars(d,45.0,0.985)*2.4; vec3 tint=mix(vec3(0.65,0.78,1.0),vec3(1.0,0.82,0.62),hash(floor(d*90.0)+8.0));
 vec3 ax=normalize(vec3(0.35,0.85,0.40)); float b=dot(d,ax); float band=exp(-b*b*14.0); float n=fbm(d*4.0+2.0,6), dust=smoothstep(0.45,0.70,fbm(d*6.0+8.0,6))*exp(-b*b*60.0);
 vec3 c=band*n*n*vec3(0.18,0.17,0.23)*1.1*(1.0-0.75*dust)+band*pow(n,4.0)*vec3(0.36,0.20,0.15); c+=pow(fbm(d*2.2+20.0,5),5.0)*vec3(0.08,0.16,0.42); s+=band*stars(d,260.0,0.90)*0.55; o=vec4(c*0.55+s*tint+vec3(0.0015,0.002,0.004),1); })");
        rock.build("rock", R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=3) in vec4 a; layout(location=4) in vec4 b; uniform mat4 V,P; uniform float t; out vec3 wp,wn; out float s;
mat3 rot(vec3 k,float g){ float c=cos(g),q=sin(g); vec3 u=k*(1.0-c); return mat3(u.x*k.x+c,u.x*k.y+k.z*q,u.x*k.z-k.y*q,u.x*k.y-k.z*q,u.y*k.y+c,u.y*k.z+k.x*q,u.x*k.z+k.y*q,u.y*k.z-k.x*q,u.z*k.z+c); }
void main(){ float g=a.y+t*pow(9.2/a.x,1.5); mat3 R=rot(normalize(b.xyz),t*b.w*40.0+a.y*9.0); vec3 c=vec3(a.x*cos(g),a.z,-a.x*sin(g)); wp=c+R*(p*vec3(1.0,0.7,0.85))*a.w; wn=R*n; s=fract(a.y*17.0); gl_Position=P*V*vec4(wp,1); })",
            "#version 330 core\nin vec3 wp,wn; in float s; out vec4 o; uniform float bright; void main(){ float d=max(dot(normalize(wn),normalize(-wp)),0.0); o=vec4(mix(vec3(0.30,0.26,0.22),vec3(0.50,0.45,0.40),s)*(d*1.6+mix(0.02,0.5,bright)),1); }");
        line.build("line", "#version 330 core\nlayout(location=0) in vec4 p; uniform mat4 VP; out float a; void main(){ a=p.w; gl_Position=VP*vec4(p.xyz,1); }", "#version 330 core\nin float a; uniform vec4 c; out vec4 o; void main(){ o=vec4(c.rgb,c.a*a); }");
        glow.build("glow", "#version 330 core\nuniform mat4 V,P; uniform vec3 c; uniform float r; out vec2 q; void main(){ q=vec2((gl_VertexID&1)*2-1,(gl_VertexID&2)-1); vec4 v=V*vec4(c,1); v.xy+=q*r; gl_Position=P*v; }",
            H_ + "in vec2 q; out vec4 o; uniform vec3 col; uniform float core,time; void main(){ float r=length(q); if(r>1.0) discard; float a=atan(q.y,q.x); float ray=0.75+0.5*fbm(vec3(cos(a)*2.2,sin(a)*2.2,time*0.10),4); float g=pow(max(1.0-r,0.0),3.2)*ray+0.35*pow(max(1.0-r,0.0),9.0); o=vec4(col*g*smoothstep(core*0.85,core*1.02,r),1); }");
        atmo.build("atmo", VS(), "#version 330 core\nin vec3 wp,wn; out vec4 o; uniform vec3 eye,col,sunPos; void main(){ vec3 n=normalize(wn),v=normalize(eye-wp),l=normalize(sunPos-wp); float f=max(dot(-n,v),0.0); float g=pow(f*1.9,2.6)*smoothstep(-0.35,0.45,dot(n,l)); o=vec4(col*g,1); }");
        bright.build("bright", FS, "#version 330 core\nin vec2 uv; out vec4 o; uniform sampler2D t; void main(){ vec3 c=texture(t,uv).rgb; float l=max(c.r,max(c.g,c.b)); o=vec4(min(c,vec3(6.0))*smoothstep(1.15,2.0,l),1); }");
        blur.build("blur", FS, "#version 330 core\nin vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 d; void main(){ vec3 s=vec3(0); float w=0.0; for(int i=-12;i<=12;i++){ float g=exp(-float(i*i)/58.0); s+=texture(t,uv+d*float(i)).rgb*g; w+=g; } o=vec4(s/w,1); }");
        comp.build("comp", FS, "#version 330 core\nin vec2 uv; out vec4 o; uniform sampler2D t,b; uniform float bright; void main(){ vec3 c=texture(t,uv).rgb; c+=texture(b,uv).rgb*mix(0.55,0.0,bright); if(bright<0.5){ vec2 q=uv-0.5; c*=1.0-0.45*dot(q,q); } c=c*(2.51*c+0.03)/(c*(2.43*c+0.59)+0.14); o=vec4(pow(clamp(c,0.0,1.0),vec3(1.0/2.2)),1); }");
        Builder b; b.sphere({ 0, 0, 0 }, 1, 128, 64); ball = b.mesh();
        Builder r; r.grid(256, 1, [](float u, float v) { float a = 2 * PI * u, q = 1 + v; return Vtx{ { q * std::cos(a), 0, -q * std::sin(a) }, { 0, 1, 0 }, { v, u } }; }); ringMesh = r.mesh();
        Builder k; k.sphere({ 0, 0, 0 }, 1, 8, 5); for (auto& v : k.v) { float n = 1 + .35f * std::sin(v.p.x * 5 + v.p.y * 3) * std::cos(v.p.z * 4); v.p *= n; } rockMesh = k.mesh();
        std::vector<vec4> d; unsigned s = 7; auto rnd = [&] { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; };
        for (int i = 0; i < ROCKS; i++) { float g = (rnd() + rnd() + rnd()) / 3; d.push_back({ 12.9f + g * 2.1f, rnd() * 2 * PI, (rnd() + rnd() - 1) * .38f, .012f + .05f * std::pow(rnd(), 5.f) }); d.push_back({ rnd() - .5f, rnd() - .5f, rnd() - .5f, rnd() }); }
        glBindVertexArray(rockMesh.vao); glGenBuffers(1, &inst); glBindBuffer(GL_ARRAY_BUFFER, inst); glBufferData(GL_ARRAY_BUFFER, d.size() * 16, d.data(), GL_STATIC_DRAW);
        for (int i = 0; i < 2; i++) { glEnableVertexAttribArray(3 + i); glVertexAttribPointer(3 + i, 4, GL_FLOAT, 0, 32, (void*)(size_t)(i * 16)); glVertexAttribDivisor(3 + i, 1); }
        glGenVertexArrays(1, &lvao); glGenBuffers(1, &lvbo); glGenVertexArrays(1, &empty);
        cam.yaw = 25; cam.pitch = 24; cam.dist = 52; cam.minD = 1.2f; cam.maxD = 130;
    }
    // Compressed speed for far planets keeps them visibly moving; "Real periods" turns that off.
    double angle(int i) const { const Body& b = BODIES[i]; double T = b.period; if (!realTime && T > 700) T = 700 * std::pow(T / 700, .55); return 2 * 3.14159265358979 * (days / T + i * .37); }
    mat4 tiltM(int i) const { return glm::rotate(mat4(1), glm::radians(BODIES[i].tilt), vec3(0, 0, 1)); }
    vec3 pos(int i) const { if (!i) return vec3(0); const Body& b = BODIES[i]; float a = (float)std::fmod(angle(i), 6.283185307), k = glm::radians(b.incl); vec3 p(b.orbit * std::cos(a), 0, -b.orbit * std::sin(a)); return { p.x, p.z * -std::sin(k), p.z * std::cos(k) }; }
    vec3 moonPos() const { float a = (float)std::fmod(days / 27.32 * 2 * 3.14159265, 6.283185307), k = glm::radians(5.1f); return pos(3) + 1.25f * vec3(std::cos(a), std::sin(a) * std::sin(k), -std::sin(a) * std::cos(k)); }
    vec3 cometPos(double d) const { double M = std::fmod(d / 2200 * 2 * 3.14159265, 6.283185307), E = M, e = .83; for (int i = 0; i < 12; i++) E = E - (E - e * std::sin(E) - M) / (1 - e * std::cos(E)); float a = 19; float x = a * float(std::cos(E) - e), z = a * float(std::sqrt(1 - e * e) * std::sin(E)); mat4 R = glm::rotate(mat4(1), .9f, vec3(0, 1, 0)) * glm::rotate(mat4(1), .32f, vec3(1, 0, 0)); return vec3(R * vec4(x, 0, z, 1)); }
    void select(int i) { focus = i; static const float D[] = { 52, 2.6f, 3.6f, 4.2f, 3.2f, 9, 9.5f, 6, 6 }; cam.dist = D[i]; if (i) { vec3 p = pos(i); cam.yaw = glm::degrees(std::atan2(-p.x, -p.z)) + 48; float y = cam.yaw - cam.sYaw; cam.sYaw += 360 * std::round(y / 360); cam.pitch = 14; } else cam.pitch = 24; cam.minD = i ? BODIES[i].radius * 1.6f : 4.2f; }
    void update(float dt) override { days += dt * speed * 10; cam.target = pos(focus); if (focus && glm::length(cam.sTarget - cam.target) < BODIES[focus].radius * 3) cam.sTarget = cam.target; }
    void key(int k) override {
        if (k >= GLFW_KEY_0 && k <= GLFW_KEY_8) select(k - GLFW_KEY_0); if (k == GLFW_KEY_O) paths = !paths; if (k == GLFW_KEY_L) labels = !labels; if (k == GLFW_KEY_B) light = !light; if (k == GLFW_KEY_A) belt = !belt; if (k == GLFW_KEY_T) realTime = !realTime; if (k == GLFW_KEY_I) facts = !facts; if (k == GLFW_KEY_R) { select(0); cam.yaw = 25; }
    }
    void demo(float t) override {
        static int step = -1; static const int who[] = { 0, 3, 6, 5, 4, 0 }; int s = t < 6 ? 0 : t < 11 ? 1 : t < 16 ? 2 : t < 21 ? 3 : t < 25 ? 4 : 5;
        if (s != step) { step = s; select(who[s]); } speed = s == 0 || s == 5 ? 5.f : .16f; cam.yaw += s ? .22f : .12f; if (s == 5) cam.pitch = 48; light = t > 28.5f && t < 31;
    }
    void size() {
        if (hw == W && hh == H) return; if (hfbo) { glDeleteFramebuffers(1, &hfbo); glDeleteFramebuffers(1, &rfbo); glDeleteFramebuffers(2, bfbo); glDeleteRenderbuffers(1, &hcol); glDeleteRenderbuffers(1, &hdep); glDeleteTextures(1, &rtex); glDeleteTextures(2, btex); }
        hw = W; hh = H; glGenFramebuffers(1, &hfbo); glBindFramebuffer(GL_FRAMEBUFFER, hfbo); glGenRenderbuffers(1, &hcol); glBindRenderbuffer(GL_RENDERBUFFER, hcol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, W, H); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, hcol);
        glGenRenderbuffers(1, &hdep); glBindRenderbuffer(GL_RENDERBUFFER, hdep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT32F, W, H); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, hdep);
        auto T = [](GLuint& f, GLuint& t, int w, int h) { glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr); for (auto p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri(GL_TEXTURE_2D, p, GL_LINEAR); for (auto p : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) glTexParameteri(GL_TEXTURE_2D, p, GL_CLAMP_TO_EDGE); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0); };
        T(rfbo, rtex, W, H); T(bfbo[0], btex[0], W / 4, H / 4); T(bfbo[1], btex[1], W / 4, H / 4);
    }
    void body(const Program& p, const mat4& M, const Mesh& m) { p.use(); mat3 N = glm::transpose(glm::inverse(mat3(M))); glUniformMatrix4fv(p.u("M"), 1, 0, &M[0][0]); glUniformMatrix3fv(p.u("N"), 1, 0, &N[0][0]); glUniformMatrix4fv(p.u("V"), 1, 0, &V[0][0]); glUniformMatrix4fv(p.u("P"), 1, 0, &P[0][0]); p.f3("eye", eye.x, eye.y, eye.z); p.f3("sunPos", 0, 0, 0); p.f1("time", time); p.f1("bright", light); m.draw(); }
    void strip(const std::vector<vec4>& v, RGBA c, float w) { mat4 VP = P * V; line.use(); glUniformMatrix4fv(line.u("VP"), 1, 0, &VP[0][0]); line.f4("c", c.r, c.g, c.b, c.a); glBindVertexArray(lvao); glBindBuffer(GL_ARRAY_BUFFER, lvbo); glBufferData(GL_ARRAY_BUFFER, v.size() * 16, v.data(), GL_STREAM_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, GL_FLOAT, 0, 16, nullptr); glLineWidth(w); glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)v.size()); }
    void halo(vec3 c, float r, float core, vec3 col) { glow.use(); glUniformMatrix4fv(glow.u("V"), 1, 0, &V[0][0]); glUniformMatrix4fv(glow.u("P"), 1, 0, &P[0][0]); glow.f3("c", c.x, c.y, c.z); glow.f1("r", r); glow.f1("core", core); glow.f1("time", time); glow.f3("col", col.x, col.y, col.z); glBindVertexArray(empty); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    void drawPlanet(int i) {
        const Body& b = BODIES[i]; vec3 c = pos(i); mat4 T = glm::translate(mat4(1), c) * tiltM(i); float spin = (float)std::fmod(days * 24 / b.day * (speed > 1 ? .02 : .35), 1.0) * 2 * PI;
        planet.use(); RGBA t = rgb(b.tint); planet.f3("tint", t.r, t.g, t.b); planet.i1("kind", b.kind); bool rg = i == 6; vec3 n = vec3(tiltM(i) * vec4(0, 1, 0, 0));
        planet.f1("ringIn", rg ? b.radius * 1.28f : 0); planet.f1("ringOut", rg ? b.radius * 2.35f : 0); planet.f3("ringN", n.x, n.y, n.z); planet.f3("center", c.x, c.y, c.z); vec3 m = moonPos(); planet.f4("moon", m.x, m.y, m.z, i == 3 ? .17f : 0);
        body(planet, T * glm::rotate(mat4(1), spin, vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(b.radius, b.radius * (i == 6 ? .93f : i == 5 ? .95f : 1), b.radius)), ball);
        if (i == 3) { vec3 e = moonPos() - c; planet.i1("kind", 9); planet.f4("moon", c.x, c.y, c.z, b.radius * .9f); planet.f1("ringOut", 0); body(planet, glm::translate(mat4(1), c + e) * glm::rotate(mat4(1), std::atan2(-e.z, e.x), vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(.17f)), ball); }
    }
    void draw() override {
        size(); V = cam.view(); P = glm::perspective(glm::radians(cam.fov), W / (float)H, .08f, 400.f); eye = cam.eye(); glBindFramebuffer(GL_FRAMEBUFFER, hfbo); glViewport(0, 0, W, H); glClear(GL_DEPTH_BUFFER_BIT); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
        mat4 inv = glm::inverse(P * mat4(mat3(V))); sky.use(); glUniformMatrix4fv(sky.u("inv"), 1, 0, &inv[0][0]); sky.f1("bright", light); glBindVertexArray(empty); glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); body(sun, tiltM(0) * glm::rotate(mat4(1), time * .03f, vec3(0, 1, 0)) * glm::scale(mat4(1), vec3(BODIES[0].radius)), ball); for (int i = 1; i < NB; i++) drawPlanet(i);
        if (belt) { rock.use(); glUniformMatrix4fv(rock.u("V"), 1, 0, &V[0][0]); glUniformMatrix4fv(rock.u("P"), 1, 0, &P[0][0]); rock.f1("t", (float)std::fmod(days / 365.26 * 2 * 3.14159265, 6283.1853)); rock.f1("bright", light); glBindVertexArray(rockMesh.vao); glDrawElementsInstanced(GL_TRIANGLES, rockMesh.count, GL_UNSIGNED_INT, nullptr, ROCKS); }
        vec3 cm = cometPos(days); planet.use(); planet.i1("kind", 9); planet.f1("ringOut", 0); planet.f4("moon", 0, 0, 0, 0); body(planet, glm::translate(mat4(1), cm) * glm::scale(mat4(1), vec3(.11f)), ball);
        glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(0);
        if (paths) for (int i = 1; i < NB; i++) {
            if (focus == i) continue;                    // the line would run straight through the view
            const Body& b = BODIES[i]; std::vector<vec4> v; double a0 = angle(i); float k = glm::radians(b.incl); for (int j = 0; j <= 256; j++) { float a = float(std::fmod(a0, 6.283185307)) - j * 2 * PI / 256; vec3 p(b.orbit * std::cos(a), 0, -b.orbit * std::sin(a)); v.push_back({ p.x, -p.z * std::sin(k), p.z * std::cos(k), light ? 1.f : .30f + .9f * std::pow(1 - j / 256.f, 3.f) }); }
            RGBA c = light ? rgb(0x50657a, .7f) : mixc(rgb(b.tint), rgb(0x9fb6d0), .45f); if (!light) { c.a = .55f; c.r *= .5f; c.g *= .5f; c.b *= .5f; } strip(v, c, i == focus ? 2.4f : 1.5f); }
        // Rings: Saturn, and the thin rings of Uranus.
        for (int i : { 6, 7 }) { const Body& b = BODIES[i]; vec3 c = pos(i); float in = b.radius * (i == 6 ? 1.28f : 1.55f), out = b.radius * (i == 6 ? 2.35f : 2.05f); ring.use(); ring.f3("center", c.x, c.y, c.z); ring.f1("pr", b.radius); ring.i1("style", i - 6);
            std::vector<Vtx> v; std::vector<uint32_t> id; static Mesh rm[2]; if (!rm[i - 6].vao) { Builder g; g.grid(256, 1, [&](float u, float w) { float a = 2 * PI * u, q = in + (out - in) * w; return Vtx{ { q * std::cos(a), 0, -q * std::sin(a) }, { 0, 1, 0 }, { w, u } }; }); rm[i - 6] = g.mesh(); } body(ring, glm::translate(mat4(1), c) * tiltM(i), rm[i - 6]); }
        if (!light) {
            glBlendFunc(GL_ONE, GL_ONE); halo({ 0, 0, 0 }, 11, 3.f / 11, { 1.3f, .52f, .14f });
            glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); for (auto& a : std::vector<std::pair<int, vec3>>{ { 2, { .5f, .4f, .2f } }, { 3, { .18f, .42f, 1 } }, { 7, { .2f, .45f, .5f } }, { 8, { .1f, .2f, .7f } } }) { atmo.use(); atmo.f3("col", a.second.x, a.second.y, a.second.z); body(atmo, glm::translate(mat4(1), pos(a.first)) * glm::scale(mat4(1), vec3(BODIES[a.first].radius * 1.045f)), ball); } glCullFace(GL_BACK); glDisable(GL_CULL_FACE);
            float act = std::clamp(9.f / glm::length(cm), .25f, 1.6f); halo(cm, .55f * act, .02f, vec3(.35f, .65f, .9f)); vec3 aw = glm::normalize(cm); // the tail always points away from the Sun
            for (int s = 0; s < 14; s++) { std::vector<vec4> v; vec3 sd = glm::normalize(glm::cross(aw, vec3(0, 1, 0))), up = glm::cross(sd, aw); float g = s * 2.4f; vec3 off = (sd * std::cos(g) + up * std::sin(g)) * (.011f * s); for (int j = 0; j <= 24; j++) { float u = j / 24.f; v.push_back(vec4(cm + aw * u * 5.f * act + off * (1 + u * 4) * .5f, std::pow(1 - u, 2.f))); } strip(v, { .16f, .30f, .45f, .5f }, 2); }
        }
        glDepthMask(1); glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, hfbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rfbo); glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindVertexArray(empty); glViewport(0, 0, W / 4, H / 4); glBindFramebuffer(GL_FRAMEBUFFER, bfbo[0]); bright.use(); bright.tex("t", 0, rtex); glDrawArrays(GL_TRIANGLES, 0, 3);
        blur.use(); for (int i = 0; i < 4; i++) { glBindFramebuffer(GL_FRAMEBUFFER, bfbo[1 - i % 2]); blur.tex("t", 0, btex[i % 2]); float k = i < 2 ? 1.f : 2.4f; blur.f2("d", i % 2 ? 0 : k * 4 / W, i % 2 ? k * 4 / H : 0); glDrawArrays(GL_TRIANGLES, 0, 3); }
        rt.bind(); comp.use(); comp.tex("t", 0, rtex); comp.tex("b", 1, btex[0]); comp.f1("bright", light); glDrawArrays(GL_TRIANGLES, 0, 3); glActiveTexture(GL_TEXTURE0);
        ui.begin(W, H); hud(); drawToast(); ui.end();
    }
    void hud() {
        RGBA ink = light ? rgb(0x14202e) : rgb(0xeef4fb), soft = light ? rgb(0x4a5c70) : rgb(0x9db1c9), card = light ? rgb(0xffffff, .88f) : rgb(0x0b1422, .80f), base = light ? rgb(0xd6e1ec) : rgb(0x1f2f47), acc = rgb(0x2f86d6), gold = light ? rgb(0x9a5b00) : rgb(0xffc861); vec2 q;
        bool used = false;
        if (labels) for (int i = NB - 1; i >= 0; i--) {
            const Body& b = BODIES[i]; vec3 p = pos(i); if (!screen(p, q)) continue; float d = glm::length(p - eye), pr = b.radius / d * H / (2 * std::tan(glm::radians(cam.fov) / 2)); if (focus == i && i) continue;
            float w = ui.textW(b.name, 14, 1), x = q.x, y = q.y - pr - 24; if (x < -60 || x > W + 60) continue;
            bool behind = i && glm::dot(glm::normalize(p - eye), glm::normalize(-eye)) > std::cos(std::asin(std::min(1.f, 3 / glm::length(eye)))) && d > glm::length(eye); if (behind) continue;
            bool hv = ui.hover(x - w / 2 - 8, y - 4, w + 16, 24); if (hv) ui.box(x - w / 2 - 8, y - 3, w + 16, 24, rgb(0x2f86d6, .5f), 6); ui.text(b.name, x, y, 14, gold, 1, 1); if (hv && ui.pressed) { select(i); used = true; }
        }
        if (labels && focus == 3 && screen(moonPos(), q)) ui.text("Moon", q.x, q.y - 30, 13, soft, 0, 1); if (labels && focus == 0 && screen(cometPos(days), q)) ui.text("Comet", q.x, q.y - 26, 13, soft, 0, 1);
        if (!help) return;
        ui.text("Solar System", 24, 18, 28, ink, 1); char b[80]; double y = days / 365.26; snprintf(b, sizeof b, "Year %.1f    %s", y, paused ? "paused" : realTime ? "real periods" : "outer planets sped up"); ui.text(b, 26, 56, 14, soft);
        float h = 160, cy = H - h - 20.f; ui.box(20, cy, 250, h, card, 12); float Y = cy + 14;
        ui.check("O  Show paths", 36, Y, paths, ink, acc); ui.check("L  Show labels", 36, Y + 27, labels, ink, acc); ui.check("A  Asteroid belt", 36, Y + 54, belt, ink, acc); ui.check("B  Bright mode", 36, Y + 81, light, ink, acc); ui.check("T  Real orbital periods", 36, Y + 108, realTime, ink, acc);
        float sx = W - 330.f, sy = H - 92.f; ui.box(sx, sy, 310, 72, card, 12); ui.text("Orbit speed", sx + 16, sy + 12, 14, ink); snprintf(b, sizeof b, speed < 1 ? "%.1f days/s" : "%.0f days/s", speed * 10); ui.text(b, sx + 294, sy + 12, 14, gold, 1, 2); float lg = std::pow(speed / 30.f, 1 / 3.f); if (ui.slider(sx + 24, sy + 50, 190, lg, 0, 1, base, acc)) speed = 30 * lg * lg * lg; if (ui.button(paused ? "Play" : "Pause", sx + 228, sy + 36, 66, 27, paused, base, acc, ink)) paused = !paused;
        float bw = 78, x0 = W / 2.f - (NB * (bw + 4)) / 2; if (W > 1240) for (int i = 0; i < NB; i++) if (ui.button(BODIES[i].name, x0 + i * (bw + 4) - 20, 22, bw, 30, i == focus, card, acc, ink)) select(i);
        if (facts && focus) { const Body& a = BODIES[focus]; float x = W - 290.f, yy = 72; ui.box(x, yy, 270, 150, card, 12); ui.text(a.name, x + 18, yy + 12, 24, gold, 1); for (int i = 0; i < 4; i++) ui.text(a.facts[i], x + 18, yy + 50 + i * 23, 14, ink); }
        ui.text("Click a name or press 0-8: visit   Drag: rotate   Wheel: zoom   Space: pause   R: reset   H: hide   P: screenshot   F: full screen", W / 2.f - 25, H - 26, 12, soft, 0, 1); (void)used;
    }
    bool overUi(float x, float y) override { return help && ((x < 280 && y > H - 190) || (x > W - 340 && y > H - 100) || y < 56); }
};
int main(int argc, char** argv) { SolarApp a; return a.run(argc, argv, "Task 6 - Solar System"); }

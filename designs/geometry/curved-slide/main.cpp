// Task 2 (h) - A curved slide: a swept curve between a tall and a low wall.
#include "figure_app.h"
#include "../hexagonal-band/band.h"

static const float L = 80, Zh = 13, top = 40, low = -13, base = -33;
static float profile(float u) { return low + (top - low) * std::pow(1 - u, 2.2f); }      // height along the slide, u in 0..1

static void ball(float x, float y, float z, float r) {
    const float col[] = { .89f, .34f, .18f, 1 }; glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, col);
    glPushMatrix(); glTranslatef(x, y, z); 
    for (int i = 0; i < 24; i++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= 32; j++) for (int k : { i + 1, i }) {
            float a = PI * k / 24, b = 2 * PI * j / 32, nx = std::sin(a) * std::cos(b), ny = std::cos(a), nz = -std::sin(a) * std::sin(b);
            glNormal3f(nx, ny, nz); glVertex3f(r * nx, r * ny, r * nz);
        }
        glEnd();
    }
    glPopMatrix();
}

static void draw(FigureCtx& c) {
    bandLight(); bandMaterial(c);
    auto X = [](float u) { return -L / 2 + L * u; };
    glBegin(GL_TRIANGLE_STRIP);                          // the curved surface
    for (int i = 0; i <= c.n; i++) {
        float u = i / (float)c.n, d = (profile(u + .001f) - profile(u - .001f > 0 ? u - .001f : 0)) / (L * (u > .001f ? .002f : .001f));
        glNormal3f(-d, 1, 0); glVertex3f(X(u), profile(u), -Zh); glVertex3f(X(u), profile(u), Zh);
    }
    glEnd();
    glBegin(GL_TRIANGLE_STRIP);                          // tall wall, its inner side faces the slide
    glNormal3f(-1, 0, 0); glVertex3f(-L / 2, base, -Zh); glVertex3f(-L / 2, base, Zh); glVertex3f(-L / 2, top, -Zh); glVertex3f(-L / 2, top, Zh);
    glEnd();
    glBegin(GL_TRIANGLE_STRIP);                          // low wall
    glNormal3f(1, 0, 0); glVertex3f(L / 2, low, -Zh); glVertex3f(L / 2, low, Zh); glVertex3f(L / 2, base, -Zh); glVertex3f(L / 2, base, Zh);
    glEnd();
    if (c.t > 0 && !c.wire) {                            // animation: a ball slides down again and again
        float u = std::fmod(c.t * .45f, 1.15f); u = std::min(1.f, u * u); u = .04f + u * .92f;
        float d = (profile(u + .002f) - profile(u - .002f)) / (L * .004f), k = 5 / std::sqrt(1 + d * d);
        ball(X(u) - d * k, profile(u) + k, 0, 5);
    }
    glDisable(GL_LIGHTING);
    if (!c.wire) {
        glColor3f(.40f, .62f, .65f); glLineWidth(2.5f);
        for (float z : { -Zh, Zh }) {
            glBegin(GL_LINE_STRIP); glVertex3f(-L / 2, base, z); for (int i = 0; i <= c.n; i++) glVertex3f(X(i / (float)c.n), profile(i / (float)c.n), z); glVertex3f(L / 2, base, z); glEnd();
        }
    }
    for (int i = 0; i <= c.n; i += std::max(1, c.n / 6)) { float u = i / (float)c.n; char b[48]; snprintf(b, sizeof b, "(%.0f, %.0f)", X(u), profile(u)); c.mark(X(u), profile(u), Zh, b); c.mark(X(u), profile(u), -Zh, ""); }
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (h)"; f.title = "Curved slide";
    f.about = "A curve pulled sideways into a surface, held up by one tall wall and one low wall.";
    f.calls = { "GL_TRIANGLE_STRIP that follows the height curve.", "Normals come from the slope of the curve, so the bend shades smoothly.", "Start the animation and a ball slides down." };
    f.is3D = true; f.left = f.bottom = -50; f.right = f.top = 50; f.rotX = 16; f.rotY = -28;
    f.n = 64; f.nMin = 2; f.nMax = 80; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

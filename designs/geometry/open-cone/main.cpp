// Task 2 (g) - An open cone standing on its tip.
#include "figure_app.h"
#include "../hexagonal-band/band.h"

static void draw(FigureCtx& c) {
    const float R = 24, H = 74, y0 = -38;
    bandLight();
    static const float out[4][4] = { { .50f, .68f, .70f, 1 }, { .38f, .56f, .95f, 1 }, { .95f, .55f, .42f, 1 }, { .35f, .75f, .68f, 1 } };
    static const float in[4][4] = { { .78f, .9f, .92f, 1 }, { .62f, .5f, .95f, 1 }, { .98f, .8f, .4f, 1 }, { .7f, .92f, .88f, 1 } };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, out[c.theme]); glMaterialfv(GL_BACK, GL_AMBIENT_AND_DIFFUSE, in[c.theme]);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < c.n; i++) {
        float a = 2 * PI * i / c.n, b = 2 * PI * (i + 1) / c.n, m = (a + b) / 2, s = -R / H;   // normal leans down by the slope
        glNormal3f(std::cos(m), s, std::sin(m)); glVertex3f(0, y0, 0);
        glNormal3f(std::cos(a), s, std::sin(a)); glVertex3f(R * std::cos(a), y0 + H, R * std::sin(a));
        glNormal3f(std::cos(b), s, std::sin(b)); glVertex3f(R * std::cos(b), y0 + H, R * std::sin(b));
    }
    glEnd();
    glDisable(GL_LIGHTING);
    if (!c.wire) {
        c.color(0, .59f, .62f, 1); glLineWidth(4);
        glBegin(GL_LINE_LOOP); for (int i = 0; i < c.n; i++) glVertex3f(R * std::cos(2 * PI * i / c.n), y0 + H, R * std::sin(2 * PI * i / c.n)); glEnd();
        glColor3f(.1f, .1f, .1f); glLineWidth(2.5f);
        glBegin(GL_LINES); for (int i = 0; i < 12; i++) { float a = 2 * PI * i / 12; glVertex3f(0, y0, 0); glVertex3f(R * std::cos(a), y0 + H, R * std::sin(a)); } glEnd();
    }
    c.mark(0, y0, 0, "tip");
    for (int i = 0; i < c.n; i += std::max(1, c.n / 10)) { float a = 2 * PI * i / c.n; char b[48]; snprintf(b, sizeof b, "(%.0f, %.0f, %.0f)", R * std::cos(a), y0 + H, R * std::sin(a)); c.mark(R * std::cos(a), y0 + H, R * std::sin(a), b); }
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (g)"; f.title = "Open cone";
    f.about = "A ring of thin triangles that share one tip. The open top shows the lighter inside surface.";
    f.calls = { "One triangle per segment: the tip and two rim points.", "Normals lean downwards to match the slope of the wall.", "The black lines mark some of the triangle edges." };
    f.is3D = true; f.left = f.bottom = -50; f.right = f.top = 50; f.rotX = 12; f.rotY = 15;
    f.n = 72; f.nMin = 4; f.nMax = 96; f.nName = "Triangles";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

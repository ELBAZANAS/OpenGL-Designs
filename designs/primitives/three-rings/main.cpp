// Task 1.2 - Three red rings that look the same but are drawn in three different ways.
#include "figure_app.h"

static void disc(float R, float X, float Y, float Z, int n) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(X, Y, Z);
    for (int i = 0; i <= n; i++) glVertex3f(X + R * std::cos(2 * PI * i / n), Y + R * std::sin(2 * PI * i / n), Z);
    glEnd();
}

static void draw(FigureCtx& c) {
    const float R = 20, r = 10 + 4 * std::sin(c.t * 1.8f);
    // 1. Overwritten: a white disc painted after the red one, no depth test.
    glDisable(GL_DEPTH_TEST);
    c.color(1, 0, 0, 0); disc(R, 25, 75, 0, c.n);
    if (c.wire) glColor3f(0.6f, 0.6f, 0.6f); else glColor3f(1, 1, 1);
    disc(r, 25, 75, 0, c.n);
    // 2. Floating: the white disc is drawn FIRST but nearer (z = 0.5), so the depth test keeps it.
    glEnable(GL_DEPTH_TEST);
    disc(r, 75, 75, 0.5f, c.n);
    c.color(1, 0, 0, 1); disc(R, 75, 75, 0, c.n);
    glDisable(GL_DEPTH_TEST);
    // 3. The real deal: a true ring, a triangle strip between the two circles.
    c.color(1, 0, 0, 2);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= c.n; i++) {
        float a = 2 * PI * i / c.n;
        glVertex3f(50 + r * std::cos(a), 30 + r * std::sin(a), 0);
        glVertex3f(50 + R * std::cos(a), 30 + R * std::sin(a), 0);
    }
    glEnd();
    for (int i = 0; i < c.n; i += std::max(1, c.n / 12)) {
        float a = 2 * PI * i / c.n;
        c.vertex(50 + r * std::cos(a), 30 + r * std::sin(a));
        c.vertex(50 + R * std::cos(a), 30 + R * std::sin(a));
    }
    c.label(25, 51.5f, "Overwritten", 18, 2); c.label(75, 51.5f, "Floating", 18, 2); c.label(50, 6.5f, "The real deal!", 18, 2);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.2"; f.title = "Three annuli";
    f.about = "The same picture made three ways. Only the last ring has a real hole: the grid shows through it.";
    f.calls = { "Overwritten: red disc, then a white disc on top.", "Floating: the white disc sits nearer and wins the depth test.", "The real deal: GL_TRIANGLE_STRIP between two circles." };
    f.n = 100; f.nMin = 6; f.nMax = 120; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

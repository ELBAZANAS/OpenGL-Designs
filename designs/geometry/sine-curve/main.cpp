// Task 2 (a) - One period of y = sin x with axes.
#include "figure_app.h"

static void arrow(float x0, float y0, float x1, float y1) {       // axis with a solid arrow head
    float dx = x1 - x0, dy = y1 - y0, L = std::sqrt(dx * dx + dy * dy); dx /= L; dy /= L;
    glColor3f(0.33f, 0.33f, 0.33f); glLineWidth(5);
    glBegin(GL_LINES); glVertex2f(x0, y0); glVertex2f(x1 - dx * 5, y1 - dy * 5); glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1); glVertex2f(x1 - dx * 7 - dy * 3.4f, y1 - dy * 7 + dx * 3.4f); glVertex2f(x1 - dx * 7 + dy * 3.4f, y1 - dy * 7 - dx * 3.4f);
    glEnd();
}

static void draw(FigureCtx& c) {
    const float ox = 50, oy = 50, sx = 41 / PI, sy = 20;
    arrow(5, oy, 97, oy); arrow(ox, 8, ox, 94);
    float phase = c.t * 1.2f;
    c.color(0, 0.59f, 0.62f);
    glLineWidth(4);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= c.n; i++) { float x = -PI + 2 * PI * i / c.n; glVertex2f(ox + x * sx, oy + sy * std::sin(x + phase)); }
    glEnd();
    for (int i = 0; i <= c.n; i += std::max(1, c.n / 16)) {
        float x = -PI + 2 * PI * i / c.n, y = std::sin(x + phase); char b[40];
        snprintf(b, sizeof b, "(%.2f, %.2f)", x, y); c.mark(ox + x * sx, oy + y * sy, 0, b);
    }
    c.label(80, 78, "y = sin x", 30); c.label(44.5f, 91, "y", 30); c.label(94, 43, "x", 30);
    c.label(ox - PI * sx, 44, "\xE2\x88\x92\xCF\x80", 22); c.label(ox + PI * sx - 2, 44, "\xCF\x80", 22);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (a)"; f.title = "The sine curve";
    f.about = "One period of y = sin x between \xE2\x88\x92\xCF\x80 and \xCF\x80, approximated by short straight segments.";
    f.calls = { "GL_LINE_STRIP through evenly spaced samples.", "Axes are thick GL_LINES with a triangle as arrow head.", "The animation shifts the phase: y = sin(x + t)." };
    f.n = 100; f.nMin = 4; f.nMax = 160; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

// Task 2 (i) - A crescent between two arcs that share both end points.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    const float X = 66, Y = 50, R = 40;
    // The inner arc bulges by s; s = 20 gives the book figure. Its circle follows from the chord 2R.
    float s = 20 + 14 * std::sin(c.t * 1.3f), r = (R * R + s * s) / (2 * s), cx = X - s + r, h = std::asin(std::min(1.f, R / r));
    if (s > R) h = PI - h;
    auto outer = [&](float u, float* p) { float a = PI / 2 + PI * u; p[0] = X + R * std::cos(a); p[1] = Y + R * std::sin(a); };
    auto inner = [&](float u, float* p) { float a = PI - h + 2 * h * u; p[0] = cx + r * std::cos(a); p[1] = Y + r * std::sin(a); };
    float p[2];
    c.color(.545f, .769f, .788f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= c.n; i++) { float u = i / (float)c.n; outer(u, p); glVertex2fv(p); inner(u, p); glVertex2fv(p); }
    glEnd();
    if (!c.wire) {
        c.color(0, .59f, .62f, 1); glLineWidth(4);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i <= c.n; i++) { outer(i / (float)c.n, p); glVertex2fv(p); }
        for (int i = c.n; i >= 0; i--) { inner(i / (float)c.n, p); glVertex2fv(p); }
        glEnd();
    }
    for (int i = 0; i <= c.n; i += std::max(1, c.n / 8)) { outer(i / (float)c.n, p); c.vertex(p[0], p[1]); inner(i / (float)c.n, p); c.vertex(p[0], p[1]); }
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (i)"; f.title = "Crescent";
    f.about = "The area between a half circle and a flatter arc. The two arcs meet at the tips.";
    f.calls = { "GL_TRIANGLE_STRIP that alternates between the outer and the inner arc.", "The inner radius follows from the chord: r = (R\xC2\xB2 + s\xC2\xB2) / 2s.", "The animation changes s, like the phases of the moon." };
    f.n = 64; f.nMin = 3; f.nMax = 80; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

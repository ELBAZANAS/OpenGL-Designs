// Task 2 (j) - The left half of a disc.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    const float X = 68, Y = 50, R = 40;
    float sweep = PI * (c.t > 0 ? .55f + .45f * std::cos(c.t * 1.4f) : 1);    // the fan opens and closes
    float a0 = PI - sweep / 2;
    auto P = [&](int i) { float a = a0 + sweep * i / c.n; glVertex2f(X + R * std::cos(a), Y + R * std::sin(a)); };
    c.color(.545f, .769f, .788f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(X, Y); for (int i = 0; i <= c.n; i++) P(i); glEnd();
    if (!c.wire) { c.color(0, .59f, .62f, 1); glLineWidth(4); glBegin(GL_LINE_LOOP); glVertex2f(X, Y); for (int i = 0; i <= c.n; i++) P(i); glEnd(); }
    c.vertex(X, Y);
    for (int i = 0; i <= c.n; i += std::max(1, c.n / 10)) { float a = a0 + sweep * i / c.n; c.vertex(X + R * std::cos(a), Y + R * std::sin(a)); }
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (j)"; f.title = "Half disc";
    f.about = "Half of a disc with a straight right side. The angle runs from 90 to 270 degrees.";
    f.calls = { "GL_TRIANGLE_FAN around the centre of the flat side.", "Stopping the angle early gives any slice of a disc.", "The animation opens and closes the fan." };
    f.n = 64; f.nMin = 2; f.nMax = 80; f.nName = "Triangles";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

// Task 2 (k) - A round shape with a strong curve on the left and a flat curve on the right.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    // Left: an ellipse arc carried 8 degrees past its top and bottom. Right: a flat arc through the same ends.
    const float X = 59, Y = 50, A = 34, B = 40, over = 8 * PI / 180;
    float ex = X + A * std::sin(over), ey = B * std::cos(over), s = 12 + 10 * std::sin(c.t * 1.5f);      // s = bulge of the right arc
    float r = (ey * ey + s * s) / (2 * s), cx = ex + s - r, h = std::asin(std::min(1.f, ey / r));
    std::vector<std::pair<float, float>> p;
    for (int i = 0; i <= c.n; i++) { float a = PI / 2 - over + (PI + 2 * over) * i / c.n; p.push_back({ X + A * std::cos(a), Y + B * std::sin(a) }); }
    for (int i = 1; i < c.n; i++) { float a = -h + 2 * h * i / c.n; p.push_back({ cx + r * std::cos(a), Y + r * std::sin(a) }); }
    c.color(.545f, .769f, .788f);
    glBegin(GL_TRIANGLE_FAN);                            // convex shape: one fan from the middle
    glVertex2f(X, Y); for (auto& q : p) glVertex2f(q.first, q.second); glVertex2f(p[0].first, p[0].second);
    glEnd();
    if (!c.wire) { c.color(0, .59f, .62f, 1); glLineWidth(4); glBegin(GL_LINE_LOOP); for (auto& q : p) glVertex2f(q.first, q.second); glEnd(); }
    for (size_t i = 0; i < p.size(); i += std::max<size_t>(1, p.size() / 12)) c.vertex(p[i].first, p[i].second);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (k)"; f.title = "Double arc";
    f.about = "Two arcs of different curvature joined at two corners: round on the left, flatter on the right.";
    f.calls = { "Both arcs are sampled into one list of outline points.", "The outline is convex, so one GL_TRIANGLE_FAN fills it.", "The animation changes how far the right side bulges." };
    f.n = 64; f.nMin = 3; f.nMax = 80; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

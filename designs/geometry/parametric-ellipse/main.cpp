// Task 2 (b) - Ellipse with its parametric equations and the angle t.
#include "figure_app.h"

static void arrow(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0, L = std::sqrt(dx * dx + dy * dy); dx /= L; dy /= L;
    glColor3f(0.33f, 0.33f, 0.33f); glLineWidth(5);
    glBegin(GL_LINES); glVertex2f(x0, y0); glVertex2f(x1 - dx * 5, y1 - dy * 5); glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1); glVertex2f(x1 - dx * 7 - dy * 3.4f, y1 - dy * 7 + dx * 3.4f); glVertex2f(x1 - dx * 7 + dy * 3.4f, y1 - dy * 7 - dx * 3.4f);
    glEnd();
}
static void dot(float x, float y) {
    glBegin(GL_TRIANGLE_FAN); for (int i = 0; i < 32; i++) glVertex2f(x + 1.4f * std::cos(i * PI / 16), y + 1.4f * std::sin(i * PI / 16)); glEnd();
}

static void draw(FigureCtx& c) {
    const float X = 45, Y = 50, A = 32, B = 22;
    float t = 0.90f + c.t * 0.7f;                  // the marked point travels around the ellipse
    arrow(5, Y, 95, Y); arrow(X, 10, X, 94);
    c.color(0, 0.59f, 0.62f); glLineWidth(4);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < c.n; i++) glVertex2f(X + A * std::cos(2 * PI * i / c.n), Y + B * std::sin(2 * PI * i / c.n));
    glEnd();
    float px = X + A * std::cos(t), py = Y + B * std::sin(t);
    glColor3f(0.33f, 0.33f, 0.33f); glLineWidth(2.5f);
    glBegin(GL_LINES); glVertex2f(X, Y); glVertex2f(px, py); glEnd();
    // The arc ends on the drawn radius, whose slope differs from t because A is not B.
    float ang = std::atan2(B * std::sin(t), A * std::cos(t)); if (ang < 0) ang += 2 * PI;
    glBegin(GL_LINE_STRIP); for (int i = 0; i <= 40; i++) glVertex2f(X + 13 * std::cos(ang * i / 40), Y + 13 * std::sin(ang * i / 40)); glEnd();
    dot(X, Y); dot(X + A, Y); dot(X, Y + B); dot(px, py);
    for (int i = 0; i < c.n; i += std::max(1, c.n / 12)) c.vertex(X + A * std::cos(2 * PI * i / c.n), Y + B * std::sin(2 * PI * i / c.n));
    c.label(X + 17 * std::cos(ang / 2), Y + 17 * std::sin(ang / 2), "t", 26);
    c.label(X - 2, 45, "(X, Y)", 22, 3, 2); c.label(X + A + 1, 45, "(X+A, Y)", 22, 3, 0); c.label(X - 3, Y + B + 4, "(X, Y+B)", 22, 3, 2);
    float lx = std::clamp(px + (std::cos(t) >= 0 ? 3.f : -3.f), 3.f, 97.f);
    c.label(lx, py + (std::sin(t) >= 0 ? 5.f : -5.f), "(X+A cos t, Y+B sin t)", 22, 3, std::cos(t) >= 0 ? (px > 72 ? 1 : 0) : (px < 40 ? 1 : 2));
    c.label(40, 91, "y", 30); c.label(93, 57, "x", 30);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (b)"; f.title = "Parametric ellipse";
    f.about = "Every point is (X + A cos t, Y + B sin t), with centre (X, Y) and half axes A and B.";
    f.calls = { "GL_LINE_LOOP through samples of t from 0 to 2\xCF\x80.", "With A = B the same code draws a circle.", "The animation moves the marked point by increasing t." };
    f.n = 120; f.nMin = 4; f.nMax = 120; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

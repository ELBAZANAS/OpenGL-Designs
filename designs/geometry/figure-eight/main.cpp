// Task 2 (d) - The number 8: two rings that meet along a straight waist line.
#include "figure_app.h"

static const float R = 23.5f, r = 9.8f, D = 17.5f;      // outer radius, hole radius, centre to waist
// Distance from a ring's centre to its outer edge. Near the waist the circle is cut by the line.
static float edge(float a, float toward) { float k = std::cos(a - toward); return k > D / R ? D / k : R; }

static void ring(FigureCtx& c, float cy, float toward) {
    c.color(0.545f, 0.769f, 0.788f);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= c.n; i++) {
        float a = 2 * PI * i / c.n, o = edge(a, toward);
        glVertex2f(50 + r * std::cos(a), cy + r * std::sin(a)); glVertex2f(50 + o * std::cos(a), cy + o * std::sin(a));
    }
    glEnd();
    for (int i = 0; i < c.n; i += std::max(1, c.n / 8)) { float a = 2 * PI * i / c.n, o = edge(a, toward); c.vertex(50 + r * std::cos(a), cy + r * std::sin(a)); c.vertex(50 + o * std::cos(a), cy + o * std::sin(a)); }
    if (c.wire) return;
    c.color(0, 0.59f, 0.62f, 1); glLineWidth(4);
    glBegin(GL_LINE_LOOP); for (int i = 0; i < 90; i++) glVertex2f(50 + r * std::cos(i * PI / 45), cy + r * std::sin(i * PI / 45)); glEnd();
    float half = std::acos(D / R);                      // the waist cuts the circle at +-half
    glBegin(GL_LINE_STRIP); for (int i = 0; i <= 120; i++) { float a = toward + half + (2 * PI - 2 * half) * i / 120; glVertex2f(50 + R * std::cos(a), cy + R * std::sin(a)); } glEnd();
}

static void draw(FigureCtx& c) {
    glTranslatef(50, 50, 0); glRotatef(c.t * 36, 0, 0, 1); glTranslatef(-50, -50, 0);
    ring(c, 50 + D, -PI / 2);
    ring(c, 50 - D, PI / 2);
    if (c.wire) return;
    glColor3f(0.1f, 0.1f, 0.1f); glLineWidth(3);        // the strip edges drawn in the book
    float w = std::sqrt(R * R - D * D);
    glBegin(GL_LINES);
    glVertex2f(50 - w, 50); glVertex2f(50 + w, 50);
    for (float deg : { 90.f, 48.f, 132.f, 17.f, 168.f }) { float a = deg * PI / 180, o = edge(a, PI / 2), y = 50 - D; glVertex2f(50 + r * std::cos(a), y + r * std::sin(a)); glVertex2f(50 + o * std::cos(a), y + o * std::sin(a)); }
    glEnd();
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (d)"; f.title = "Number 8";
    f.about = "Two rings joined at the waist. Each ring is a triangle strip whose outer edge follows the circle, then the straight waist line.";
    f.calls = { "GL_TRIANGLE_STRIP zigzags between the hole and the outer edge.", "Cutting both rings at the waist means no area is painted twice.", "The black lines are some of the strip's own edges, as in the book." };
    f.n = 120; f.nMin = 12; f.nMax = 160; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

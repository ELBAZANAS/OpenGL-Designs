// Task 1.6 - A square with its lower-right corner cut off (a convex pentagon).
#include "figure_app.h"

static void draw(FigureCtx& c) {
    float k = 30 + 22 * std::sin(c.t * 1.5f);     // size of the cut, 30 in the original picture
    const float v[5][2] = { { 20, 20 }, { 80 - k, 20 }, { 80, 20 + k }, { 80, 80 }, { 20, 80 } };
    c.color(0, 0, 0);
    glBegin(GL_POLYGON);
    for (auto& p : v) glVertex3f(p[0], p[1], 0);
    glEnd();
    for (auto& p : v) c.vertex(p[0], p[1]);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.6"; f.title = "Square with a cut corner";
    f.about = "One corner is replaced by two new vertices. The result is still convex, so a single polygon is enough.";
    f.calls = { "GL_POLYGON with five vertices.", "The cut joins (50, 20) to (80, 50).", "The animation changes the size of the cut." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

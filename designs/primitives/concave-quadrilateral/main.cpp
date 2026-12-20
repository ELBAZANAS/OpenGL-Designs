// Task 1.3 - A concave (arrow-head) quadrilateral.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    // The inner corner moves while the animation runs; it starts at (40, 40).
    float k = 40 + 9 * std::sin(c.t * 1.6f);
    const float v[4][2] = { { 20, 20 }, { 80, 20 }, { k, k }, { 20, 80 } };
    c.color(0, 0, 0);
    // A concave polygon is not safe with GL_POLYGON. A fan that starts at the corner
    // opposite the dent splits it into two valid triangles.
    glBegin(GL_TRIANGLE_FAN);
    for (auto& p : v) glVertex3f(p[0], p[1], 0);
    glEnd();
    for (auto& p : v) c.vertex(p[0], p[1]);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.3"; f.title = "Concave quadrilateral";
    f.about = "Four vertices with one corner pushed inwards. GL_POLYGON only promises a correct result for convex shapes.";
    f.calls = { "GL_TRIANGLE_FAN starting at (20, 20).", "The shared edge runs from (20, 20) to the dent, so both triangles stay inside the shape.", "Press W to see the two triangles." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

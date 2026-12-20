// Task 1.8 - A square with one colour per corner, blended by OpenGL.
#include "figure_app.h"

static void corner(FigureCtx& c, int i) {
    static const float p[4][2] = { { 10, 10 }, { 90, 10 }, { 90, 90 }, { 10, 90 } };
    static const float col[4][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 1, 1, 0 } };   // red, green, blue, yellow
    // While the animation runs, the colours travel around the corners.
    float s = c.t * 0.5f; int k = (int)std::floor(s); float u = s - k;
    const float *a = col[(i + k) & 3], *b = col[(i + k + 1) & 3];
    c.color(a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u, i);
    glVertex3f(p[i][0], p[i][1], 0);
}

static void draw(FigureCtx& c) {
    glShadeModel(GL_SMOOTH);
    glBegin(GL_TRIANGLES);
    for (int i : { 0, 1, 2, 0, 2, 3 }) corner(c, i);
    glEnd();
    c.mark(10, 10, 0, "red"); c.mark(90, 10, 0, "green"); c.mark(90, 90, 0, "blue"); c.mark(10, 90, 0, "yellow");
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.8"; f.title = "Gradient square";
    f.about = "Red, green, blue and yellow corners. OpenGL fills the inside by interpolating the vertex colours.";
    f.calls = { "Two triangles that share the red to blue diagonal.", "glShadeModel(GL_SMOOTH) turns the blending on.", "Along the diagonal only red and blue mix, which gives the purple band." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

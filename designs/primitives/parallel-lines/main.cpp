// Task 1.9 - Two parallel lines: four square corners drawn with GL_LINES.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    float a = 12 * std::sin(c.t * 1.4f);          // the lines shear against each other
    glLineWidth(2);
    c.color(0, 0, 0);
    glBegin(GL_LINES);
    glVertex3f(20 + a, 20, 0); glVertex3f(80 + a, 20, 0);
    glVertex3f(80 - a, 80, 0); glVertex3f(20 - a, 80, 0);
    glEnd();
    c.vertex(20 + a, 20); c.vertex(80 + a, 20); c.vertex(80 - a, 80); c.vertex(20 - a, 80);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.9"; f.title = "Parallel lines";
    f.about = "The same four vertices as the square. Changing the primitive to GL_LINES draws only the bottom and top edges.";
    f.calls = { "GL_LINES takes the vertices in pairs: 1 with 2, 3 with 4.", "Edges 2-3 and 4-1 are never drawn.", "GL_LINE_LOOP would close the outline." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

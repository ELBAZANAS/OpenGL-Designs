// Task 1.5 - A filled right-angled triangle.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    glTranslatef(60, 40, 0); glRotatef(c.t * 40, 0, 0, 1); glTranslatef(-60, -40, 0);   // turn about the centroid
    c.color(0, 0, 0);
    glBegin(GL_TRIANGLES);
    glVertex3f(20, 20, 0); glVertex3f(80, 20, 0); glVertex3f(80, 80, 0);
    glEnd();
    c.vertex(20, 20); c.vertex(80, 20); c.vertex(80, 80);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.5"; f.title = "Right triangle";
    f.about = "The triangle is the basic building block: every other filled shape is split into triangles.";
    f.calls = { "GL_TRIANGLES with three vertices.", "The right angle is at (80, 20).", "The animation turns it about its centroid (60, 40)." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

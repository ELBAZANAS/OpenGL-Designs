// Task 1.7 - A red square: the colour state set by glColor3f.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    float s = 1 + 0.18f * std::sin(c.t * 2.2f);   // gentle pulse about the centre
    glTranslatef(50, 50, 0); glScalef(s, s, 1); glTranslatef(-50, -50, 0);
    c.color(1, 0, 0);
    glBegin(GL_POLYGON);
    glVertex3f(20, 20, 0); glVertex3f(80, 20, 0); glVertex3f(80, 80, 0); glVertex3f(20, 80, 0);
    glEnd();
    c.vertex(20, 20); c.vertex(80, 20); c.vertex(80, 80); c.vertex(20, 80);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.7"; f.title = "Red square";
    f.about = "One colour call before the vertices. OpenGL keeps using that colour until it is changed.";
    f.calls = { "glColor3f(1, 0, 0) sets pure red.", "All four vertices share it, so the fill is flat.", "The animation scales the square about its centre." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

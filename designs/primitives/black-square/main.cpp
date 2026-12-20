// Task 1.4 - The classic first OpenGL program: a black square.
#include "figure_app.h"

static void draw(FigureCtx& c) {
    glTranslatef(50, 50, 0); glRotatef(c.t * 40, 0, 0, 1); glTranslatef(-50, -50, 0);
    c.color(0, 0, 0);
    glBegin(GL_POLYGON);
    glVertex3f(20, 20, 0); glVertex3f(80, 20, 0); glVertex3f(80, 80, 0); glVertex3f(20, 80, 0);
    glEnd();
    c.vertex(20, 20); c.vertex(80, 20); c.vertex(80, 80); c.vertex(20, 80);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.4"; f.title = "Black square";
    f.about = "Four vertices listed counter-clockwise inside a 100 by 100 drawing box.";
    f.calls = { "glOrtho(0, 100, 0, 100, ...) sets up the drawing box.", "GL_POLYGON with four calls to glVertex3f.", "The animation is translate, rotate, translate back, so the square turns about its centre." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

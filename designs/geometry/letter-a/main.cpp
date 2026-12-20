// Task 2 (c) - The letter A: one triangle strip that runs around the hole, plus two legs.
#include "figure_app.h"

// Outline of the letter in the 100 x 100 box, read off the book figure.
static const float V[11][2] = {
    { 10, 14 }, { 31, 14 }, { 42.5f, 40 }, { 75.5f, 41 }, { 88, 14 }, { 108, 14.5f }, { 71, 94 }, { 48, 94 },   // 0..7 outer outline
    { 58.5f, 80 }, { 49, 56 }, { 69, 56 } };                                                                     // 8..10 the hole
static const int T[][3] = { { 0, 1, 2 }, { 0, 2, 9 }, { 0, 9, 7 }, { 7, 9, 8 }, { 7, 8, 6 }, { 6, 8, 10 }, { 6, 10, 5 }, { 5, 10, 3 }, { 5, 3, 4 }, { 9, 2, 3 }, { 9, 3, 10 } };

static void draw(FigureCtx& c) {
    glTranslatef(50, 50, 0); glRotatef(8 * std::sin(c.t * 2), 0, 0, 1); glScalef(0.86f, 0.86f, 1); glTranslatef(-59, -54, 0);
    c.color(0.545f, 0.769f, 0.788f);
    glBegin(GL_TRIANGLES);
    for (auto& t : T) for (int i : t) glVertex2fv(V[i]);
    glEnd();
    if (!c.wire) {
        c.color(0, 0.59f, 0.62f, 1); glLineWidth(4);
        glBegin(GL_LINE_LOOP); for (int i = 0; i < 8; i++) glVertex2fv(V[i]); glEnd();
        glBegin(GL_LINE_LOOP); for (int i = 8; i < 11; i++) glVertex2fv(V[i]); glEnd();
    }
    for (auto& p : V) c.vertex(p[0], p[1]);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (c)"; f.title = "Letter A";
    f.about = "A concave outline with a triangular hole. It has to be split into triangles before OpenGL can fill it.";
    f.calls = { "11 vertices: 8 on the outline and 3 around the hole.", "11 triangles placed around the hole, so nothing is painted over it.", "Two GL_LINE_LOOPs trace the edges. Press W to see the triangles." };
    f.draw = draw;
    return runFigure(argc, argv, f);
}

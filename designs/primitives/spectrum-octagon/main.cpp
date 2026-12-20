// Task 1.1 - Octagon drawn as a line loop, every vertex with its own colour.
#include "figure_app.h"

static float noise(int i, int c) { float v = std::sin(i * 12.9898f + c * 78.233f) * 43758.547f; return v - std::floor(v); }

static void draw(FigureCtx& c) {
    const float X = 50, Y = 50, R = 40;
    glLineWidth(c.wire ? 1.5f : 3.5f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < c.n; i++) {
        float a = PI / 2 + 2 * PI * i / c.n + c.t * 0.4f;
        // The colours drift slowly while the animation runs.
        float s = c.t * 0.8f + i * 1.7f;
        c.color(0.5f + 0.5f * std::sin(s + 6.28f * noise(i, 0)), 0.45f + 0.4f * std::sin(s * 0.7f + 6.28f * noise(i, 1)),
                0.5f + 0.5f * std::cos(s * 0.9f + 6.28f * noise(i, 2)), i);
        glVertex3f(X + R * std::cos(a), Y + R * std::sin(a), 0);
    }
    glEnd();
    for (int i = 0; i < c.n; i++) {
        float a = PI / 2 + 2 * PI * i / c.n + c.t * 0.4f;
        c.vertex(X + R * std::cos(a), Y + R * std::sin(a));
    }
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "TASK 1.1"; f.title = "Coloured octagon";
    f.about = "A circle sampled at only eight points. Raise the vertex count and the polygon turns into a smooth circle.";
    f.calls = { "GL_LINE_LOOP joins the points and closes the outline.", "x = X + R cos t,  y = Y + R sin t", "Each vertex has its own colour and OpenGL blends them along the edges." };
    f.n = 8; f.nMin = 3; f.nMax = 64; f.nName = "Vertices";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

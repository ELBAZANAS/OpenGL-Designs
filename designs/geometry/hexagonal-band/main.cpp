// Task 2 (e) - A hexagonal band: the side walls of a hexagonal prism.
#include "figure_app.h"
#include "band.h"

static void draw(FigureCtx& c) {
    drawBand(c, c.n, true);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (e)"; f.title = "Hexagonal band";
    f.about = "Six flat walls around an open centre. The black diagonals show how each wall is made of two triangles.";
    f.calls = { "GL_TRIANGLE_STRIP that alternates between the front and back hexagon.", "Flat normals, so every wall keeps its own shade.", "Two-sided lighting gives the inside a darker teal." };
    f.is3D = true; f.left = f.bottom = -50; f.right = f.top = 50; f.rotX = 14; f.rotY = -38;
    f.n = 6; f.nMin = 3; f.nMax = 24; f.nName = "Walls";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

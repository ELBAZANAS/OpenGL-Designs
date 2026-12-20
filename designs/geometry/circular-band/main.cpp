// Task 2 (f) - A circular band: an open cylinder.
#include "figure_app.h"
#include "../hexagonal-band/band.h"

static void draw(FigureCtx& c) {
    drawBand(c, c.n, false);
}

int main(int argc, char** argv) {
    Figure f;
    f.source = "FIGURE 2.55 (f)"; f.title = "Circular band";
    f.about = "The same strip as the hexagonal band with many more walls. Smooth normals hide the flat facets.";
    f.calls = { "GL_TRIANGLE_STRIP between two parallel circles.", "Each normal points straight out from the axis, so the shading is continuous.", "Lower the count to see it turn back into a prism." };
    f.is3D = true; f.left = f.bottom = -50; f.right = f.top = 50; f.rotX = 14; f.rotY = -42;
    f.n = 96; f.nMin = 6; f.nMax = 120; f.nName = "Segments";
    f.draw = draw;
    return runFigure(argc, argv, f);
}

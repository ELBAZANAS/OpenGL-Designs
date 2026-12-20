// Open prism around the z axis, shared by figures (e) and (f).
#pragma once

inline void bandLight() {       // lit outside, plain dark teal inside, like the book
    const float pos[] = { -0.3f, 0.8f, 0.9f, 0 }, amb[] = { 0.62f, 0.62f, 0.62f, 1 }, dif[] = { 0.5f, 0.5f, 0.5f, 1 };
    glPushMatrix(); glLoadIdentity(); glLightfv(GL_LIGHT0, GL_POSITION, pos); glPopMatrix();
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb); glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_NORMALIZE);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1, 1);
}
inline void bandMaterial(const FigureCtx& c) {
    static const float out[4][4] = { { .55f, .75f, .78f, 1 }, { .38f, .56f, .95f, 1 }, { .95f, .55f, .42f, 1 }, { .35f, .75f, .68f, 1 } };
    static const float in[4][4] = { { 0, .62f, .65f, 1 }, { .36f, .18f, .78f, 1 }, { .85f, .6f, .1f, 1 }, { .08f, .36f, .34f, 1 } };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, out[c.theme]); glMaterialfv(GL_BACK, GL_AMBIENT_AND_DIFFUSE, in[c.theme]);
}

inline void drawBand(FigureCtx& c, int n, bool flat) {
    const float R = 36, Z = 13;
    bandLight(); bandMaterial(c);
    auto P = [&](int i, float z) { float a = 2 * PI * i / n; glVertex3f(R * std::cos(a), R * std::sin(a), z); };
    auto N = [&](float i) { float a = 2 * PI * i / n; glNormal3f(std::cos(a), std::sin(a), 0); };
    if (flat) {
        for (int i = 0; i < n; i++) { N(i + .5f); glBegin(GL_TRIANGLE_STRIP); P(i, Z); P(i, -Z); P(i + 1, Z); P(i + 1, -Z); glEnd(); }
    } else {
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= n; i++) { N((float)i); P(i, Z); P(i, -Z); }
        glEnd();
    }
    glDisable(GL_LIGHTING);
    if (!c.wire) {
        if (flat) { glColor3f(.1f, .1f, .1f); glLineWidth(2.5f); glBegin(GL_LINES); for (int i = 0; i < n; i++) { P(i, Z); P(i + 1, -Z); } glEnd(); }
        glColor3f(.40f, .62f, .65f); glLineWidth(2.5f);
        for (float z : { -Z, Z }) { glBegin(GL_LINE_LOOP); for (int i = 0; i < n; i++) P(i, z); glEnd(); }
        if (flat) { glBegin(GL_LINES); for (int i = 0; i < n; i++) { P(i, -Z); P(i, Z); } glEnd(); }
    }
    for (int i = 0; i < n; i += std::max(1, n / 12)) {
        float a = 2 * PI * i / n, x = R * std::cos(a), y = R * std::sin(a);
        if (std::fabs(y) < .01f) y = 0;
        for (float z : { -Z, Z }) { char b[48]; snprintf(b, sizeof b, "(%.0f, %.0f, %.0f)", x, y, z); c.mark(x, y, z, b); }
    }
}

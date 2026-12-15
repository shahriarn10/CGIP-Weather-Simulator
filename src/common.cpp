// ============================================================================
//  common.cpp  -  Math helpers and basic shape drawing functions
// ============================================================================
#include "common.h"

float randf(float lo, float hi) {
    return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// Returns 0 below e0, 1 above e1 and a smooth S-curve in between
float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Color interpolation: blend each RGB channel separately
Color lerpColor(Color a, Color b, float t) {
    return { lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t) };
}

// Scene objects get darker at night / in storms: multiply by world.light
void setColor(Color c, float alpha) {
    float L = world.light;
    glColor4f(clampf(c.r * L, 0, 1), clampf(c.g * L, 0, 1), clampf(c.b * L, 0, 1), alpha);
}

void setColorRaw(Color c, float alpha) {
    glColor4f(c.r, c.g, c.b, alpha);
}

// A filled circle made of triangles that all share the center point
void drawCircle(float cx, float cy, float r, int segments) {
    drawEllipse(cx, cy, r, r, segments);
}

void drawEllipse(float cx, float cy, float rx, float ry, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float a = 2.0f * PI * i / segments;          // angle in radians
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

// OpenGL bitmap font text (GLUT draws each character at the raster position)
void drawText(float x, float y, const std::string& text, void* font) {
    glRasterPos2f(x, y);
    for (char ch : text) glutBitmapCharacter(font, ch);
}

int textWidth(const std::string& text, void* font) {
    int w = 0;
    for (char ch : text) w += glutBitmapWidth(font, ch);
    return w;
}

void showMessage(const std::string& text, float seconds) {
    world.message = text;
    world.messageTimer = seconds;
}

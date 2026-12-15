// ============================================================================
//  scene.cpp  -  Sky, sun/moon, stars, mountains, ground, lake and trees
// ============================================================================
#include "scene.h"

struct Star { float x, y, size, phase; };
struct Tuft { float x, y, phase; };                     // a small clump of grass
struct BgTree { float x, y, scale, phase; bool pine; };

static std::vector<Star>   stars;
static std::vector<Tuft>   tufts;
static std::vector<BgTree> bgTrees;

void initScene() {
    stars.clear();
    for (int i = 0; i < 140; i++)
        stars.push_back({ randf(0, WORLD_W), randf(GROUND_Y + 80, WORLD_H),
                          randf(1.0f, 2.5f), randf(0, 2 * PI) });
    tufts.clear();
    for (int i = 0; i < 90; i++) {
        float x = randf(0, WORLD_W), y = randf(10, GROUND_Y - 15);
        if (!isInLake(x, y)) tufts.push_back({ x, y, randf(0, 2 * PI) });
    }
    // trees in the background, along the horizon (never removed)
    bgTrees = {
        {  45, 192, 1.05f, 0.0f, true  }, { 120, 196, 0.85f, 1.3f, false },
        { 205, 190, 0.80f, 2.1f, true  }, { 640, 207, 0.55f, 0.7f, true  },
        { 690, 205, 0.50f, 2.7f, false }, {1150, 193, 0.95f, 1.9f, false },
        {1235, 188, 1.10f, 0.4f, true  },
    };
}

// ---------------------------------------------------------------------------
//  Day / night lighting
//  sunHeight = sin(angle) where the angle goes 0..PI from 6:00 to 18:00.
//  It is positive during the day and negative at night.
// ---------------------------------------------------------------------------
static float sunHeight() {
    return sinf((world.timeOfDay - 6.0f) / 12.0f * PI);
}

void updateLighting() {
    world.daylight = smoothstep(-0.15f, 0.30f, sunHeight());
    float L = (0.30f + 0.70f * world.daylight) * (1.0f - 0.45f * world.gloom);
    world.light = L + world.flash * 0.6f;                 // lightning lights up everything
}

// ---------------------------------------------------------------------------
//  SKY: a big rectangle with different colors at the top and bottom.
//  OpenGL smoothly blends the colors between the vertices (Gouraud shading).
// ---------------------------------------------------------------------------
void drawSky() {
    const Color nightTop = { 0.02f, 0.03f, 0.10f }, nightBot = { 0.08f, 0.10f, 0.24f };
    const Color dayTop   = { 0.22f, 0.52f, 0.95f }, dayBot   = { 0.62f, 0.84f, 1.00f };
    const Color duskTop  = { 0.32f, 0.30f, 0.58f }, duskBot  = { 1.00f, 0.55f, 0.30f };
    const Color greyTop  = { 0.30f, 0.32f, 0.37f }, greyBot  = { 0.50f, 0.52f, 0.56f };

    float d = world.daylight;
    Color top = lerpColor(nightTop, dayTop, d);
    Color bot = lerpColor(nightBot, dayBot, d);

    // sunrise / sunset: orange glow when the sun is close to the horizon
    float dusk = clampf(1.0f - fabsf(sunHeight()) / 0.35f, 0, 1);
    top = lerpColor(top, duskTop, dusk * 0.6f);
    bot = lerpColor(bot, duskBot, dusk * 0.8f);

    // bad weather turns the sky grey (and darker at night)
    float g = world.gloom * (0.3f + 0.7f * d);
    top = lerpColor(top, Color{ greyTop.r * (0.3f + 0.7f * d), greyTop.g * (0.3f + 0.7f * d), greyTop.b * (0.3f + 0.7f * d) }, g);
    bot = lerpColor(bot, Color{ greyBot.r * (0.3f + 0.7f * d), greyBot.g * (0.3f + 0.7f * d), greyBot.b * (0.3f + 0.7f * d) }, g);

    glClearColor(bot.r, bot.g, bot.b, 1.0f);              // background blending
    glClear(GL_COLOR_BUFFER_BIT);

    glBegin(GL_QUADS);
    glColor3f(bot.r, bot.g, bot.b);  glVertex2f(0, GROUND_Y - 20);  glVertex2f(WORLD_W, GROUND_Y - 20);
    glColor3f(top.r, top.g, top.b);  glVertex2f(WORLD_W, WORLD_H);  glVertex2f(0, WORLD_H);
    glEnd();

    // --- stars: only visible at night, twinkling with a sine wave ---
    float starAlpha = (1.0f - d) * (1.0f - world.gloom);
    if (starAlpha > 0.01f) {
        for (const Star& s : stars) {
            float twinkle = 0.55f + 0.45f * sinf(world.t * 3.0f + s.phase);
            glColor4f(1.0f, 1.0f, 0.95f, starAlpha * twinkle);
            drawCircle(s.x, s.y, s.size, 6);
        }
    }

    // --- sun: moves on an arc from left (6:00) to right (18:00) ---
    float p = (world.timeOfDay - 6.0f) / 12.0f;
    float sunX = 80.0f + p * (WORLD_W - 160.0f);
    float sunY = GROUND_Y + 40.0f + sinf(p * PI) * 430.0f;
    float sunVis = (1.0f - world.gloom * 0.85f);
    if (p > -0.1f && p < 1.1f) {
        Color sunCol = lerpColor(Color{ 1.0f, 0.45f, 0.15f }, Color{ 1.0f, 0.92f, 0.35f },
                                 clampf(sunHeight() * 3.0f, 0, 1));
        for (int i = 4; i >= 1; i--) {                     // soft glow rings
            setColorRaw(sunCol, 0.07f * sunVis);
            drawCircle(sunX, sunY, 42.0f + i * 16.0f);
        }
        setColorRaw(sunCol, sunVis);
        drawCircle(sunX, sunY, 42.0f);
    }

    // --- moon: same arc but 12 hours later ---
    float mt = world.timeOfDay < 6.0f ? world.timeOfDay + 24.0f : world.timeOfDay;
    float mp = (mt - 18.0f) / 12.0f;
    if (mp > -0.1f && mp < 1.1f) {
        float moonX = 80.0f + mp * (WORLD_W - 160.0f);
        float moonY = GROUND_Y + 40.0f + sinf(mp * PI) * 400.0f;
        float vis = (1.0f - world.gloom * 0.8f);
        glColor4f(0.95f, 0.95f, 0.85f, 0.08f * vis);
        drawCircle(moonX, moonY, 60.0f);
        glColor4f(0.95f, 0.95f, 0.85f, vis);
        drawCircle(moonX, moonY, 32.0f);
        glColor4f(0.80f, 0.80f, 0.72f, vis);               // craters
        drawCircle(moonX - 10, moonY + 8, 6);
        drawCircle(moonX + 9,  moonY - 6, 4);
        drawCircle(moonX + 2,  moonY + 14, 3);
    }
}

// ---------------------------------------------------------------------------
//  MOUNTAINS: triangles (GL_TRIANGLES) with white snow caps on top
// ---------------------------------------------------------------------------
struct Peak { float left, top, right, height; };

static void drawPeaks(const Peak* peaks, int count, Color rock, float baseY) {
    float capAlpha = clampf(0.55f + world.snowCover * 0.45f, 0, 1);
    for (int i = 0; i < count; i++) {
        const Peak& k = peaks[i];
        float topY = baseY + k.height;
        setColor(rock);
        glBegin(GL_TRIANGLES);
        glVertex2f(k.left, baseY);  glVertex2f(k.top, topY);  glVertex2f(k.right, baseY);
        glEnd();

        // snow cap = the top 25% of the triangle
        float f = 0.25f + 0.2f * world.snowCover;
        setColor(Color{ 0.95f, 0.96f, 1.0f }, capAlpha);
        glBegin(GL_TRIANGLES);
        glVertex2f(lerp(k.top, k.left,  f), lerp(topY, baseY, f));
        glVertex2f(k.top, topY);
        glVertex2f(lerp(k.top, k.right, f), lerp(topY, baseY, f));
        glEnd();
    }
}

void drawMountains() {
    static const Peak far[] = {
        { -100, 120, 380, 300 }, { 220, 470, 720, 360 }, { 560, 800, 1060, 290 },
        { 900, 1120, 1400, 340 },
    };
    static const Peak near[] = {
        { -60, 180, 420, 200 }, { 330, 600, 860, 230 }, { 760, 980, 1250, 190 },
        { 1080, 1260, 1450, 220 },
    };
    drawPeaks(far,  4, Color{ 0.45f, 0.48f, 0.62f }, GROUND_Y - 20);
    drawPeaks(near, 4, Color{ 0.32f, 0.36f, 0.44f }, GROUND_Y - 20);
}

// ---------------------------------------------------------------------------
//  GROUND: grass color depends on moisture (green / dry / muddy) and snow
// ---------------------------------------------------------------------------
float groundTop(float x) {
    return GROUND_Y + 12.0f * sinf(x / 170.0f) + 6.0f * sinf(x / 53.0f);
}

Color grassColor() {
    Color lush  = { 0.30f, 0.66f, 0.26f };
    Color dry   = { 0.68f, 0.60f, 0.32f };
    Color muddy = { 0.24f, 0.42f, 0.24f };
    Color snow  = { 0.93f, 0.95f, 1.00f };
    Color c = lerpColor(lush, dry, smoothstep(35.0f, 8.0f, world.moisture));
    c = lerpColor(c, muddy, smoothstep(80.0f, 98.0f, world.moisture));
    return lerpColor(c, snow, world.snowCover);
}

// Leaves turn brown when a plant is unhealthy
Color leafColor(Color healthy, float health) {
    Color dead = { 0.45f, 0.32f, 0.15f };
    return lerpColor(dead, healthy, clampf(health, 0, 1));
}

void drawGround() {
    Color top = grassColor();
    Color bottom = { top.r * 0.6f, top.g * 0.6f, top.b * 0.6f };

    // a GL_QUAD_STRIP following the hilly top edge
    glBegin(GL_QUAD_STRIP);
    for (float x = 0; x <= WORLD_W + 20; x += 20) {
        setColor(bottom); glVertex2f(x, 0);
        setColor(top);    glVertex2f(x, groundTop(x));
    }
    glEnd();

    // grass tufts bending with the wind (hidden under deep snow)
    if (world.snowCover < 0.7f) {
        Color blade = { top.r * 0.75f, top.g * 0.85f, top.b * 0.7f };
        setColor(blade);
        glBegin(GL_LINES);
        for (const Tuft& t : tufts) {
            float bend = sinf(world.t * 2.5f + t.phase) * 2.0f + world.wind * 1.6f;
            for (int k = -1; k <= 1; k++) {
                glVertex2f(t.x + k * 3, t.y);
                glVertex2f(t.x + k * 4 + bend, t.y + 9 - fabsf((float)k) * 2);
            }
        }
        glEnd();
    }
}

// ---------------------------------------------------------------------------
//  LAKE: its size grows with soil moisture, it freezes below 0 C,
//  and rain makes ripples on the surface.
// ---------------------------------------------------------------------------
const float LAKE_X = 1000.0f, LAKE_Y = 100.0f;

bool isInLake(float x, float y) {
    float dx = (x - LAKE_X) / 200.0f, dy = (y - LAKE_Y) / 45.0f;
    return dx * dx + dy * dy < 1.0f;
}

void drawLake() {
    float level = 0.25f + 0.75f * world.moisture / 100.0f;
    float rx = 40.0f + 140.0f * level, ry = 10.0f + 26.0f * level;

    setColor(Color{ 0.55f, 0.50f, 0.36f });                 // muddy shore
    drawEllipse(LAKE_X, LAKE_Y, rx + 14, ry + 6);

    bool frozen = world.temperature < 0.0f;
    Color water = frozen ? Color{ 0.80f, 0.90f, 0.97f } : Color{ 0.20f, 0.45f, 0.78f };
    setColor(water);
    drawEllipse(LAKE_X, LAKE_Y, rx, ry);

    // shimmering highlight lines move slowly
    setColor(Color{ 1, 1, 1 }, frozen ? 0.5f : 0.25f);
    glBegin(GL_LINES);
    for (int i = 0; i < 4; i++) {
        float off = fmodf(world.t * 12.0f + i * 50.0f, rx * 1.2f) - rx * 0.6f;
        float y = LAKE_Y - ry * 0.5f + i * ry * 0.3f;
        glVertex2f(LAKE_X + off - 14, y);
        glVertex2f(LAKE_X + off + 14, y);
    }
    glEnd();

    // rain ripples: expanding rings at pseudo-random places
    if (!frozen && (world.weather == RAIN || world.weather == STORM)) {
        for (int i = 0; i < 8; i++) {
            float cycle = world.t * 1.2f + i * 0.37f;
            float grow  = cycle - floorf(cycle);              // 0..1 repeating
            int   seed  = (int)floorf(cycle) * 31 + i * 17;   // new place each cycle
            float px = LAKE_X + ((seed * 73) % 200 - 100) / 100.0f * rx * 0.7f;
            float py = LAKE_Y + ((seed * 41) % 200 - 100) / 100.0f * ry * 0.5f;
            setColor(Color{ 0.8f, 0.9f, 1.0f }, 1.0f - grow);
            glBegin(GL_LINE_LOOP);
            for (int a = 0; a < 16; a++) {
                float ang = a / 16.0f * 2 * PI;
                glVertex2f(px + cosf(ang) * 12 * grow, py + sinf(ang) * 4 * grow);
            }
            glEnd();
        }
    }
}

// ---------------------------------------------------------------------------
//  TREES: drawn with glTranslate / glRotate / glScale transformations.
//  The rotation angle comes from a sine wave, which makes them sway.
// ---------------------------------------------------------------------------
float swayAngle(float phase, float flex) {
    float w = world.wind;
    float speed = 1.3f + fabsf(w) * 0.35f;
    float swing = (1.2f + fabsf(w) * 1.1f) * sinf(world.t * speed + phase);
    float lean = w * 2.2f;                                     // constant push of the wind
    if (world.weather == STORM) swing += 2.5f * sinf(world.t * 6.0f + phase);  // gusts
    return -(swing + lean) * flex;   // negative: positive wind pushes to the right
}

void drawOak(float x, float y, float scale, float sway, Color leaves) {
    glPushMatrix();
    glTranslatef(x, y, 0);           // move origin to the bottom of the trunk
    glRotatef(sway, 0, 0, 1);        // rotate around that point (sway)
    glScalef(scale, scale, 1);       // grow / shrink the whole tree

    setColor(Color{ 0.40f, 0.26f, 0.13f });                  // trunk
    drawRect(-6, 0, 12, 62);
    glBegin(GL_TRIANGLES);                                   // two branches
    glVertex2f(-3, 40); glVertex2f(3, 46); glVertex2f(-22, 64);
    glVertex2f(3, 44);  glVertex2f(-3, 50); glVertex2f(22, 70);
    glEnd();

    setColor(leaves);                                        // leaf crown
    drawCircle(0, 88, 34);
    drawCircle(-28, 72, 26);
    drawCircle(28, 74, 26);
    drawCircle(-12, 112, 24);
    drawCircle(16, 108, 24);
    setColor(Color{ leaves.r * 1.2f, leaves.g * 1.2f, leaves.b * 1.2f }, 0.5f);
    drawCircle(-10, 100, 14);                                // highlight

    if (world.snowCover > 0.05f) {                           // snow on the crown
        setColor(Color{ 0.96f, 0.97f, 1.0f }, world.snowCover);
        drawEllipse(-12, 128, 20, 8);
        drawEllipse(16, 124, 20, 8);
        drawEllipse(-30, 90, 16, 6);
        drawEllipse(30, 92, 16, 6);
    }
    glPopMatrix();
}

void drawPine(float x, float y, float scale, float sway, Color leaves) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(sway * 0.6f, 0, 0, 1);    // pines are stiffer
    glScalef(scale, scale, 1);

    setColor(Color{ 0.38f, 0.24f, 0.12f });
    drawRect(-5, 0, 10, 22);

    // three stacked triangles, each layer a bit darker/lighter
    for (int i = 0; i < 3; i++) {
        float base = 18.0f + i * 27.0f, half = 36.0f - i * 8.0f;
        float shade = 0.85f + 0.1f * i;
        setColor(Color{ leaves.r * shade, leaves.g * shade, leaves.b * shade });
        glBegin(GL_TRIANGLES);
        glVertex2f(-half, base); glVertex2f(half, base); glVertex2f(0, base + 52);
        glEnd();
        if (world.snowCover > 0.05f) {
            setColor(Color{ 0.96f, 0.97f, 1.0f }, world.snowCover);
            glBegin(GL_TRIANGLES);
            glVertex2f(-half * 0.35f, base + 34); glVertex2f(half * 0.35f, base + 34);
            glVertex2f(0, base + 52);
            glEnd();
        }
    }
    glPopMatrix();
}

void drawBackgroundTrees() {
    Color oakLeaves  = { 0.20f, 0.52f, 0.22f };
    Color pineLeaves = { 0.10f, 0.40f, 0.22f };
    // background trees react to drought too (but never die)
    float health = 1.0f - 0.6f * smoothstep(30.0f, 5.0f, world.moisture);
    for (const BgTree& t : bgTrees) {
        float sway = swayAngle(t.phase, 0.8f);
        if (t.pine) drawPine(t.x, t.y, t.scale, sway, leafColor(pineLeaves, health));
        else        drawOak (t.x, t.y, t.scale, sway, leafColor(oakLeaves, health));
    }
}

void drawFlashOverlay() {
    if (world.flash <= 0.01f) return;
    glColor4f(1.0f, 1.0f, 1.0f, world.flash * 0.45f);
    drawRect(0, 0, WORLD_W, WORLD_H);
}

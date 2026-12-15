// ============================================================================
//  weather.cpp  -  Particle system (rain, snow, splashes), clouds and lightning
// ============================================================================
#include "common.h"
#include "weather.h"
#include "ecosystem.h"     // strikeGround(): lightning can set plants on fire

// ---------------------------------------------------------------------------
//  1. PARTICLE SYSTEM
//  A fixed pool of particles is created once. Only the first N are "active"
//  (N depends on the intensity). When a particle reaches the ground it is
//  recycled back to the top instead of being deleted - this is the
//  particle lifecycle loop: spawn -> fall -> hit ground -> respawn.
// ---------------------------------------------------------------------------
struct Particle {
    float x, y;        // position
    float speed;       // random 0.7..1.0, makes every drop a bit different
    float size;        // snowflake radius
    float phase;       // random phase for the snow "wobble" sine wave
    float landY;       // depth on the ground where this particle lands
};

struct Splash {        // tiny "V" shape where a rain drop hits the ground
    float x, y, life;  // life goes from 1 down to 0
};

const int MAX_PARTICLES = 1600;
static std::vector<Particle> particles;
static std::vector<Splash>   splashes;

static void respawnParticle(Particle& p, bool anywhere) {
    p.x     = randf(-250.0f, WORLD_W + 250.0f);
    p.y     = anywhere ? randf(0.0f, WORLD_H) : WORLD_H + randf(0.0f, 60.0f);
    p.speed = randf(0.7f, 1.0f);
    p.size  = randf(1.5f, 3.8f);
    p.phase = randf(0.0f, 2.0f * PI);
    p.landY = randf(15.0f, GROUND_Y);   // land somewhere on the grass
}

// How many particles are active right now
static int activeParticles() {
    if (world.weather == CLEAR) return 0;
    int n = world.intensity * 260;
    if (world.weather == STORM) n = n * 3 / 2;
    if (n > MAX_PARTICLES) n = MAX_PARTICLES;
    return n;
}

// Velocity depends on the weather type and the wind
static void particleVelocity(const Particle& p, float& vx, float& vy) {
    if (world.weather == SNOW) {
        // snow drifts slowly and sways left/right with a sine wave
        vx = world.wind * 30.0f + sinf(world.t * 2.0f + p.phase) * 25.0f;
        vy = -(40.0f + 70.0f * p.speed);
    } else {
        // rain falls fast and is pushed sideways by the wind
        vx = world.wind * 70.0f;
        vy = -(650.0f + 400.0f * p.speed);
    }
}

static void updateParticles(float dt) {
    int n = activeParticles();
    for (int i = 0; i < n; i++) {
        Particle& p = particles[i];
        float vx, vy;
        particleVelocity(p, vx, vy);
        p.x += vx * dt;
        p.y += vy * dt;

        if (p.y < p.landY) {                       // reached the ground
            if (world.weather != SNOW && splashes.size() < 500)
                splashes.push_back({ p.x, p.landY, 1.0f });
            respawnParticle(p, false);             // recycle to the top
        }
        // wrap around horizontally so strong wind never empties the sky
        if (p.x < -260.0f)          p.x += WORLD_W + 500.0f;
        if (p.x > WORLD_W + 260.0f) p.x -= WORLD_W + 500.0f;
    }

    // splashes fade out quickly
    for (size_t i = 0; i < splashes.size(); ) {
        splashes[i].life -= dt * 4.0f;
        if (splashes[i].life <= 0) splashes.erase(splashes.begin() + i);
        else i++;
    }
}

// ---------------------------------------------------------------------------
//  2. CLOUDS  -  each cloud is a group of overlapping circles
// ---------------------------------------------------------------------------
struct Cloud {
    float x, y, scale;
    float alpha, targetAlpha;   // fade in / fade out
    float life;                 // player clouds disappear after some seconds
    bool  player;
};

static std::vector<Cloud> clouds;

// relative positions (x, y, radius) of the circles that make one cloud
static const float PUFFS[6][3] = {
    { -60, 0, 38 }, { -20, 18, 48 }, { 30, 22, 44 },
    {  70, 2, 34 }, {   5, -5, 40 }, { -95, -8, 24 }
};

static int targetCloudCount() {
    switch (world.weather) {
        case CLEAR: return 3;
        case SNOW:  return 7;
        case RAIN:  return 8;
        case STORM: return 11;
    }
    return 3;
}

static Cloud makeCloud(bool player, float x, float y) {
    Cloud c;
    c.x = x;  c.y = y;
    c.scale = (world.weather == CLEAR && !player) ? randf(0.55f, 0.85f) : randf(0.85f, 1.3f);
    c.alpha = 0.0f;
    c.targetAlpha = 1.0f;
    c.life = player ? 25.0f : 9999.0f;
    c.player = player;
    return c;
}

bool addPlayerCloud(float x, float y) {
    int playerClouds = 0;
    for (const Cloud& c : clouds) if (c.player && c.targetAlpha > 0) playerClouds++;
    if (playerClouds >= 6) return false;            // limit so the sky stays readable
    clouds.push_back(makeCloud(true, x, y));
    return true;
}

static void updateClouds(float dt) {
    // keep the number of natural clouds close to what the weather needs
    int natural = 0;
    for (const Cloud& c : clouds) if (!c.player && c.targetAlpha > 0) natural++;
    if (natural < targetCloudCount()) {
        clouds.push_back(makeCloud(false, randf(0, WORLD_W), randf(500, 660)));
    } else if (natural > targetCloudCount()) {
        for (Cloud& c : clouds)
            if (!c.player && c.targetAlpha > 0) { c.targetAlpha = 0; break; }
    }

    world.cloudCover = 0.0f;
    for (size_t i = 0; i < clouds.size(); ) {
        Cloud& c = clouds[i];
        c.x += (world.wind * 14.0f + 3.0f) * dt / c.scale;   // big clouds move slower
        if (c.x > WORLD_W + 180) c.x = -180;
        if (c.x < -180)          c.x = WORLD_W + 180;

        c.life -= dt;
        if (c.life <= 0) c.targetAlpha = 0;
        c.alpha += (c.targetAlpha - c.alpha) * clampf(dt * 1.5f, 0, 1);

        if (c.targetAlpha == 0 && c.alpha < 0.02f) {
            clouds.erase(clouds.begin() + i);                  // fully faded: remove
            continue;
        }
        world.cloudCover += c.alpha * c.scale * 0.1f;
        i++;
    }
    world.cloudCover = clampf(world.cloudCover, 0.0f, 1.0f);
}

void drawClouds() {
    Color white = { 1.0f, 1.0f, 1.0f };
    Color storm = { 0.32f, 0.33f, 0.38f };
    for (const Cloud& c : clouds) {
        Color col = lerpColor(white, storm, world.gloom);
        if (c.player) col = lerpColor(col, Color{ 0.75f, 0.85f, 1.0f }, 0.35f);  // bluish tint
        for (int k = 0; k < 6; k++) {
            setColor(col, c.alpha);
            drawCircle(c.x + PUFFS[k][0] * c.scale,
                       c.y + PUFFS[k][1] * c.scale,
                       PUFFS[k][2] * c.scale, 24);
        }
    }
}

// ---------------------------------------------------------------------------
//  3. LIGHTNING  -  a random zig-zag line from the clouds to the ground
// ---------------------------------------------------------------------------
struct Bolt {
    std::vector<float> xs, ys;   // the points of the zig-zag line
    float life;
};

static std::vector<Bolt> bolts;
static float nextStrike = 3.0f;

// Random walk downwards: every step goes down and jumps left or right
static Bolt makeBolt(float x, float yTop, float yBottom, float jitter) {
    Bolt b;
    b.life = 0.35f;
    float y = yTop;
    while (y > yBottom) {
        b.xs.push_back(x);
        b.ys.push_back(y);
        y -= randf(18.0f, 38.0f);
        x += randf(-jitter, jitter);
    }
    b.xs.push_back(x);
    b.ys.push_back(yBottom);
    return b;
}

void triggerLightning(float x) {
    if (x < 0) x = randf(80.0f, WORLD_W - 80.0f);
    float groundY = randf(60.0f, GROUND_Y - 10.0f);
    Bolt main = makeBolt(x, 620.0f, groundY, 26.0f);
    bolts.push_back(main);

    // a short side branch starting from the middle of the main bolt
    size_t mid = main.xs.size() / 2;
    bolts.push_back(makeBolt(main.xs[mid], main.ys[mid], main.ys[mid] - 120.0f, 30.0f));

    world.flash = 1.0f;                          // screen flash
    strikeGround(main.xs.back(), groundY);       // may hit a plant
}

static void updateLightning(float dt) {
    if (world.weather == STORM) {
        nextStrike -= dt;
        if (nextStrike <= 0) {
            triggerLightning(-1);
            nextStrike = randf(2.0f, 6.0f) * 3.0f / world.intensity;
        }
    }
    for (size_t i = 0; i < bolts.size(); ) {
        bolts[i].life -= dt;
        if (bolts[i].life <= 0) bolts.erase(bolts.begin() + i);
        else i++;
    }
    world.flash = clampf(world.flash - dt * 2.5f, 0.0f, 1.0f);
}

void drawLightning() {
    for (const Bolt& b : bolts) {
        float a = clampf(b.life / 0.35f, 0, 1);
        // wide transparent blue glow, then a thin white core
        glLineWidth(7.0f);
        glColor4f(0.6f, 0.7f, 1.0f, 0.35f * a);
        glBegin(GL_LINE_STRIP);
        for (size_t k = 0; k < b.xs.size(); k++) glVertex2f(b.xs[k], b.ys[k]);
        glEnd();

        glLineWidth(2.5f);
        glColor4f(1.0f, 1.0f, 1.0f, a);
        glBegin(GL_LINE_STRIP);
        for (size_t k = 0; k < b.xs.size(); k++) glVertex2f(b.xs[k], b.ys[k]);
        glEnd();
    }
    glLineWidth(1.0f);
}

// ---------------------------------------------------------------------------
//  Drawing rain and snow
// ---------------------------------------------------------------------------
void drawPrecipitation() {
    int n = activeParticles();
    float vis = 0.45f + 0.55f * world.light;        // a bit visible even at night

    if (world.weather == SNOW) {
        for (int i = 0; i < n; i++) {
            glColor4f(vis, vis, vis, 0.9f);
            drawCircle(particles[i].x, particles[i].y, particles[i].size, 8);
        }
    } else if (n > 0) {
        // each rain drop is a short line pointing in its direction of motion
        glLineWidth(1.4f);
        glBegin(GL_LINES);
        for (int i = 0; i < n; i++) {
            const Particle& p = particles[i];
            float vx, vy;
            particleVelocity(p, vx, vy);
            glColor4f(0.70f * vis, 0.80f * vis, 1.0f * vis, 0.55f);
            glVertex2f(p.x, p.y);
            glVertex2f(p.x - vx * 0.025f, p.y - vy * 0.025f);
        }
        glEnd();
    }

    // splashes: two little lines opening like a "V"
    glBegin(GL_LINES);
    for (const Splash& s : splashes) {
        float spread = (1.0f - s.life) * 7.0f;
        glColor4f(0.75f * vis, 0.85f * vis, 1.0f * vis, s.life * 0.8f);
        glVertex2f(s.x, s.y);  glVertex2f(s.x - spread, s.y + 5 * s.life);
        glVertex2f(s.x, s.y);  glVertex2f(s.x + spread, s.y + 5 * s.life);
    }
    glEnd();
    glLineWidth(1.0f);
}

// ---------------------------------------------------------------------------
void initWeather() {
    particles.resize(MAX_PARTICLES);
    for (Particle& p : particles) respawnParticle(p, true);
    clouds.clear();
    for (int i = 0; i < targetCloudCount(); i++) {
        Cloud c = makeCloud(false, randf(0, WORLD_W), randf(500, 660));
        c.alpha = 1.0f;
        clouds.push_back(c);
    }
}

void updateWeather(float dt) {
    // the sky gets darker in bad weather (smoothly, not instantly)
    float targetGloom = 0.0f;
    if (world.weather == SNOW)  targetGloom = 0.35f;
    if (world.weather == RAIN)  targetGloom = 0.55f;
    if (world.weather == STORM) targetGloom = 0.85f;
    world.gloom += (targetGloom - world.gloom) * clampf(dt * 0.8f, 0, 1);

    updateParticles(dt);
    updateClouds(dt);
    updateLightning(dt);
}

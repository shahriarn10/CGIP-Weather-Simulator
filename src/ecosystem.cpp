// ============================================================================
//  ecosystem.cpp  -  Climate model, plants, wildfire, birds and rabbits
//
//  The idea: the weather changes the climate (temperature, soil moisture,
//  snow). The climate changes the health of the plants. Healthy plants grow,
//  bloom and attract animals. Bad conditions (drought, flood, frost, heat,
//  fire) hurt them. The player controls the weather to keep the valley alive.
// ============================================================================
#include "common.h"
#include "ecosystem.h"
#include "scene.h"
#include <algorithm>

enum PlantType { FLOWER = 0, OAK = 1, PINE = 2 };

struct Plant {
    float x, y;
    int   type;
    float growth;     // 0 = seed, 1 = fully grown
    float health;     // 0 = dead, 1 = perfect
    float fire;       // 0 = not burning, up to 1 = big fire
    float phase;      // random phase so plants don't sway in sync
    Color petal;      // flower color
    bool  bloomed;    // has it already reached full size once?
};

struct Smoke  { float x, y, r, life; };
struct Bird   { float x, y, vx, phase; };
struct Rabbit { float x, y, dir, hop, pause; bool leaving; };

static std::vector<Plant>  plants;
static std::vector<Smoke>  smoke;
static std::vector<Bird>   birds;
static std::vector<Rabbit> rabbits;
static float birdSpawnTimer = 0, rabbitSpawnTimer = 0;

const char* seedName(int type) {
    static const char* names[] = { "Flower", "Oak tree", "Pine tree" };
    return names[type % 3];
}

int plantCount() { return (int)plants.size(); }

int burningCount() {
    int n = 0;
    for (const Plant& p : plants) if (p.fire > 0) n++;
    return n;
}

// Plants further back (higher y) must be drawn first -> keep them sorted
static void sortPlants() {
    std::sort(plants.begin(), plants.end(),
              [](const Plant& a, const Plant& b) { return a.y > b.y; });
}

static Plant makePlant(float x, float y, int type, float growth) {
    static const Color petals[] = {
        { 0.95f, 0.30f, 0.45f }, { 0.98f, 0.80f, 0.20f }, { 0.65f, 0.40f, 0.95f },
        { 1.00f, 0.55f, 0.20f }, { 0.95f, 0.95f, 0.98f },
    };
    Plant p;
    p.x = x;  p.y = y;  p.type = type;
    p.growth = growth;  p.health = 1.0f;  p.fire = 0.0f;
    p.phase = randf(0, 2 * PI);
    p.petal = petals[rand() % 5];
    p.bloomed = growth >= 1.0f;
    return p;
}

bool plantSeed(float x, float y) {
    if (y < 20 || y > groundTop(x) - 12 || isInLake(x, y)) return false;
    for (const Plant& p : plants)                          // not on top of another plant
        if (fabsf(p.x - x) < 22 && fabsf(p.y - y) < 14) return false;
    plants.push_back(makePlant(x, y, world.seedType, 0.0f));
    sortPlants();
    return true;
}

void initEcosystem(int startPlants) {
    plants.clear();  smoke.clear();  birds.clear();  rabbits.clear();
    int tries = 0;
    while ((int)plants.size() < startPlants && tries++ < 500) {
        float x = randf(60, WORLD_W - 60), y = randf(30, GROUND_Y - 30);
        if (isInLake(x, y)) continue;
        bool crowded = false;
        for (const Plant& p : plants) if (fabsf(p.x - x) < 70) crowded = true;
        if (crowded) continue;
        int type = rand() % 3;
        if (plants.size() % 2 == 0) type = FLOWER;          // plenty of flowers
        plants.push_back(makePlant(x, y, type, randf(0.6f, 1.0f)));
    }
    sortPlants();
}

// ---------------------------------------------------------------------------
//  CLIMATE MODEL (simplified, chosen to look and play well - not scientific)
// ---------------------------------------------------------------------------
void updateClimate(float dt) {
    // 1) Temperature slowly moves toward a target value
    float target = 16.0f + 12.0f * world.daylight - 6.0f * world.cloudCover;
    if (world.weather == RAIN)  target -= 3.0f;
    if (world.weather == STORM) target -= 5.0f;
    if (world.weather == SNOW)  target = -6.0f + 4.0f * world.daylight;
    if (world.event == EV_HEATWAVE) target += 14.0f;
    if (world.event == EV_COLDSNAP) target -= 18.0f;
    world.temperature += (target - world.temperature) * clampf(dt * 0.45f, 0, 1);

    // 2) Rain adds water to the soil, snow builds up a snow cover
    float gain = 0.0f;
    if (world.weather == RAIN)  gain = world.intensity * 1.1f;
    if (world.weather == STORM) gain = world.intensity * 1.8f;
    if (world.weather == SNOW) {
        if (world.temperature < 4.0f)
            world.snowCover += 0.03f * world.intensity * dt;
        else
            gain = world.intensity * 0.3f;                 // wet snow = water
    }

    // 3) Warm weather melts the snow, which waters the soil
    if (world.temperature > 4.0f && world.snowCover > 0.0f) {
        float melt = std::min(world.snowCover, 0.012f * world.temperature * dt);
        world.snowCover -= melt;
        world.moisture  += melt * 35.0f;
    }
    world.snowCover = clampf(world.snowCover, 0.0f, 1.0f);

    // 4) Evaporation: stronger when hot, sunny and cloudless
    float evap = (0.25f + 0.045f * std::max(world.temperature, 0.0f))
               * (0.3f + 0.7f * world.daylight)
               * (1.0f - 0.6f * world.cloudCover);
    if (world.weather == RAIN || world.weather == STORM) evap *= 0.2f;
    if (world.event == EV_DRYWIND) evap *= 2.8f;

    world.moisture = clampf(world.moisture + (gain - evap) * dt, 0.0f, 100.0f);
}

// ---------------------------------------------------------------------------
//  FIRE
// ---------------------------------------------------------------------------
static void ignite(Plant& p, float amount) {
    if (p.fire <= 0) p.fire = amount;
}

bool startRandomWildfire() {
    std::vector<int> candidates;
    for (size_t i = 0; i < plants.size(); i++)
        if (plants[i].fire <= 0) candidates.push_back((int)i);
    if (candidates.empty()) return false;
    ignite(plants[candidates[rand() % candidates.size()]], 0.35f);
    return true;
}

void strikeGround(float x, float y) {
    for (Plant& p : plants)
        if (fabsf(p.x - x) < 45 && fabsf(p.y - y) < 60 && randf(0, 1) < 0.6f) {
            ignite(p, 0.3f);
            return;
        }
}

static void updateFire(Plant& p, float dt) {
    if (p.fire <= 0) return;
    bool wet = world.weather == RAIN || world.weather == STORM;
    if (wet)                         p.fire -= 0.22f * world.intensity * dt;   // rain puts it out
    else if (world.weather == SNOW)  p.fire -= 0.5f * dt;
    else                             p.fire += 0.12f * dt * (1.0f + (100 - world.moisture) / 100.0f);
    if (world.moisture > 65)         p.fire -= 0.15f * dt;                      // damp ground
    p.fire = clampf(p.fire, 0.0f, 1.0f);

    // smoke puffs rise from the flames
    if (randf(0, 1) < dt * 12.0f * p.fire)
        smoke.push_back({ p.x + randf(-8, 8), p.y + 30 + 40 * p.growth, randf(6, 12), 1.0f });

    // a big fire can jump to a neighbor (more likely in the wind direction)
    if (p.fire > 0.5f && randf(0, 1) < 0.30f * p.fire * dt) {
        Plant* best = nullptr;
        float bestDist = 150.0f;
        for (Plant& q : plants) {
            if (&q == &p || q.fire > 0) continue;
            float dx = q.x - p.x;
            if (dx * world.wind < -30.0f) continue;          // upwind is safer
            float d = sqrtf(dx * dx + (q.y - p.y) * (q.y - p.y));
            if (d < bestDist) { bestDist = d; best = &q; }
        }
        if (best) ignite(*best, 0.2f);
    }
}

// ---------------------------------------------------------------------------
//  PLANTS: stress from the climate lowers health; good conditions = growth
// ---------------------------------------------------------------------------
static void updatePlants(float dt) {
    float m = world.moisture, T = world.temperature;

    // random wildfire when it is hot and very dry
    if (world.weather == CLEAR && T > 30 && m < 25 && randf(0, 1) < 0.05f * dt)
        if (startRandomWildfire()) showMessage("Wildfire! It is too hot and dry", 3);

    for (Plant& p : plants) {
        float stress = 0.0f;
        if (m < 25) stress += (25 - m) / 25.0f;                            // drought
        if (m > 85) stress += (m - 85) / 15.0f;                            // flood
        if (T < 0)  stress += std::min(1.0f, -T / 8.0f) * (p.type == PINE ? 0.25f : 1.0f); // frost
        if (T > 36) stress += (T - 36) / 8.0f;                             // heat
        updateFire(p, dt);
        stress += 2.5f * p.fire;

        float damage = world.challenge ? 0.06f : 0.03f;                    // sandbox is gentler
        if (stress > 0.05f) p.health -= stress * damage * dt;
        else                p.health += 0.04f * dt;                        // recover
        // in Sandbox plants can wilt but never die; in the Challenge they can
        p.health = clampf(p.health, world.challenge ? 0.0f : 0.1f, 1.0f);

        // growth needs light, water and no stress
        if (stress < 0.2f && p.growth < 1.0f) {
            p.growth += 0.035f * dt * (0.3f + 0.7f * world.daylight);
            if (p.growth >= 1.0f) {
                p.growth = 1.0f;
                if (!p.bloomed) {
                    p.bloomed = true;
                    if (world.challenge && !world.gameOver) {
                        world.seeds += 1;
                        world.score += 100;
                        showMessage(std::string(seedName(p.type)) + " fully grown!  +100 points, +1 seed", 2.5f);
                    }
                }
            }
        }
    }

    // remove dead plants (with a puff of smoke)
    for (size_t i = 0; i < plants.size(); ) {
        if (plants[i].health <= 0.0f) {
            for (int k = 0; k < 6; k++)
                smoke.push_back({ plants[i].x + randf(-15, 15), plants[i].y + randf(5, 40), randf(8, 14), 1.0f });
            plants.erase(plants.begin() + i);
        } else i++;
    }

    // eco health = average plant health
    float sum = 0;
    for (const Plant& p : plants) sum += p.health;
    world.ecoHealth = plants.empty() ? 0.0f : 100.0f * sum / plants.size();
}

// ---------------------------------------------------------------------------
//  ANIMALS: they only come out when the valley is healthy and the weather nice
// ---------------------------------------------------------------------------
static void updateBirds(float dt) {
    int target = 0;
    if (world.daylight > 0.3f && world.ecoHealth > 40 &&
        (world.weather == CLEAR || (world.weather == SNOW && world.intensity <= 2)))
        target = std::min(9, 2 + plantCount() / 2);

    birdSpawnTimer -= dt;
    if ((int)birds.size() < target && birdSpawnTimer <= 0) {
        bool fromLeft = world.wind >= 0 ? randf(0, 1) < 0.8f : randf(0, 1) < 0.2f;
        float speed = randf(70, 120);
        birds.push_back({ fromLeft ? -30.0f : WORLD_W + 30.0f, randf(380, 640),
                          fromLeft ? speed : -speed, randf(0, 2 * PI) });
        birdSpawnTimer = randf(0.6f, 2.0f);
    }
    for (size_t i = 0; i < birds.size(); ) {
        Bird& b = birds[i];
        b.x += (b.vx + world.wind * 12.0f) * dt;
        b.y += sinf(world.t * 1.5f + b.phase) * 15.0f * dt;     // gentle up-down path
        if (b.x < -60 || b.x > WORLD_W + 60) birds.erase(birds.begin() + i);   // flew away
        else i++;
    }
}

static void updateRabbits(float dt) {
    int target = 0;
    if (world.daylight > 0.4f && world.weather == CLEAR && world.ecoHealth > 50 &&
        world.snowCover < 0.5f)
        target = std::min(4, plantCount() / 3);

    int staying = 0;
    for (const Rabbit& r : rabbits) if (!r.leaving) staying++;
    rabbitSpawnTimer -= dt;
    if (staying < target && rabbitSpawnTimer <= 0) {
        bool left = randf(0, 1) < 0.5f;
        rabbits.push_back({ left ? -20.0f : WORLD_W + 20.0f, randf(30, 150),
                            left ? 1.0f : -1.0f, 0.0f, 0.0f, false });
        rabbitSpawnTimer = 3.0f;
    }
    if (staying > target)                          // too many: one runs home
        for (Rabbit& r : rabbits) if (!r.leaving) { r.leaving = true; break; }

    for (size_t i = 0; i < rabbits.size(); ) {
        Rabbit& r = rabbits[i];
        if (r.leaving) r.dir = (r.x < WORLD_W / 2) ? -1.0f : 1.0f;
        if (r.pause > 0) {
            r.pause -= dt;                          // sitting still
        } else {
            r.hop += dt * (r.leaving ? 3.0f : 2.0f);
            r.x += r.dir * (r.leaving ? 140.0f : 70.0f) * dt;
            if (r.hop >= 1.0f) {                    // landed: rest, maybe turn
                r.hop = 0.0f;
                if (!r.leaving) {
                    r.pause = randf(0.3f, 1.8f);
                    if (randf(0, 1) < 0.3f || r.x < 40 || r.x > WORLD_W - 40) r.dir = -r.dir;
                    if (r.x < 40) r.dir = 1;
                    if (r.x > WORLD_W - 40) r.dir = -1;
                }
            }
        }
        if (r.leaving && (r.x < -40 || r.x > WORLD_W + 40)) rabbits.erase(rabbits.begin() + i);
        else i++;
    }
}

void updateEcosystem(float dt) {
    updatePlants(dt);
    updateBirds(dt);
    updateRabbits(dt);

    for (size_t i = 0; i < smoke.size(); ) {
        Smoke& s = smoke[i];
        s.y += 35.0f * dt;
        s.x += world.wind * 18.0f * dt;
        s.r += 10.0f * dt;
        s.life -= dt * 0.5f;
        if (s.life <= 0) smoke.erase(smoke.begin() + i);
        else i++;
    }
}

// ---------------------------------------------------------------------------
//  DRAWING
// ---------------------------------------------------------------------------
static void drawFlower(const Plant& p) {
    float s = 0.35f + 0.65f * p.growth;               // size grows with growth
    float h = 34.0f * s;                              // stem height
    float droop = (1.0f - p.health) * 25.0f;          // sick flowers bend over

    glPushMatrix();
    glTranslatef(p.x, p.y, 0);
    glRotatef(swayAngle(p.phase, 1.4f) - droop, 0, 0, 1);

    Color stem = leafColor(Color{ 0.22f, 0.60f, 0.22f }, p.health);
    setColor(stem);
    glLineWidth(2.5f);
    glBegin(GL_LINES);  glVertex2f(0, 0);  glVertex2f(0, h);  glEnd();
    glLineWidth(1.0f);
    drawEllipse(-6 * s, h * 0.35f, 7 * s, 3 * s, 12);    // leaves
    drawEllipse( 6 * s, h * 0.55f, 7 * s, 3 * s, 12);

    if (p.growth < 0.5f) {                             // still a bud
        drawCircle(0, h, 4 * s, 12);
    } else {                                           // 5 petals in a circle
        Color petal = leafColor(p.petal, p.health);
        setColor(petal);
        for (int k = 0; k < 5; k++) {
            float a = k * 2 * PI / 5 + world.t * 0.2f;
            drawCircle(cosf(a) * 7 * s, h + sinf(a) * 7 * s, 5.5f * s, 12);
        }
        setColor(Color{ 1.0f, 0.85f, 0.2f });
        drawCircle(0, h, 4 * s, 12);
    }
    glPopMatrix();
}

// One flame "tongue": a 5-point polygon with a pointed, leaning tip
static void flameTongue(float x, float y, float w, float h, float lean) {
    glBegin(GL_POLYGON);
    glVertex2f(x - w, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w * 0.8f, y + h * 0.4f);
    glVertex2f(x + lean, y + h);
    glVertex2f(x - w * 0.8f, y + h * 0.4f);
    glEnd();
}

static void drawFlames(const Plant& p) {
    float baseY  = p.y + 2;
    float height = (25.0f + 45.0f * p.growth) * (0.5f + p.fire);
    float lean   = world.wind * 5.0f;

    glColor4f(1.0f, 0.5f, 0.1f, 0.12f);                     // warm glow
    drawCircle(p.x, baseY + height * 0.4f, height * 0.8f);

    const float offset[3] = { -10.0f, 0.0f, 10.0f };
    const float scale[3]  = { 0.65f, 1.0f, 0.75f };
    for (int k = 0; k < 3; k++) {
        // flicker: the height changes quickly with a sine wave
        float h = height * scale[k] * (0.8f + 0.2f * sinf(world.t * 17.0f + k * 2.1f + p.phase));
        float x = p.x + offset[k];
        glColor4f(0.95f, 0.30f, 0.05f, 0.9f);  flameTongue(x, baseY, 9, h, lean);              // red
        glColor4f(1.00f, 0.62f, 0.10f, 0.95f); flameTongue(x, baseY, 6, h * 0.7f, lean * 0.7f); // orange
        glColor4f(1.00f, 0.92f, 0.45f, 1.0f);  flameTongue(x, baseY, 3, h * 0.4f, lean * 0.4f); // yellow core
    }
}

void drawPlants() {
    for (const Plant& p : plants) {
        // soft shadow under every plant
        setColor(Color{ 0, 0, 0 }, 0.18f);
        drawEllipse(p.x, p.y, 10 + 18 * p.growth, 4, 16);

        float sway = swayAngle(p.phase, 1.0f);
        if (p.type == FLOWER) drawFlower(p);
        else if (p.type == OAK)
            drawOak(p.x, p.y, 0.15f + 0.55f * p.growth, sway,
                    leafColor(Color{ 0.22f, 0.58f, 0.22f }, p.health));
        else
            drawPine(p.x, p.y, 0.15f + 0.6f * p.growth, sway,
                     leafColor(Color{ 0.10f, 0.45f, 0.25f }, p.health));

        if (p.fire > 0) drawFlames(p);

        // tiny health bar above unhealthy plants
        if (p.health < 0.7f) {
            float top = p.y + (p.type == FLOWER ? 45 : 30 + 90 * p.growth);
            setColorRaw(Color{ 0, 0, 0 }, 0.5f);
            drawRect(p.x - 16, top, 32, 5);
            setColorRaw(lerpColor(Color{ 1, 0.2f, 0.2f }, Color{ 1, 0.85f, 0.2f }, p.health), 0.9f);
            drawRect(p.x - 16, top, 32 * p.health, 5);
        }
    }
}

void drawSmoke() {
    for (const Smoke& s : smoke) {
        setColor(Color{ 0.35f, 0.35f, 0.35f }, s.life * 0.45f);
        drawCircle(s.x, s.y, s.r, 14);
    }
}

void drawBirds() {
    glLineWidth(2.0f);
    for (const Bird& b : birds) {
        float flap = sinf(world.t * 10.0f + b.phase) * 7.0f;   // wings go up and down
        setColor(Color{ 0.12f, 0.12f, 0.16f });
        glBegin(GL_LINE_STRIP);
        glVertex2f(b.x - 11, b.y + flap);
        glVertex2f(b.x, b.y);
        glVertex2f(b.x + 11, b.y + flap);
        glEnd();
    }
    glLineWidth(1.0f);
}

void drawRabbits() {
    for (const Rabbit& r : rabbits) {
        float jump = sinf(r.hop * PI) * 14.0f;               // hop = half sine arc
        float x = r.x, y = r.y + jump, d = r.dir;
        setColor(Color{ 0, 0, 0 }, 0.2f);
        drawEllipse(x, r.y, 12, 3, 12);                      // shadow stays on ground
        Color fur = { 0.66f, 0.52f, 0.40f };
        setColor(fur);
        drawEllipse(x, y + 9, 13, 9, 20);                    // body
        drawCircle(x + d * 12, y + 16, 6.5f, 16);            // head
        drawEllipse(x + d * 10, y + 27, 2.2f, 7, 10);        // ears
        drawEllipse(x + d * 14, y + 27, 2.2f, 7, 10);
        setColor(Color{ 0.97f, 0.97f, 0.97f });
        drawCircle(x - d * 13, y + 11, 3.5f, 10);            // tail
        setColor(Color{ 0.1f, 0.1f, 0.1f });
        drawCircle(x + d * 15, y + 17, 1.3f, 6);             // eye
    }
}

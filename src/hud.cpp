// ============================================================================
//  hud.cpp  -  Heads-Up Display drawn on top of the scene with bitmap fonts
// ============================================================================
#include "common.h"
#include "hud.h"
#include "ecosystem.h"
#include "game.h"
#include <cstdio>

static void* FONT_SMALL = GLUT_BITMAP_HELVETICA_12;
static void* FONT_MED   = GLUT_BITMAP_HELVETICA_18;
static void* FONT_BIG   = GLUT_BITMAP_TIMES_ROMAN_24;

static const Color WHITE  = { 1.0f, 1.0f, 1.0f };
static const Color GREY   = { 0.75f, 0.78f, 0.82f };
static const Color YELLOW = { 1.0f, 0.85f, 0.3f };
static const Color RED    = { 1.0f, 0.42f, 0.38f };
static const Color GREEN  = { 0.4f, 0.9f, 0.45f };

static void panel(float x, float y, float w, float h, float alpha = 0.5f) {
    glColor4f(0.0f, 0.0f, 0.05f, alpha);
    drawRect(x, y, w, h);
    glColor4f(1.0f, 1.0f, 1.0f, 0.15f);              // thin border
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

static void text(float x, float y, const std::string& s, Color c, void* font = FONT_MED) {
    setColorRaw(c);
    drawText(x, y, s, font);
}

static void centeredText(float y, const std::string& s, Color c, void* font, float alpha = 1.0f) {
    setColorRaw(c, alpha);
    drawText(WORLD_W / 2 - textWidth(s, font) / 2.0f, y, s, font);
}

// value 0..1 shown as a colored bar
static void bar(float x, float y, float w, float value, Color fill) {
    glColor4f(1, 1, 1, 0.15f);
    drawRect(x, y, w, 10);
    setColorRaw(fill, 0.9f);
    drawRect(x, y, w * clampf(value, 0, 1), 10);
}

static const char* weatherName(Weather w) {
    switch (w) {
        case CLEAR: return "Clear Sky";
        case RAIN:  return "Rain";
        case SNOW:  return "Snow";
        case STORM: return "Thunderstorm";
    }
    return "";
}

static const char* partOfDay() {
    float h = world.timeOfDay;
    if (h >= 5 && h < 7.5f)  return "Dawn";
    if (h >= 7.5f && h < 17) return "Day";
    if (h >= 17 && h < 19.5f) return "Dusk";
    return "Night";
}

// --------------------------------------------------------------------------
static void drawStatusPanel() {
    char buf[128];
    float x = 16, top = WORLD_H - 16, h = 216;
    panel(x, top - h, 310, h);
    float y = top - 24;
    text(x + 12, y, "ECO-SYSTEM & WEATHER SIMULATOR", YELLOW, FONT_SMALL);  y -= 26;

    int hh = (int)world.timeOfDay, mm = (int)((world.timeOfDay - hh) * 60);
    snprintf(buf, sizeof buf, "Time:  %02d:%02d   %s%s", hh, mm, partOfDay(),
             world.timePaused ? "  (paused)" : world.fastForward ? "  >>" : "");
    text(x + 12, y, buf, WHITE);  y -= 24;

    if (world.weather == CLEAR) snprintf(buf, sizeof buf, "Weather:  %s", weatherName(world.weather));
    else snprintf(buf, sizeof buf, "Weather:  %s  (level %d)", weatherName(world.weather), world.intensity);
    text(x + 12, y, buf, WHITE);  y -= 24;

    snprintf(buf, sizeof buf, "Temperature:  %.1f C", world.temperature);
    Color tc = world.temperature < 0 ? Color{ 0.6f, 0.85f, 1.0f } : world.temperature > 32 ? RED : WHITE;
    text(x + 12, y, buf, tc);  y -= 24;

    std::string arrows;
    int n = (int)(fabsf(world.wind) + 0.5f);
    for (int i = 0; i < n; i++) arrows += (world.wind < 0 ? "<" : ">");
    if (n == 0) arrows = "calm";
    snprintf(buf, sizeof buf, "Wind:  %.0f km/h  %s", fabsf(world.wind) * 10.0f, arrows.c_str());
    text(x + 12, y, buf, WHITE);  y -= 26;

    snprintf(buf, sizeof buf, "Soil moisture  %d%%", (int)world.moisture);
    text(x + 12, y, buf, GREY, FONT_SMALL);
    bool badWater = world.moisture < 25 || world.moisture > 85;
    bar(x + 140, y - 1, 155, world.moisture / 100.0f, badWater ? RED : Color{ 0.3f, 0.6f, 1.0f });
    y -= 20;

    snprintf(buf, sizeof buf, "Eco health  %d%%", (int)world.ecoHealth);
    text(x + 12, y, buf, GREY, FONT_SMALL);
    bar(x + 140, y - 1, 155, world.ecoHealth / 100.0f,
        lerpColor(RED, GREEN, world.ecoHealth / 100.0f));
    y -= 22;

    snprintf(buf, sizeof buf, "Plants: %d     Seed [P]: %s  ", plantCount(), seedName(world.seedType));
    std::string s = buf;
    s += world.challenge ? "x" + std::to_string(world.seeds) : "(free)";
    text(x + 12, y, s, GREY, FONT_SMALL);
}

// Blinking warnings so the player knows what is hurting the plants
static void drawWarnings() {
    std::vector<std::string> warn;
    if (world.moisture < 25)    warn.push_back("DROUGHT - plants need rain");
    if (world.moisture > 85)    warn.push_back("FLOOD - too much water");
    if (world.temperature < 0)  warn.push_back("FROST - too cold");
    if (world.temperature > 36) warn.push_back("HEAT - too hot");
    if (burningCount() > 0)     warn.push_back("FIRE - make it rain!");
    if (warn.empty()) return;

    float blink = 0.8f + 0.2f * sinf(world.t * 6.0f);
    float y = WORLD_H - 242;
    panel(16, y - warn.size() * 22 - 4, 310, warn.size() * 22 + 12, 0.7f);
    for (const std::string& w : warn) {
        setColorRaw(RED, blink);
        drawText(28, y - 10, "! " + w, FONT_MED);
        y -= 22;
    }
}

static void drawChallengePanel() {
    if (!world.challenge) return;
    char buf[64];
    float w = 250, x = WORLD_W - w - 16, top = WORLD_H - 16;
    float h = world.event != EV_NONE ? 120 : 96;
    panel(x, top - h, w, h);
    text(x + 12, top - 24, "CHALLENGE MODE", YELLOW, FONT_SMALL);

    int secs = (int)ceilf(world.timeLeft);
    snprintf(buf, sizeof buf, "Time left:  %d:%02d", secs / 60, secs % 60);
    text(x + 12, top - 50, buf, world.timeLeft < 20 ? RED : WHITE);
    snprintf(buf, sizeof buf, "Score:  %d", (int)world.score);
    text(x + 12, top - 76, buf, WHITE);
    if (world.event != EV_NONE) {
        snprintf(buf, sizeof buf, "Event: %s  (%ds)", eventName(world.event), (int)world.eventTimer + 1);
        text(x + 12, top - 102, buf, RED);
    }
}

static void drawHelp() {
    const char* lines[] = {
        "WEATHER          1 / C  Clear      2 / R  Rain      3 / S  Snow      4 / T  Storm",
        "STRENGTH         Up / Down arrows  (or + / -)  change rain & snow intensity",
        "WIND             Left / Right arrows  change wind speed and direction",
        "TIME             N  skip to next day/night      SPACE  pause the clock",
        "LIGHTNING        L  strike lightning (careful - it can start fires!)",
        "MOUSE            Click on the ground: plant a seed    Click in the sky: make a cloud",
        "SEEDS            P  switch seed type: Flower / Oak tree / Pine tree",
        "GAME             G  start the 3-minute Challenge      X  back to Sandbox",
        "OTHER            H  show / hide this help      ESC  quit",
    };
    float w = 820, h = 320, x = (WORLD_W - w) / 2, y = 190;
    panel(x, y, w, h, 0.75f);
    centeredText(y + h - 38, "HOW TO PLAY", YELLOW, FONT_BIG);
    for (int i = 0; i < 9; i++)
        text(x + 30, y + h - 75 - i * 25, lines[i], WHITE, FONT_SMALL);
    centeredText(y + 18, "Plants need: water 25-85%,  temperature 0-36 C,  and no fire.  Keep them happy!",
                 GREEN, FONT_SMALL);
}

static void drawGameOver() {
    char buf[64];
    float w = 560, h = 230, x = (WORLD_W - w) / 2, y = 250;
    panel(x, y, w, h, 0.8f);
    centeredText(y + h - 50, world.won ? "THE VALLEY SURVIVED!" : "THE VALLEY IS LOST...",
                 world.won ? GREEN : RED, FONT_BIG);
    snprintf(buf, sizeof buf, "Final score:  %d", (int)world.score);
    centeredText(y + h - 95, buf, WHITE, FONT_MED);
    snprintf(buf, sizeof buf, "Plants alive: %d", plantCount());
    centeredText(y + h - 125, buf, GREY, FONT_MED);
    centeredText(y + h - 160, std::string("Grade: ") + finalGrade(), YELLOW, FONT_MED);
    centeredText(y + 22, "Press G to play again   or   X for Sandbox", GREY, FONT_SMALL);
}

void drawHUD() {
    drawStatusPanel();
    drawWarnings();
    drawChallengePanel();

    // bottom hint bar
    std::string hint = world.challenge ? "CHALLENGE  |  H: help  |  X: sandbox"
                                       : "SANDBOX  |  H: help  |  G: start the Challenge";
    panel(0, 0, WORLD_W, 26, 0.4f);
    centeredText(8, hint, GREY, FONT_SMALL);

    // banner message (fades out during its last second)
    if (world.messageTimer > 0 && !world.gameOver) {
        float a = clampf(world.messageTimer, 0, 1);
        float w = textWidth(world.message, FONT_BIG) + 40.0f;
        glColor4f(0, 0, 0.05f, 0.5f * a);
        drawRect(WORLD_W / 2 - w / 2, 590, w, 40);
        centeredText(602, world.message, WHITE, FONT_BIG, a);
    }

    if (world.showHelp && !world.gameOver) drawHelp();
    if (world.gameOver) drawGameOver();
}

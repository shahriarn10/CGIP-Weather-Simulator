// ============================================================================
//  common.h  -  Shared headers, constants, the World state and drawing helpers
//  Interactive 2D Eco-System & Weather Simulator  (CSE 402 - CGIP Lab)
// ============================================================================
#pragma once

#define GL_SILENCE_DEPRECATION          // hide macOS "OpenGL is deprecated" warnings
#ifdef __APPLE__
#include <GLUT/glut.h>                  // macOS ships GLUT as a framework
#else
#include <GL/glut.h>                    // Linux / Windows (freeglut)
#endif

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
//  World coordinates: we always draw in a fixed 1280 x 720 "virtual" space.
//  gluOrtho2D maps it onto the real window, so resizing never breaks the scene.
// ---------------------------------------------------------------------------
const float WORLD_W  = 1280.0f;
const float WORLD_H  = 720.0f;
const float GROUND_Y = 200.0f;          // horizon line where the grass starts
const float PI       = 3.14159265f;

// The four weather states of our state machine
enum Weather { CLEAR = 0, RAIN = 1, SNOW = 2, STORM = 3 };

// Random events that can happen in Challenge (game) mode
enum EventType { EV_NONE, EV_HEATWAVE, EV_COLDSNAP, EV_DRYWIND };

struct Color { float r, g, b; };

// ---------------------------------------------------------------------------
//  World: every value that describes the current state of the simulation.
//  One global instance ("world") is shared by all modules.
// ---------------------------------------------------------------------------
struct World {
    // --- time ---
    float t          = 0.0f;   // seconds since program start (used for animation)
    float timeOfDay  = 8.0f;   // 0..24 hours
    float timeSpeed  = 0.25f;  // in-game hours per real second (1 day = 96 s)
    bool  timePaused = false;
    bool  fastForward= false;  // 'N' key: run time fast until day/night flips

    // --- weather ---
    Weather weather  = CLEAR;
    int   intensity  = 3;      // precipitation strength 1..5
    float wind       = 1.0f;   // -5 (left) .. +5 (right)
    float gloom      = 0.0f;   // 0 = bright sky, 1 = dark storm sky (smoothed)
    float cloudCover = 0.0f;   // 0..1, how much the clouds block the sun
    float flash      = 0.0f;   // lightning flash brightness (fades out)

    // --- climate (computed by ecosystem.cpp) ---
    float temperature= 22.0f;  // degrees Celsius
    float moisture   = 55.0f;  // soil moisture 0..100 %
    float snowCover  = 0.0f;   // 0..1, how white the ground is
    float daylight   = 1.0f;   // 0 = night, 1 = full day
    float light      = 1.0f;   // final brightness multiplier for scene colors
    float ecoHealth  = 100.0f; // 0..100 average health of all plants

    // --- game / UI ---
    bool  challenge  = false;  // false = free Sandbox mode, true = Challenge mode
    bool  gameOver   = false;
    bool  won        = false;
    float timeLeft   = 0.0f;   // challenge countdown (seconds)
    float score      = 0.0f;
    int   seeds      = 0;      // seeds the player may plant (challenge only)
    int   seedType   = 0;      // 0 flower, 1 oak tree, 2 pine tree
    EventType event  = EV_NONE;
    float eventTimer = 0.0f;   // how long the current event still lasts
    float nextEvent  = 0.0f;   // countdown until the next random event
    bool  showHelp   = true;

    std::string message;       // big banner text in the middle of the screen
    float messageTimer = 0.0f;
};

extern World world;            // defined in main.cpp

// ---------------------------------------------------------------------------
//  Small math helpers
// ---------------------------------------------------------------------------
float randf(float lo, float hi);                 // random float in [lo, hi]
float lerp(float a, float b, float t);           // linear interpolation
float clampf(float v, float lo, float hi);
float smoothstep(float e0, float e1, float x);   // smooth 0..1 transition
Color lerpColor(Color a, Color b, float t);      // color interpolation

// ---------------------------------------------------------------------------
//  Drawing helpers (all use OpenGL immediate mode primitives)
// ---------------------------------------------------------------------------
void setColor(Color c, float alpha = 1.0f);      // color darkened by day/night light
void setColorRaw(Color c, float alpha = 1.0f);   // color without lighting (sun, HUD...)
void drawCircle(float cx, float cy, float r, int segments = 32);   // GL_TRIANGLE_FAN
void drawEllipse(float cx, float cy, float rx, float ry, int segments = 40);
void drawRect(float x, float y, float w, float h);                 // GL_QUADS
void drawText(float x, float y, const std::string& text,
              void* font = GLUT_BITMAP_HELVETICA_18);
int  textWidth(const std::string& text, void* font = GLUT_BITMAP_HELVETICA_18);
void showMessage(const std::string& text, float seconds = 3.0f);

// ============================================================================
//  Interactive 2D Eco-System & Weather Simulator
//  CSE 402 - Computer Graphics & Image Processing Lab
//  Shahriar Najim (231-115-078)
//
//  main.cpp  -  Window setup, the main loop and keyboard / mouse input
//
//  Program flow (event-driven with GLUT):
//    main()  -> create window, register callbacks, start glutMainLoop()
//    update() runs every 16 ms (about 60 FPS): moves time, weather, ecosystem
//    display() draws the whole frame into the back buffer, then swaps buffers
//    keyboard() / special() / mouse() change the world state
// ============================================================================
#include "common.h"
#include "scene.h"
#include "weather.h"
#include "ecosystem.h"
#include "game.h"
#include "hud.h"
#include <ctime>
#include <algorithm>

World world;                          // the one shared world state

static int   windowW = 1280, windowH = 720;
static int   lastTimeMs = 0;
static float ffRemaining = 0.0f;      // hours left to fast-forward

// ---------------------------------------------------------------------------
//  DISPLAY: draw back-to-front (painter's algorithm), then swap buffers
// ---------------------------------------------------------------------------
void display() {
    drawSky();               // gradient, stars, sun, moon  (also glClear)
    drawMountains();
    drawClouds();
    drawGround();
    drawLake();
    drawBackgroundTrees();
    drawPlants();
    drawRabbits();
    drawSmoke();
    drawBirds();
    drawLightning();
    drawPrecipitation();
    drawFlashOverlay();
    drawHUD();               // HUD is always last so it is on top

    glutSwapBuffers();       // double buffering: show the finished frame
}

// ---------------------------------------------------------------------------
//  UPDATE: called by a GLUT timer about 60 times per second
// ---------------------------------------------------------------------------
void update(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTimeMs) / 1000.0f;           // seconds since last frame
    lastTimeMs = now;
    dt = clampf(dt, 0.0f, 0.05f);                      // avoid huge jumps

    world.t += dt;

    // advance the clock (fast while 'N' fast-forward is active)
    if (!world.timePaused) {
        float hours = (world.fastForward ? 4.0f : world.timeSpeed) * dt;
        world.timeOfDay = fmodf(world.timeOfDay + hours, 24.0f);
        if (world.fastForward) {
            ffRemaining -= hours;
            if (ffRemaining <= 0) world.fastForward = false;
        }
    }

    updateLighting();
    updateWeather(dt);
    updateClimate(dt);
    updateEcosystem(dt);
    updateGame(dt);

    glutPostRedisplay();                               // ask GLUT to call display()
    glutTimerFunc(16, update, 0);                      // schedule the next update
}

// ---------------------------------------------------------------------------
//  INPUT
// ---------------------------------------------------------------------------
static void setWeather(Weather w, const char* name) {
    world.weather = w;
    showMessage(name, 1.5f);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case '1': case 'c': case 'C': setWeather(CLEAR, "Clear sky"); break;
        case '2': case 'r': case 'R': setWeather(RAIN,  "Rain");      break;
        case '3': case 's': case 'S': setWeather(SNOW,  "Snow");      break;
        case '4': case 't': case 'T': setWeather(STORM, "Thunderstorm"); break;

        case '+': case '=': world.intensity = std::min(5, world.intensity + 1); break;
        case '-': case '_': world.intensity = std::max(1, world.intensity - 1); break;

        case 'n': case 'N': {
            // fast-forward to the next morning (7:00) or evening (19:30)
            float target = world.daylight > 0.5f ? 19.5f : 7.0f;
            ffRemaining = fmodf(target - world.timeOfDay + 24.0f, 24.0f);
            world.fastForward = true;
            world.timePaused = false;
            break;
        }
        case ' ': world.timePaused = !world.timePaused; break;
        case 'l': case 'L': triggerLightning(-1); break;
        case 'p': case 'P':
            world.seedType = (world.seedType + 1) % 3;
            showMessage(std::string("Seed: ") + seedName(world.seedType), 1.2f);
            break;
        case 'g': case 'G': startChallenge(); break;
        case 'x': case 'X': startSandbox(); break;
        case 'h': case 'H': world.showHelp = !world.showHelp; break;
        case 27: exit(0);                              // ESC
    }
}

// Arrow keys are "special" keys in GLUT
void special(int key, int, int) {
    switch (key) {
        case GLUT_KEY_LEFT:  world.wind = clampf(world.wind - 0.5f, -5.0f, 5.0f); break;
        case GLUT_KEY_RIGHT: world.wind = clampf(world.wind + 0.5f, -5.0f, 5.0f); break;
        case GLUT_KEY_UP:    world.intensity = std::min(5, world.intensity + 1); break;
        case GLUT_KEY_DOWN:  world.intensity = std::max(1, world.intensity - 1); break;
    }
}

void mouse(int button, int state, int mx, int my) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    if (world.showHelp) { world.showHelp = false; return; }   // first click closes help
    if (world.gameOver) return;

    // convert window pixels (origin top-left) to world coordinates (origin bottom-left)
    float x = mx * WORLD_W / windowW;
    float y = (windowH - my) * WORLD_H / windowH;

    if (y > groundTop(x) + 25) {                       // clicked in the sky
        if (!addPlayerCloud(x, y)) showMessage("Too many clouds - wait a little", 1.5f);
        return;
    }
    if (world.challenge && world.seeds <= 0) {         // clicked on the ground
        showMessage("No seeds left - grow plants to earn more", 2);
        return;
    }
    if (plantSeed(x, y)) {
        if (world.challenge) world.seeds--;
    } else {
        showMessage("Can't plant here", 1.0f);
    }
}

// Keep drawing in the same 1280x720 world coordinates whatever the window size
void reshape(int w, int h) {
    windowW = w;
    windowH = h > 0 ? h : 1;
    glViewport(0, 0, windowW, windowH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WORLD_W, 0, WORLD_H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    srand((unsigned)time(nullptr));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);      // double buffering
    glutInitWindowSize(windowW, windowH);
    glutCreateWindow("Interactive 2D Eco-System & Weather Simulator");

    glEnable(GL_BLEND);                                // allow transparency
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);

    initScene();
    initWeather();
    startSandbox();
    world.messageTimer = 0;                            // keep the help screen clean

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);

    lastTimeMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}

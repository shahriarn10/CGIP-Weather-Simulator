// ============================================================================
//  game.cpp  -  Sandbox mode and Challenge mode
//
//  Challenge rules:
//   * Survive 3 minutes. Nature throws a random event every ~30 seconds.
//   * Score grows every second: (eco health) x (number of plants).
//   * A plant that grows to full size gives +100 points and +1 seed.
//   * You lose if every plant has died and you have no seeds left.
// ============================================================================
#include "common.h"
#include "game.h"
#include "ecosystem.h"

static void resetWorld() {
    world.weather     = CLEAR;
    world.intensity   = 3;
    world.wind        = 1.0f;
    world.timeOfDay   = 8.0f;
    world.temperature = 22.0f;
    world.moisture    = 55.0f;
    world.snowCover   = 0.0f;
    world.event       = EV_NONE;
    world.eventTimer  = 0.0f;
    world.gameOver    = false;
    world.won         = false;
    world.score       = 0.0f;
    world.timePaused  = false;
    world.fastForward = false;
}

void startSandbox() {
    resetWorld();
    world.challenge = false;
    world.seeds = 0;                      // not used in sandbox (unlimited)
    initEcosystem(9);
    showMessage("Sandbox mode - play with the weather!", 3);
}

void startChallenge() {
    resetWorld();
    world.challenge = true;
    world.timeLeft  = CHALLENGE_SECONDS;
    world.seeds     = 5;
    world.nextEvent = 15.0f;              // first event comes quickly
    world.showHelp  = false;
    initEcosystem(7);
    showMessage("CHALLENGE: keep the valley alive for 3 minutes!", 4);
}

const char* eventName(int ev) {
    switch (ev) {
        case EV_HEATWAVE: return "HEATWAVE";
        case EV_COLDSNAP: return "COLD SNAP";
        case EV_DRYWIND:  return "DRY WIND";
        default:          return "";
    }
}

// Picks one of four random events. The player has to react with the weather.
static void triggerRandomEvent() {
    int pick = rand() % 4;
    if (pick == 3) {
        if (startRandomWildfire())
            showMessage("WILDFIRE!  Make it rain to put it out!", 4);
        return;
    }
    world.event = (EventType)(EV_HEATWAVE + pick);
    world.eventTimer = 20.0f;
    if (world.event == EV_HEATWAVE)
        showMessage("HEATWAVE!  Use clouds and rain to cool the valley", 4);
    if (world.event == EV_COLDSNAP)
        showMessage("COLD SNAP!  Frost is coming - avoid snow, wait for the sun", 4);
    if (world.event == EV_DRYWIND)
        showMessage("DRY WIND!  The soil is drying fast - make it rain", 4);
}

const char* finalGrade() {
    float s = world.score;
    if (s >= 3500) return "S  - Legendary Weather Master";
    if (s >= 2600) return "A  - Eco Guardian";
    if (s >= 1800) return "B  - Good Gardener";
    if (s >= 1000) return "C  - Learning the Skies";
    return "D  - Try again!";
}

void updateGame(float dt) {
    // the banner message fades out
    if (world.messageTimer > 0) world.messageTimer -= dt;

    // current event runs out
    if (world.eventTimer > 0) {
        world.eventTimer -= dt;
        if (world.eventTimer <= 0) { world.event = EV_NONE; showMessage("The event is over", 2); }
    }

    if (!world.challenge || world.gameOver) return;

    world.timeLeft -= dt;
    world.score    += world.ecoHealth / 100.0f * plantCount() * 1.5f * dt;

    world.nextEvent -= dt;
    if (world.nextEvent <= 0 && world.event == EV_NONE) {
        triggerRandomEvent();
        world.nextEvent = randf(25.0f, 35.0f);
    }

    if (world.timeLeft <= 0) {
        world.timeLeft = 0;
        world.gameOver = true;
        world.won      = true;
        world.event    = EV_NONE;
        world.score   += plantCount() * 50;              // survivor bonus
    } else if (plantCount() == 0 && world.seeds == 0) {
        world.gameOver = true;
        world.won      = false;
        world.event    = EV_NONE;
    }
}

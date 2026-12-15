// ============================================================================
//  scene.h  -  Static scenery: sky, sun, moon, stars, mountains, ground, lake,
//              background trees, and tree shapes reused by the ecosystem
// ============================================================================
#pragma once
#include "common.h"

void initScene();
void updateLighting();           // day/night brightness from the time of day

void drawSky();                  // gradient sky + stars + sun + moon
void drawMountains();
void drawGround();
void drawLake();
void drawBackgroundTrees();
void drawFlashOverlay();         // white screen flash when lightning strikes

float groundTop(float x);        // height of the grass edge at position x
bool  isInLake(float x, float y);
Color grassColor();
Color leafColor(Color healthy, float health);

// Swaying angle (degrees) of a tree in the wind. flex: 0 stiff .. 1 bendy
float swayAngle(float phase, float flex);

// Tree shapes drawn at (x, y) = bottom of the trunk
void drawOak (float x, float y, float scale, float sway, Color leaves);
void drawPine(float x, float y, float scale, float sway, Color leaves);

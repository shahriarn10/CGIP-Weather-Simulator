// ============================================================================
//  weather.h  -  Particle system (rain, snow, splashes), clouds and lightning
// ============================================================================
#pragma once

void initWeather();                       // build the particle pool and clouds
void updateWeather(float dt);             // move everything by dt seconds

void drawClouds();
void drawPrecipitation();                 // rain streaks / snowflakes / splashes
void drawLightning();

void triggerLightning(float x);           // strike at x (x < 0 means random)
bool addPlayerCloud(float x, float y);    // mouse click in the sky

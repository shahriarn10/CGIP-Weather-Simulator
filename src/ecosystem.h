// ============================================================================
//  ecosystem.h  -  Climate model, plants, wildfire, birds and rabbits
// ============================================================================
#pragma once

void initEcosystem(int startPlants);      // remove everything, plant a few
void updateClimate(float dt);             // temperature, soil moisture, snow
void updateEcosystem(float dt);           // plants grow / suffer, animals move

void drawPlants();                        // plants + their flames
void drawRabbits();
void drawBirds();
void drawSmoke();

bool plantSeed(float x, float y);         // returns false if the spot is invalid
void strikeGround(float x, float y);      // lightning hit: may start a fire
bool startRandomWildfire();

int  plantCount();
int  burningCount();
const char* seedName(int type);           // "Flower", "Oak tree", "Pine tree"

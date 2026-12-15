// ============================================================================
//  game.h  -  Sandbox mode and Challenge mode (timer, score, random events)
// ============================================================================
#pragma once

const float CHALLENGE_SECONDS = 180.0f;   // 3 minutes

void startSandbox();                // free play, nothing to lose
void startChallenge();              // "Keep the valley alive" game
void updateGame(float dt);          // events, score, win / lose checks
const char* eventName(int ev);
const char* finalGrade();

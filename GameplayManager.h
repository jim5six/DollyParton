#ifndef GAMEPLAY_MANAGER_H
#define GAMEPLAY_MANAGER_H

#include "RPU.h"

class AudioHandler;


void Gameplay_Initialize(AudioHandler &audioHandler);

void Gameplay_StartBall(unsigned long playerUp);
void Gameplay_EndBall();
byte Gameplay_GetAdjacentDisplayIndex(byte currentPlayer);
void Gameplay_ShowSongModeNumberOnCredits();
byte Gameplay_UpdateScoreDisplays(bool finishAnimation = false, bool flashCurrent = false, bool dashCurrent = false);
bool Gameplay_ManageGameMode();
void Gameplay_HandleSwitches(byte switchHit);
void Gameplay_ShowLamps();
void Gameplay_PlayAmbientMusic();

void Gameplay_ConfigureBallSave(unsigned long durationMs, byte numberOfSaves = 0xFF);
void Gameplay_StartBallSave();
bool Gameplay_BallSaveIsActive();
void Gameplay_EndBallSave();
bool Gameplay_PlayfieldValidated();
byte Gameplay_GetActiveBonusX();

bool Gameplay_CustomBonusCount(bool curStateChanged);

#endif

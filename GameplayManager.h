#ifndef GAMEPLAY_MANAGER_H
#define GAMEPLAY_MANAGER_H

#include <stdint.h>

class AudioHandler;


void Gameplay_Initialize(AudioHandler &audioHandler);

void Gameplay_StartBall(uint32_t playerUp);
void Gameplay_EndBall();
uint8_t Gameplay_GetAdjacentDisplayIndex(uint8_t currentPlayer);
bool Gameplay_ManageGameMode();
void Gameplay_HandleSwitches(uint8_t switchHit);
void Gameplay_ShowLamps();

void Gameplay_ConfigureBallSave(uint32_t durationMs, uint8_t numberOfSaves = 0xFF);
void Gameplay_StartBallSave();
bool Gameplay_BallSaveIsActive();
void Gameplay_EndBallSave();
bool Gameplay_PlayfieldValidated();
uint8_t Gameplay_GetActiveBonusX();

#endif

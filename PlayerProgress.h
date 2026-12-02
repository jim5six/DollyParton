#ifndef PLAYER_PROGRESS_H
#define PLAYER_PROGRESS_H

#include <stdint.h>
#include "DollyParton.h"

#ifndef PLAYER_PROGRESS_MAX_PLAYERS
#define PLAYER_PROGRESS_MAX_PLAYERS 4
#endif

#include "RPU.h"

enum SongMode
{
    SONG_MODE_JOLENE = 0,           // Pops
    SONG_MODE_COAT_OF_MANY_COLORS,  // Saucer
    SONG_MODE_JOSHUA,               // Spinner
    SONG_MODE_ISLANDS,              // Inlines
    SONG_MODE_DUMB_BLONDE,          // Standups
    SONG_MODE_COUNT,
    SONG_MODE_NONE,
};

void Player_ResetGame();
void Player_ResetForBall(byte playerNumber);

unsigned long Player_GetScore(byte playerNumber);
void Player_SetScore(byte playerNumber, unsigned long score);
void Player_AddScore(byte playerNumber, unsigned long points);

byte Player_GetBonus(byte playerNumber);
void Player_SetBonus(byte playerNumber, byte bonusToAdd);
void Player_AddBonus(byte playerNumber, byte bonusToAdd);

void Player_SpotNextDollyLetter(byte playerNumber);
bool Player_IsDollyLetterSpotted(byte playerNumber, DollyLetter letter);
bool Player_IsPartonLetterSpotted(byte playerNumber, PartonLetter letter);
void Player_SpotPartonLetter(byte playerNumber, PartonLetter letter);

SongMode Player_GetLitSongMode(byte playerNumber);
void Player_CycleLitSongMode(byte playerNumber);
void Player_SetSongModePlayed(byte playerNumber, SongMode songMode);
bool Player_HasSongModeBeenPlayed(byte playerNumber, SongMode songMode);
void Player_ResetSongModePlayed(byte playerNumber, SongMode songMode);

#endif
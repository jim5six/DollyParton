#include "PlayerProgress.h"

static byte bonus[PLAYER_PROGRESS_MAX_PLAYERS];
static SongMode litSongMode[PLAYER_PROGRESS_MAX_PLAYERS];
static bool songModesPlayed[PLAYER_PROGRESS_MAX_PLAYERS][SONG_MODE_COUNT];
static bool dollyLettersProgress[PLAYER_PROGRESS_MAX_PLAYERS][DOLLY_LETTERS_COUNT];
static bool partonLettersProgress[PLAYER_PROGRESS_MAX_PLAYERS][PARTON_LETTERS_COUNT];

void Player_ResetGame()
{
    for (byte player = 0; player < PLAYER_PROGRESS_MAX_PLAYERS; ++player)
    {
        bonus[player] = 0;

        for (byte letter = 0; letter < DOLLY_LETTERS_COUNT; ++letter)
            dollyLettersProgress[player][letter] = false;

        for (byte letter = 0; letter < PARTON_LETTERS_COUNT; ++letter)
            partonLettersProgress[player][letter] = false;

        litSongMode[player] = SONG_MODE_JOLENE;

        for (byte songMode = 0; songMode < SONG_MODE_COUNT; ++songMode)
            songModesPlayed[player][songMode] = false;
    }
}

byte Player_GetBonus(byte playerNumber)
{
    if (playerNumber >= PLAYER_PROGRESS_MAX_PLAYERS)
        return 0;

    byte dollyBonusTotal = 1;
    for (byte letter = 0; letter < DOLLY_LETTERS_COUNT; ++letter)
    {
        if (dollyLettersProgress[playerNumber][letter])
            ++dollyBonusTotal;
    }

    for (byte letter = 0; letter < PARTON_LETTERS_COUNT; ++letter)
    {
        if (partonLettersProgress[playerNumber][letter])
            ++dollyBonusTotal;
    }

    return dollyBonusTotal + bonus[playerNumber];
}

void Player_SetBonus(byte playerNumber, byte bonusToAdd)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS)
        bonus[playerNumber] = bonusToAdd;
}

void Player_AddBonus(byte playerNumber, byte bonusToAdd)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS)
        bonus[playerNumber] += bonusToAdd;
}

void Player_SpotNextDollyLetter(byte playerNumber)
{
    // Spot the next unlit letter
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS)
    {
        for (byte letter = 0; letter < DOLLY_LETTERS_COUNT; letter++)
        {
            if (!dollyLettersProgress[playerNumber][letter])
            {
                dollyLettersProgress[playerNumber][letter] = true;
                break;
            }
        }
    }
}


void Player_ResetDollyLetters(byte playerNumber)
{
    if (playerNumber >= PLAYER_PROGRESS_MAX_PLAYERS)
        return;

    for (byte letter = 0; letter < DOLLY_LETTERS_COUNT; ++letter)
    {
        if (!dollyLettersProgress[playerNumber][letter])
        {
            dollyLettersProgress[playerNumber][letter] = true;
            break;
        }
    }
}

bool Player_IsDollyLetterSpotted(byte playerNumber, DollyLetter letter)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && letter < DOLLY_LETTERS_COUNT)
        return dollyLettersProgress[playerNumber][letter];

    return false;
}

bool Player_IsPartonLetterSpotted(byte playerNumber, PartonLetter letter)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && letter < PARTON_LETTERS_COUNT)
        return partonLettersProgress[playerNumber][letter];

    return false;
}

void Player_SpotPartonLetter(byte playerNumber, PartonLetter letter)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && letter < PARTON_LETTERS_COUNT)
        partonLettersProgress[playerNumber][letter] = true;
}

SongMode Player_GetLitSongMode(byte playerNumber)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS)
        return litSongMode[playerNumber];

    return SONG_MODE_NONE;
}

void Player_CycleLitSongMode(byte playerNumber)
{
    if (playerNumber >= PLAYER_PROGRESS_MAX_PLAYERS)
        return;

    SongMode nextSongMode = static_cast<SongMode>((litSongMode[playerNumber] + 1) % SONG_MODE_COUNT);
    bool allSongModesPlayed = true;
    for (byte songMode = 0; songMode < SONG_MODE_COUNT; ++songMode)
    {
        if (!songModesPlayed[playerNumber][songMode])
        {
            allSongModesPlayed = false;
            break;
        }
    }

    if (!allSongModesPlayed)
    {
        for (byte offset = 1; offset <= SONG_MODE_COUNT; ++offset)
        {
            SongMode candidate = static_cast<SongMode>((litSongMode[playerNumber] + offset) % SONG_MODE_COUNT);
            if (!songModesPlayed[playerNumber][candidate])
            {
                litSongMode[playerNumber] = candidate;
                return;
            }
        }
    }

    litSongMode[playerNumber] = nextSongMode;
}

void Player_SetSongModePlayed(byte playerNumber, SongMode songMode)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && songMode < SONG_MODE_COUNT)
        songModesPlayed[playerNumber][songMode] = true;
}

bool Player_HasSongModeBeenPlayed(byte playerNumber, SongMode songMode)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && songMode < SONG_MODE_COUNT)
        return songModesPlayed[playerNumber][songMode];

    return false;
}

void Player_ResetSongModePlayed(byte playerNumber, SongMode songMode)
{
    if (playerNumber < PLAYER_PROGRESS_MAX_PLAYERS && songMode < SONG_MODE_COUNT)
        songModesPlayed[playerNumber][songMode] = false;
}
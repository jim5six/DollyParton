#include "GameplayManager.h"
#include "DollyParton.h"
#include "DisplayHandler.h"
#include "AudioHandler.h"
#include "PlayerProgress.h"
#include "SoundIDs.h"
#include "LampAnimationAPI.h"

// temp flag to let me test modes easier
#define MODE_DEBUG 1

enum GameplayModuleMode
{
    GAME_MODE_SKILL_SHOT,
    GAME_MODE_UNSTRUCTURED_PLAY,
    GAME_MODE_SONG
};

enum SongBonusAwardPhase
{
    SONG_BONUS_AWARD_IDLE,
    SONG_BONUS_AWARD_NOTIFICATION_DELAY,
    SONG_BONUS_AWARD_SCROLLING,
    SONG_BONUS_AWARD_APPLAUSE
};

// Use extern to bring in the globals from the main .ino file so we can modify them here
extern unsigned long CurrentTime; // use the time from the main file
extern unsigned long CurrentScores[RPU_NUMBER_OF_PLAYERS_ALLOWED];
extern byte CurrentPlayer;
extern byte CurrentBallInPlay;
extern byte MaxTiltWarnings;
extern byte NumTiltWarnings;
extern byte SaucerSolenoidStrength;

static const unsigned long BALL_SAVE_GRACE_PERIOD = 2000;
static const unsigned long skillShotDurationMs = 10000;
static const unsigned long songBonusNotificationDelayMs = 2500;
static const unsigned long songBonusApplauseDurationMs = 3000;
static const byte maxSongBonusesAllowed = 1;

static GameplayModuleMode currentMode = GAME_MODE_SKILL_SHOT;
static unsigned long currentModeStartTime = 0;

static SongMode activeSong = SONG_MODE_NONE;
static unsigned long songMusicStartTime = 0;
static unsigned long accumulatedSongBonus = 0;
static unsigned long songBonusAwardAmount = 0;
static byte songBonusAwardDisplay = 0;
static unsigned long songBonusPhaseStartTime = 0;
static SongBonusAwardPhase songBonusAwardPhase = SONG_BONUS_AWARD_IDLE;
static byte songBonusesAwarded = 0;

static unsigned long ballSaveDurationMs = 15000;
static unsigned long ballSaveEndTime = 0;
static byte numberOfBallSavesAllowed = 0xFF;
static byte numberOfBallSavesRemaining = 0;
static byte playfieldMultiplier = 1;
static bool samePlayerShootsAgain = false;
static bool spinnerIsLit = false;
static bool dollyTargets1k = false;
static bool partonSaucer5k = false;
static byte NumberOfSpins = 0;
static byte NumberofPopHits = 0;
static byte NumberofDollyHits = 0;
static byte NumberofSaucerHits = 0;
static byte Numberof9to5Hits = 0;

static unsigned long lastSwitchHitTime = 0;
static unsigned long ballFirstSwitchHitTime = 0;
static bool ballDollyStandupProgress[DOLLY_LETTERS_COUNT] = {};
static byte scoreDisplayOverrideDisplay = 0xFF;
static bool songBonusScrollStarted = false;
static bool bonusCountActive = false;

// Bonus count fields
static byte ballBonusX = 1;
static unsigned long CountdownStartTime = 0;
static unsigned long LastCountdownReportTime = 0;
static unsigned long BonusCountDownEndTime = 0;
static unsigned long CountdownDelayTime = 130;
static byte TotalBonus = 0;

static AudioHandler *audio = 0;

static void SetMode(GameplayModuleMode newMode);
static void ShowShootAgainLamp();
static void ShowSpinnerLamp();
static void ShowSaucerLamps();
static void ShowDollyTargetLamps();
static void ShowPopBumperLamps();
static void Show9to5Lamps();
static void ShowDollyBonusLamps();
static void LightPartonBonusLamps();
static void ShowPartonBonusLamps();
static void ShowBonusXLamps();
static void ShowSuperBonusAndSpecialLights();
static void AddToCurrentScore(unsigned long points, bool useMultiplier = true);
static void AddToSongBonus(unsigned long points);
static void ValidateAndRegisterPlayfieldSwitch(bool endsSkillShot = true);
static void PlaySound(unsigned short soundIndex);
static void SpotDollyStandupLetter(DollyLetter letter);
static void AdvanceBonusX();
static void StartSongMode();
static bool SongModeIsActive();
static void CompleteSongBonusCountdown();

/**************************************************************
 *
 *    Private (static) functions
 *
 */

void Gameplay_Initialize(AudioHandler &audioHandler)
{
    audio = &audioHandler;
}

static void SetMode(GameplayModuleMode newMode)
{
    currentMode = newMode;
    currentModeStartTime = CurrentTime;
}

static void PlaySound(unsigned short soundIndex)
{
    if (audio != 0)
        audio->PlaySound(soundIndex, AUDIO_PLAY_TYPE_WAV_TRIGGER);
}

bool Gameplay_BallSaveIsActive()
{
    return (ballSaveEndTime && 
        CurrentTime < ballSaveEndTime + BALL_SAVE_GRACE_PERIOD &&
        numberOfBallSavesRemaining > 0);
}

void Gameplay_StartBallSave()
{
    ballSaveEndTime = CurrentTime + ballSaveDurationMs;
    numberOfBallSavesRemaining = 1;
}

void Gameplay_StartBall(unsigned long playerUp)
{
    CurrentPlayer = playerUp;
    ballFirstSwitchHitTime = 0; // Reset the first switch hit time
    lastSwitchHitTime = 0;
    ballSaveEndTime = 0;
    SetMode(GAME_MODE_SKILL_SHOT);
    numberOfBallSavesAllowed = 0xFF;
    ballBonusX = 1;
    spinnerIsLit = false;
    activeSong = SONG_MODE_NONE;
    accumulatedSongBonus = 0;
    songBonusAwardAmount = 0;
    songBonusAwardDisplay = 0;
    songBonusPhaseStartTime = 0;
    songBonusAwardPhase = SONG_BONUS_AWARD_IDLE;
    songBonusScrollStarted = false;
    bonusCountActive = false;
    dollyTargets1k = false;
    partonSaucer5k = false;
    NumberOfSpins = 0;
    NumberofPopHits = 0;
    NumberofDollyHits = 0;
    NumberofSaucerHits = 0;
    Numberof9to5Hits = 0;

    for (byte i = 0; i < DOLLY_LETTERS_COUNT; i++)
    {
        ballDollyStandupProgress[i] = false;
    }

    // If the song mode for this player has already been played (AKA drained mid-song), cycle to the next one
    if (Player_HasSongModeBeenPlayed(CurrentPlayer, Player_GetLitSongMode(CurrentPlayer)))
    {
        Player_CycleLitSongMode(CurrentPlayer);
    }
    Gameplay_ShowSongModeNumberOnCredits();
}

void Gameplay_EndBall()
{
    // Do this just so we are sure to leave a song mode
    SetMode(GAME_MODE_UNSTRUCTURED_PLAY);
    audio->StopAllMusic();
}

static void CompleteSongBonusCountdown()
{
    AddToCurrentScore(songBonusAwardAmount, false);
    accumulatedSongBonus = 0;
    songBonusAwardAmount = 0;
    songBonusAwardPhase = SONG_BONUS_AWARD_APPLAUSE;
    songBonusPhaseStartTime = CurrentTime;
    songBonusScrollStarted = false;
    Player_CycleLitSongMode(CurrentPlayer);
    Gameplay_ShowSongModeNumberOnCredits();
    audio->StopAllMusic();
    PlaySound(SOUND_EFFECT_APPLAUSE_SHORT);
}

// Get the index of the available display to the left or right.
byte Gameplay_GetAdjacentDisplayIndex(byte CurrentPlayer)
{
    if (CurrentPlayer == 0)
    {
        return 1;
    }
    else if (CurrentPlayer == 1)
    {
        return 0;
    }
    else if (CurrentPlayer == 2)
    {
        return 3;
    }
    else
    {
        return 2;
    }
}

void Gameplay_ShowSongModeNumberOnCredits()
{
    byte songModeNumber = static_cast<byte>(Player_GetLitSongMode(CurrentPlayer)) + 1;
    RPU_SetDisplayCredits(songModeNumber, true, true);
}

// The main gameplay handler that should be called every cycle while in game mode.
// Returns TRUE if the ball is still in play
bool Gameplay_ManageGameMode()
{
    if (!Gameplay_BallSaveIsActive())
    {
        ballSaveEndTime = 0; // TODO: Can do this cleaner, but other code uses end time as 0 to show it's not active
    }

    // End skill shot mode after 10 seconds, if the player hasn't hit a switch yet
    if (currentMode == GAME_MODE_SKILL_SHOT)
    {
        if (CurrentTime - currentModeStartTime > skillShotDurationMs)
        {
            SetMode(GAME_MODE_UNSTRUCTURED_PLAY);
        }
    }

    if (songMusicStartTime && activeSong != SONG_MODE_NONE && CurrentTime > songMusicStartTime)
    {
        songMusicStartTime = 0;
        byte songNum = static_cast<byte>(activeSong);
        audio->PlayBackgroundSong(SOUND_EFFECT_JOLENE + songNum);
    }

    // If all Parton letters are spotted, light the saucer for 5k
    if (partonSaucer5k == false &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_P) &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_A) &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_R) &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_T) &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_O) &&
        Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_N))
    {
        partonSaucer5k = true;
    }

    if (songBonusAwardPhase == SONG_BONUS_AWARD_NOTIFICATION_DELAY &&
        CurrentTime - songBonusPhaseStartTime >= songBonusNotificationDelayMs)
    {
        songBonusAwardPhase = SONG_BONUS_AWARD_SCROLLING;
    }
    else if (songBonusAwardPhase == SONG_BONUS_AWARD_APPLAUSE &&
             CurrentTime - songBonusPhaseStartTime >= songBonusApplauseDurationMs)
    {
        Gameplay_PlayAmbientMusic();
        songBonusAwardPhase = SONG_BONUS_AWARD_IDLE;
        songBonusesAwarded += 1;

        if (songBonusesAwarded >= maxSongBonusesAllowed)
        {
            SetMode(GAME_MODE_UNSTRUCTURED_PLAY);
            activeSong = SONG_MODE_NONE;
        }
    }
    return true;
}

void Gameplay_HandleSwitches(byte switchHit)
{
    switch (switchHit)
    {

    case SW_T_POP_BUMPER:
        AddToCurrentScore(10);
        PlaySound(SOUND_EFFECT_SNARE);
        if (activeSong == SONG_MODE_JOLENE)
        {
            NumberofPopHits += 1;
            RPU_SetDisplayBallInPlay(NumberofPopHits);

            if (NumberofPopHits > 0 && NumberofPopHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofPopHits > 5 && NumberofPopHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofPopHits > 10 && NumberofPopHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofPopHits > 15 && NumberofPopHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofPopHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_L_POP_BUMPER:
        AddToCurrentScore(20);
        PlaySound(SOUND_EFFECT_BASS);
        if (activeSong == SONG_MODE_JOLENE)
        {
            NumberofPopHits += 1;
            RPU_SetDisplayBallInPlay(NumberofPopHits);

            if (NumberofPopHits > 0 && NumberofPopHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofPopHits > 5 && NumberofPopHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofPopHits > 10 && NumberofPopHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofPopHits > 15 && NumberofPopHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofPopHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_B_POP_BUMPER:
        AddToCurrentScore(30);
        PlaySound(SOUND_EFFECT_HIGHHAT);
        if (activeSong == SONG_MODE_JOLENE)
        {
            NumberofPopHits += 1;
            RPU_SetDisplayBallInPlay(NumberofPopHits);

            if (NumberofPopHits > 0 && NumberofPopHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofPopHits > 5 && NumberofPopHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofPopHits > 10 && NumberofPopHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofPopHits > 15 && NumberofPopHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofPopHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_LEFT_INLANE:
        if (RPU_ReadLampState(LAMP_L_INLANE))
        {
            AddToCurrentScore(5000);
        }
        else
        {
            AddToCurrentScore(600);
        }
        PlaySound(SOUND_EFFECT_LOW_E_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_RIGHT_INLANE:
        if (RPU_ReadLampState(LAMP_R_INLANE))
        {
            AddToCurrentScore(5000);
        }
        else
        {
            AddToCurrentScore(600);
        }
        PlaySound(SOUND_EFFECT_LOW_E_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_LEFT_OUTLANE:
        if (RPU_ReadLampState(LAMP_L_OUTLANE))
        {
            // AwardSpecial();
        }
        else
        {
            AddToCurrentScore(1000);
        }
        PlaySound(SOUND_EFFECT_BASS);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_RIGHT_OUTLANE:
        if (RPU_ReadLampState(LAMP_R_OUTLANE))
        {
            // AwardSpecial();
        }
        else
        {
            AddToCurrentScore(1000);
        }
        PlaySound(SOUND_EFFECT_BASS);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_LOWER_L_TARGET:
        AddToCurrentScore(500);
        PlaySound(SOUND_EFFECT_G_STRING);
        if (!SongModeIsActive())
        {
            Player_CycleLitSongMode(CurrentPlayer);
            Gameplay_ShowSongModeNumberOnCredits();
            audio->QueuePrioritizedNotification(SOUND_EFFECT_SONG_MODE_CHANGED, 0, 10, CurrentTime);
        }
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_LOWER_R_LANE:
        if (SongModeIsActive() && accumulatedSongBonus > 0)
        {
            if (songBonusAwardPhase == SONG_BONUS_AWARD_IDLE)
            {
                songBonusAwardPhase = SONG_BONUS_AWARD_NOTIFICATION_DELAY;
                songBonusPhaseStartTime = CurrentTime;
                songBonusAwardDisplay = Gameplay_GetAdjacentDisplayIndex(CurrentPlayer);
                songBonusAwardAmount = accumulatedSongBonus;
                RPU_SetDisplayBallInPlay(CurrentBallInPlay);
                audio->QueuePrioritizedNotification(SOUND_EFFECT_SONG_MODE_COMPLETE, 0, 10, CurrentTime);
                RPU_PushToTimedSolenoidStack(SOL_DROP_BANK_RESET, 10, CurrentTime + 1000, true);
                RPU_SetLampState(LAMP_SPINNER_1K, 0, 0, 0);
            }
        }
        else
        {
            AddToCurrentScore(5000);
            PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        }
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_LEFT_SLING:
        AddToCurrentScore(100);
        PlaySound(SOUND_EFFECT_A_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_RIGHT_SLING:
        AddToCurrentScore(100);
        PlaySound(SOUND_EFFECT_B_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_DROP_1:
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_EB_DROP_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        else
        {
            AddToCurrentScore(500);
            spinnerIsLit = true;
        }
        PlaySound(SOUND_EFFECT_G_STRING);
        ValidateAndRegisterPlayfieldSwitch();

        if (MODE_DEBUG)
        {
            // For testing, let's start a song mode when the drop 1 target is hit
            if (!SongModeIsActive())
            {
                StartSongMode();
            }
        }
        break;

    case SW_DROP_2:
        AdvanceBonusX();
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_EB_DROP_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        else
        {
            AddToCurrentScore(500);
        }
        
        PlaySound(SOUND_EFFECT_A_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_DROP_3:
        AdvanceBonusX();
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_EB_DROP_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        else
        {
            AddToCurrentScore(500);
        }PlaySound(SOUND_EFFECT_B_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_DROP_4:
        AdvanceBonusX();
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_EB_DROP_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        else
        {
            AddToCurrentScore(500);
            RPU_SetLampState(LAMP_20K_DROP_TARGET, 1, 0, 0);
        }
        PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_SUPERSTAR:
        if (RPU_ReadLampState(LAMP_20K_DROP_TARGET))
        {
            AddToCurrentScore(20000);
            RPU_SetLampState(LAMP_20K_DROP_TARGET, 0, 0, 0);
            PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        }
        else
        {
            AddToCurrentScore(5000);
            PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        }
        
        if (RPU_ReadLampState(LAMP_EB_DROP_TARGET))
        {
            AddToCurrentScore(5000);
            RPU_SetLampState(LAMP_EB_DROP_TARGET, 0, 0, 0);
            PlaySound(SOUND_EFFECT_APPLAUSE_SHORT);
        }
        
        if (!SongModeIsActive())
        {
            PlaySound(SOUND_EFFECT_SONG_MODE_START);
            StartSongMode();
        }
        break;

    case SW_RUBBER:
        AddToCurrentScore(30);
        PlaySound(SOUND_EFFECT_SNARE);
        break;

    case SW_D:
        if (activeSong == SONG_MODE_DUMB_BLONDE)
        {
            NumberofDollyHits += 1;
            RPU_SetDisplayBallInPlay(NumberofDollyHits);

            if (NumberofDollyHits > 0 && NumberofDollyHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofDollyHits > 5 && NumberofDollyHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofDollyHits > 10 && NumberofDollyHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofDollyHits > 15 && NumberofDollyHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofDollyHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_D_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        
        if (dollyTargets1k)
        {
            AddToCurrentScore(1000);
        }
        else
        {
            AddToCurrentScore(400);
        }
        PlaySound(SOUND_EFFECT_LOW_E_STRING);
        SpotDollyStandupLetter(DOLLY_D);

        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_O:
        if (activeSong == SONG_MODE_DUMB_BLONDE)
        {
            NumberofDollyHits += 1;
            RPU_SetDisplayBallInPlay(NumberofDollyHits);

            if (NumberofDollyHits > 0 && NumberofDollyHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofDollyHits > 5 && NumberofDollyHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofDollyHits > 10 && NumberofDollyHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofDollyHits > 15 && NumberofDollyHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofDollyHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_O_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }

        if (dollyTargets1k)
        {
            AddToCurrentScore(1000);
        }
        else
        {
            AddToCurrentScore(400);
        }
        PlaySound(SOUND_EFFECT_G_STRING);
        SpotDollyStandupLetter(DOLLY_O);

        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_L1:
        if (activeSong == SONG_MODE_DUMB_BLONDE)
        {
            NumberofDollyHits += 1;
            RPU_SetDisplayBallInPlay(NumberofDollyHits);

            if (NumberofDollyHits > 0 && NumberofDollyHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofDollyHits > 5 && NumberofDollyHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofDollyHits > 10 && NumberofDollyHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofDollyHits > 15 && NumberofDollyHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofDollyHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_L1_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        
        if (dollyTargets1k)
        {
            AddToCurrentScore(1000);
        }
        else
        {
            AddToCurrentScore(400);
        }
        PlaySound(SOUND_EFFECT_A_STRING);
        SpotDollyStandupLetter(DOLLY_L1);

        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_L2:
        if (activeSong == SONG_MODE_DUMB_BLONDE)
        {
            NumberofDollyHits += 1;
            RPU_SetDisplayBallInPlay(NumberofDollyHits);

            if (NumberofDollyHits > 0 && NumberofDollyHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofDollyHits > 5 && NumberofDollyHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofDollyHits > 10 && NumberofDollyHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofDollyHits > 15 && NumberofDollyHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofDollyHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_L2_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        
        if (dollyTargets1k)
        {
            AddToCurrentScore(1000);
        }
        else
        {
            AddToCurrentScore(400);
        }
        PlaySound(SOUND_EFFECT_B_STRING);
        SpotDollyStandupLetter(DOLLY_L2);

        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_Y:
        if (activeSong == SONG_MODE_DUMB_BLONDE)
        {
            NumberofDollyHits += 1;
            RPU_SetDisplayBallInPlay(NumberofDollyHits);

            if (NumberofDollyHits > 0 && NumberofDollyHits < 6)
            {
                AddToSongBonus(2000);
            }
            if (NumberofDollyHits > 5 && NumberofDollyHits < 11)
            {
                AddToSongBonus(2500);
            }
            if (NumberofDollyHits > 10 && NumberofDollyHits < 16)
            {
                AddToSongBonus(3000);
            }
            if (NumberofDollyHits > 15 && NumberofDollyHits < 21)
            {
                AddToSongBonus(3500);
            }
            if (NumberofDollyHits > 20)
            {
                AddToSongBonus(4000);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_Y_TARGET))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
        }
        
        if (dollyTargets1k)
        {
            AddToCurrentScore(1000);
        }
        else
        {
            AddToCurrentScore(400);
        }
        PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        SpotDollyStandupLetter(DOLLY_Y);

        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_SPINNER:
        if (spinnerIsLit)
        {
            AddToCurrentScore(1000);
            PlaySound(SOUND_EFFECT_HIGH_E_STRING);
        }
        else
        {
            AddToCurrentScore(100);
            PlaySound(SOUND_EFFECT_LOW_E_STRING);
        }
        if (activeSong == SONG_MODE_JOSHUA)
        {
            NumberOfSpins += 1;
            RPU_SetDisplayBallInPlay(NumberOfSpins);

            if (NumberOfSpins > 0 && NumberOfSpins < 11)
            {
                AddToSongBonus(500);
            }
            if (NumberOfSpins > 10 && NumberOfSpins < 21)
            {
                AddToSongBonus(1000);
            }
            if (NumberOfSpins > 20 && NumberOfSpins < 31)
            {
                AddToSongBonus(1500);
            }
            if (NumberOfSpins > 30 && NumberOfSpins < 41)
            {
                AddToSongBonus(2000);
            }
            if (NumberOfSpins > 40)
            {
                AddToSongBonus(2500);
            }
        }
        
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_SPINNER_1K))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 11)
                {
                    AddToSongBonus(1000);
                }
                if (Numberof9to5Hits > 10 && Numberof9to5Hits < 21)
                {
                    AddToSongBonus(2000);
                }
                if (Numberof9to5Hits > 20 && Numberof9to5Hits < 31)
                {
                    AddToSongBonus(3000);
                }
                if (Numberof9to5Hits > 30 && Numberof9to5Hits < 41)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 40)
                {
                    AddToSongBonus(5000);
                }
        }
        
        ValidateAndRegisterPlayfieldSwitch();
        break;

    case SW_SAUCER:
        if (activeSong == SONG_MODE_COAT_OF_MANY_COLORS)
        {
            NumberofSaucerHits += 1;
            RPU_SetDisplayBallInPlay(NumberofSaucerHits);

            if (NumberofSaucerHits > 0 && NumberofSaucerHits < 3)
            {
                AddToSongBonus(3000);
            }
            if (NumberofSaucerHits > 2 && NumberofSaucerHits < 5)
            {
                AddToSongBonus(4000);
            }
            if (NumberofSaucerHits > 4 && NumberofSaucerHits < 7)
            {
                AddToSongBonus(5000);
            }
            if (NumberofSaucerHits > 6 && NumberofSaucerHits < 9)
            {
                AddToSongBonus(6000);
            }
            if (NumberofSaucerHits > 8)
            {
                AddToSongBonus(7000);
            }
            RPU_PushToTimedSolenoidStack(SOL_SAUCER, 10, CurrentTime + 1000, true);
        }
        if (activeSong == SONG_MODE_9to5)
        {
            if (RPU_ReadLampState(LAMP_P_SAUCER))
                Numberof9to5Hits += 1;
                RPU_SetDisplayBallInPlay(Numberof9to5Hits);

                if (Numberof9to5Hits > 0 && Numberof9to5Hits < 3)
                {
                    AddToSongBonus(4000);
                }
                if (Numberof9to5Hits > 2 && Numberof9to5Hits < 5)
                {
                    AddToSongBonus(5000);
                }
                if (Numberof9to5Hits > 4 && Numberof9to5Hits < 7)
                {
                    AddToSongBonus(6000);
                }
                if (Numberof9to5Hits > 6 && Numberof9to5Hits < 9)
                {
                    AddToSongBonus(7000);
                }
                if (Numberof9to5Hits > 8)
                {
                    AddToSongBonus(8000);
                }
            RPU_PushToTimedSolenoidStack(SOL_SAUCER, 10, CurrentTime + 1000, true);
        }
        if (currentMode != GAME_MODE_SKILL_SHOT)
        {
            AddToCurrentScore(partonSaucer5k ? 5000 : 500);
            PlaySound(SOUND_EFFECT_HIGH_E_STRING);
            RPU_PushToTimedSolenoidStack(SOL_SAUCER, 10, CurrentTime + 1000, true);
        }
        if (currentMode == GAME_MODE_SKILL_SHOT)
        {
            PlaySound(SOUND_EFFECT_APPLAUSE_SHORT);
            if (RPU_ReadLampState(LAMP_22K_SKILL_SHOT))
            {
                AddToCurrentScore(22000);
            }
            else if (RPU_ReadLampState(LAMP_44K_SKILL_SHOT))
            {
                AddToCurrentScore(44000);
            }
            else if (RPU_ReadLampState(LAMP_SPECIAL_SKILL_SHOT))
            {
                AddToCurrentScore(100000);
            }
        RPU_PushToTimedSolenoidStack(SOL_SAUCER, 10, CurrentTime + 1500, true);
        }
        
        if (RPU_ReadLampState(LAMP_P_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_P);
        }
        else if (RPU_ReadLampState(LAMP_A_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_A);
        }
        else if (RPU_ReadLampState(LAMP_R_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_R);
        }
        else if (RPU_ReadLampState(LAMP_T_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_T);
        }
        else if (RPU_ReadLampState(LAMP_O_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_O);
        }
        else if (RPU_ReadLampState(LAMP_N_SAUCER))
        {
            Player_SpotPartonLetter(CurrentPlayer, PARTON_N);
        }

        ValidateAndRegisterPlayfieldSwitch();
        break;
    }
}

void Gameplay_ShowLamps()
{
    ShowShootAgainLamp();
    ShowSaucerLamps();
    ShowSpinnerLamp();
    ShowDollyTargetLamps();
    ShowPopBumperLamps();
    ShowDollyBonusLamps();
    ShowBonusXLamps();
    ShowPartonBonusLamps();
    Show9to5Lamps();
    ShowSuperBonusAndSpecialLights();
}

void Gameplay_PlayAmbientMusic()
{
    unsigned short songNum = SOUND_EFFECT_BG_JOLENE;
    if (CurrentBallInPlay == 2)
        songNum = SOUND_EFFECT_BG_COAT_COLORS;
    if (CurrentBallInPlay == 3)
        songNum = SOUND_EFFECT_BG_9TO5;
    if (audio->GetBackgroundSong() != songNum)
    {
        audio->PlayBackgroundSong(songNum);
    }
}

void Gameplay_ConfigureBallSave(unsigned long durationMs, byte numberOfSaves)
{
    ballSaveDurationMs = durationMs;
    numberOfBallSavesAllowed = numberOfSaves;
}

void Gameplay_EndBallSave()
{
    ballSaveEndTime = 0;
    numberOfBallSavesRemaining = 0;
}

bool Gameplay_PlayfieldValidated()
{
    return (ballFirstSwitchHitTime != 0);
}

byte Gameplay_GetActiveBonusX()
{
    return ballBonusX;
}

byte Gameplay_UpdateScoreDisplays(bool finishAnimation, bool flashCurrent, bool dashCurrent)
{
    byte desiredDisplay = 0xFF;
    unsigned long desiredValue = 0;
    byte desiredAnimation = 0;
    bool displayOverrideDesired = false;
    bool scrollingSongBonus = false;

    if (bonusCountActive)
    {
        desiredDisplay = Gameplay_GetAdjacentDisplayIndex(CurrentPlayer);
        desiredValue = TotalBonus * 1000;
        desiredAnimation = 0;
        displayOverrideDesired = true;
    }
    else if (songBonusAwardPhase == SONG_BONUS_AWARD_SCROLLING)
    {
        scrollingSongBonus = true;
        if (!songBonusScrollStarted)
        {
            if (Display_StartScoreScrollOff(songBonusAwardDisplay, songBonusAwardAmount, CurrentPlayer))
            {
                songBonusScrollStarted = true;
            }
            else
            {
                CompleteSongBonusCountdown();
                scrollingSongBonus = false;
            }
        }
        else if (Display_ScoreScrollOffComplete(songBonusAwardDisplay))
        {
            CompleteSongBonusCountdown();
            scrollingSongBonus = false;
        }
    }
    else if (songBonusAwardPhase == SONG_BONUS_AWARD_APPLAUSE)
    {
        displayOverrideDesired = false;
    }
    else if (SongModeIsActive())
    {
        desiredDisplay = Gameplay_GetAdjacentDisplayIndex(CurrentPlayer);
        desiredValue = accumulatedSongBonus;
        desiredAnimation = 0;
        displayOverrideDesired = true;
    }

    if (!scrollingSongBonus)
    {
        if (displayOverrideDesired)
        {
            if (scoreDisplayOverrideDisplay != 0xFF &&
                scoreDisplayOverrideDisplay != desiredDisplay)
            {
                Display_ClearOverride(scoreDisplayOverrideDisplay);
            }
            scoreDisplayOverrideDisplay = desiredDisplay;
            Display_OverrideScoreDisplay(desiredDisplay, desiredValue, desiredAnimation);
        }
        else if (scoreDisplayOverrideDisplay != 0xFF)
        {
            Display_ClearOverride(scoreDisplayOverrideDisplay);
            scoreDisplayOverrideDisplay = 0xFF;
        }
    }

    return Display_UpdateDisplays(0xFF, finishAnimation, flashCurrent, dashCurrent);
}

// Custom bonus count function that can be called from the main loop to handle the bonus countdown.
// Returns TRUE if the countdown is complete and the ball can be ended.
bool Gameplay_CustomBonusCount(bool curStateChanged)
{
    // If this is the first time through the countdown loop
    if (curStateChanged)
    {
        bonusCountActive = true;
        CountdownDelayTime = 1500; // hold to show the bonus first
        // Turn off solenoids
        RPU_DisableSolenoidStack();

        if (RPU_ReadSingleSwitchState(SW_SAUCER))
        {
            RPU_PushToSolenoidStack(SOL_SAUCER, SaucerSolenoidStrength, true);
        }

        CountdownStartTime = CurrentTime;
        LastCountdownReportTime = CurrentTime;
        // ShowBonusLamps();

        TotalBonus = (Player_GetBonus(CurrentPlayer)) * Gameplay_GetActiveBonusX();

        BonusCountDownEndTime = 0xFFFFFFFF;
        // Some sound cards have a special index
        // for a "sound" that will turn off
        // the current background drone or currently
        // playing sound
        //    PlaySoundEffect(SOUND_EFFECT_STOP_BACKGROUND);
    }

    if (TotalBonus != 0 && (CurrentTime - LastCountdownReportTime) > CountdownDelayTime)
    {
        CountdownDelayTime = 130; // speed up countdown

        if (TotalBonus > 0)
        {

            // Only give sound & score if this isn't a tilt
            if (NumTiltWarnings <= MaxTiltWarnings)
            {
                CurrentScores[CurrentPlayer] += 1000;
            }

            TotalBonus -= 1;
        }
        if (TotalBonus == 0 && BonusCountDownEndTime == 0xFFFFFFFF)
        {
            BonusCountDownEndTime = CurrentTime + 1000;
        }
        LastCountdownReportTime = CurrentTime;
    }

    if (CurrentTime > BonusCountDownEndTime)
    {
        // Reset any lights & variables of goals that weren't completed
        BonusCountDownEndTime = 0xFFFFFFFF;
        RPU_EnableSolenoidStack();
        bonusCountActive = false;

        return true;
    }

    return false;
}

/**************************************************************
 *
 *    Private (static) functions
 *
 */

static void ShowShootAgainLamp()
{
    if ((ballFirstSwitchHitTime == 0 && ballSaveDurationMs) || (ballSaveEndTime && CurrentTime < ballSaveEndTime))
    {
        unsigned long msRemaining = 5000;
        if (ballSaveEndTime != 0)
            msRemaining = ballSaveEndTime - CurrentTime;
        RPU_SetLampState(LAMP_SHOOT_AGAIN, 1, 0, (msRemaining < 5000) ? 100 : 500);
    }
    else
    {
        RPU_SetLampState(LAMP_SHOOT_AGAIN, samePlayerShootsAgain);
    }
}

static void ShowSpinnerLamp()
{
    if (activeSong == SONG_MODE_JOSHUA)
    {
        RPU_SetLampState(LAMP_SPINNER_1K, 1, 0, 250);
    }
    else
    {
        RPU_SetLampState(LAMP_SPINNER_1K, spinnerIsLit, 0, 0);
    }
}

static void ShowSaucerLamps()
{
    if (activeSong == SONG_MODE_COAT_OF_MANY_COLORS)
    {
        RPU_SetLampState(LAMP_P_SAUCER, 1, 0, 250);
        RPU_SetLampState(LAMP_A_SAUCER, 1, 0, 250);
        RPU_SetLampState(LAMP_R_SAUCER, 1, 0, 250);
        RPU_SetLampState(LAMP_T_SAUCER, 1, 0, 250);
        RPU_SetLampState(LAMP_O_SAUCER, 1, 0, 250);
        RPU_SetLampState(LAMP_N_SAUCER, 1, 0, 250);
    }
    else
    {
        ShowLampAnimation(2, 144, CurrentTime, 23, false, false);
    }

    RPU_SetLampState(LAMP_5K_PARTON_SAUCER, partonSaucer5k ? 1 : 0);
}

static void ShowDollyTargetLamps()
{
    if (activeSong == SONG_MODE_DUMB_BLONDE)
    {
        RPU_SetLampState(LAMP_D_TARGET, 1, 0, 250);
        RPU_SetLampState(LAMP_O_TARGET, 1, 0, 250);
        RPU_SetLampState(LAMP_L1_TARGET, 1, 0, 250);
        RPU_SetLampState(LAMP_L2_TARGET, 1, 0, 250);
        RPU_SetLampState(LAMP_Y_TARGET, 1, 0, 250);
    }
    else
    {
        for (byte i = 0; i < DOLLY_LETTERS_COUNT; i++)
        {
            RPU_SetLampState(LAMP_D_TARGET + i, ballDollyStandupProgress[i]);
        }
    }

    RPU_SetLampState(LAMP_1K_DOLLY_TARGET, dollyTargets1k ? 1 : 0);
}

static void ShowPopBumperLamps()
{
    if (activeSong == SONG_MODE_JOLENE)
    {
        RPU_SetLampState(LAMP_POP_BUMPERS, 1, 0, 250);
    }
    else
    {
        RPU_SetLampState(LAMP_POP_BUMPERS, 1, 0, 0);
    }
}

static void Show9to5Lamps()
{
    if (activeSong == SONG_MODE_9to5)
    {
        ShowLampAnimation(5, 144, CurrentTime, 23, false, false);
    }
}

static void ShowDollyBonusLamps()
{
    for (byte i = 0; i < DOLLY_LETTERS_COUNT; i++)
    {
        RPU_SetLampState(LAMP_D_CENTER + i, Player_IsDollyLetterSpotted(CurrentPlayer, static_cast<DollyLetter>(i)));
    }
}

static void ShowBonusXLamps()
{
    RPU_SetLampState(LAMP_2X_BONUS, ballBonusX >= 2 ? 1 : 0);
    RPU_SetLampState(LAMP_3X_BONUS, ballBonusX >= 3 ? 1 : 0);
    RPU_SetLampState(LAMP_5X_BONUS, ballBonusX >= 5 ? 1 : 0);
}

static void LightPartonBonusLamps()
{
    if (RPU_ReadLampState(LAMP_P_SAUCER) && RPU_ReadLampState(LAMP_A_SAUCER) && RPU_ReadLampState(LAMP_R_SAUCER) && RPU_ReadLampState(LAMP_T_SAUCER) && RPU_ReadLampState(LAMP_O_SAUCER) && RPU_ReadLampState(LAMP_N_SAUCER))
    {
        CurrentScores[CurrentPlayer] += 50000;
    }
    else if (RPU_ReadLampState(LAMP_P_SAUCER))
    {
        RPU_SetLampState(LAMP_P_CENTER, true);
    }
    else if (RPU_ReadLampState(LAMP_A_SAUCER))
    {
        RPU_SetLampState(LAMP_A_CENTER, true);
    }
    else if (RPU_ReadLampState(LAMP_R_SAUCER))
    {
        RPU_SetLampState(LAMP_R_CENTER, true);
    }
    else if (RPU_ReadLampState(LAMP_T_SAUCER))
    {
        RPU_SetLampState(LAMP_T_CENTER, true);
    }
    else if (RPU_ReadLampState(LAMP_O_SAUCER))
    {
        RPU_SetLampState(LAMP_PARTON_O_CENTER, true);
    }
    else if (RPU_ReadLampState(LAMP_N_SAUCER))
    {
        RPU_SetLampState(LAMP_N_CENTER, true);
    }
}

static void ShowPartonBonusLamps()
{
    RPU_SetLampState(LAMP_P_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_P));
    RPU_SetLampState(LAMP_A_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_A));
    RPU_SetLampState(LAMP_R_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_R));
    RPU_SetLampState(LAMP_T_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_T));
    RPU_SetLampState(LAMP_PARTON_O_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_O));
    RPU_SetLampState(LAMP_N_CENTER, Player_IsPartonLetterSpotted(CurrentPlayer, PARTON_N));
}

static void ShowSuperBonusAndSpecialLights()
{
    if (currentMode == GAME_MODE_SKILL_SHOT)
    {
        ShowLampAnimation(4, 72, CurrentTime, 23, false, false);
    }
    else
    {
        RPU_SetLampState(LAMP_22K_SKILL_SHOT, 0, 0);
        RPU_SetLampState(LAMP_44K_SKILL_SHOT, 0, 0);
        RPU_SetLampState(LAMP_SPECIAL_SKILL_SHOT, 0, 0);
    }
}

static void ValidateAndRegisterPlayfieldSwitch(bool endsSkillShot = true)
{
    lastSwitchHitTime = CurrentTime;
    if (ballFirstSwitchHitTime == 0)
    {
        ballFirstSwitchHitTime = CurrentTime;
        Gameplay_StartBallSave();
    }
    if (currentMode == GAME_MODE_SKILL_SHOT && endsSkillShot)
    {
        SetMode(GAME_MODE_UNSTRUCTURED_PLAY);
    }
}

static void AddToCurrentScore(unsigned long points, bool useMultiplier)
{
    unsigned long actualPoints = useMultiplier ? points * playfieldMultiplier : points;
    CurrentScores[CurrentPlayer] += actualPoints;
}

static void AddToSongBonus(unsigned long points)
{
    if (songBonusAwardPhase != SONG_BONUS_AWARD_IDLE)
    {
        return;
    }
    accumulatedSongBonus += points;
}

static void SpotDollyStandupLetter(DollyLetter letter)
{
    ballDollyStandupProgress[letter] = true;

    // If all letters are lit, award a permanent center Dolly letter
    bool allLettersLit = true;
    for (byte i = 0; i < DOLLY_LETTERS_COUNT; i++)
    {
        if (!ballDollyStandupProgress[i])
        {
            allLettersLit = false;
            break;
        }
    }
    if (allLettersLit)
    {
        Player_SpotNextDollyLetter(CurrentPlayer);
        dollyTargets1k = true;

        for (byte i = 0; i < DOLLY_LETTERS_COUNT; i++)
        {
            ballDollyStandupProgress[i] = false;
        }
    }
}

static void AdvanceBonusX()
{
    if (ballBonusX == 1)
    {
        ballBonusX = 2;
    }
    else if (ballBonusX == 2)
    {
        ballBonusX = 3;
    }
    else
    {
        ballBonusX = 5;
    }
}

static void StartSongMode()
{
    songBonusesAwarded = 0;

    SetMode(GAME_MODE_SONG);
    activeSong = Player_GetLitSongMode(CurrentPlayer);
    Player_SetSongModePlayed(CurrentPlayer, activeSong);
    Gameplay_ShowSongModeNumberOnCredits();

    audio->QueuePrioritizedNotification(SOUND_EFFECT_SONG_MODE_START, 0, 10, CurrentTime);

    songMusicStartTime = CurrentTime + 1500;
}

static bool SongModeIsActive()
{
    return (activeSong != SONG_MODE_NONE && activeSong != SONG_MODE_COUNT);
}

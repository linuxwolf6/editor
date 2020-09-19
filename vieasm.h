/*
VODKA-INDUCED ENTERTAINMENT ADVANCED SOUND MANAGER v0.9.1 - HEADER FILE
BY GERARD 'ALUMIUN' WATSON
*/

#ifndef _VIEASM_H_
#define _VIEASM_H_

#ifndef DISABLE_MIXER
#include <SDL_mixer.h> // Duh.
#else
#include <SDL.h>
struct Mix_Chunk
{
};
struct Mix_Music
{
};
#define Mix_HaltMusic() do{}while(0)
#define Mix_PauseSound(x) do{}while(0)
#define Mix_ResumeSound(x) do{}while(0)
#define Mix_PauseMusic() do{}while(0)
#define Mix_ResumeMusic() do{}while(0)
#define Mix_Playing(x) false
#define Mix_ChannelFinished(x) do{}while(0)
#define Mix_PlayingMusic() false
#define Mix_SetPanning(x,y,z) do{}while(0)
#define Mix_SetDistance(x,y) do{}while(0)
#define Mix_AllocateChannels(x) do{}while(0)
#define Mix_OpenAudio(x,y,z,w) (0)
#define Mix_CloseAudio() do{}while(0)
#define Mix_HaltChannel(x) do{}while(0)
#define Mix_Pause(x) do{}while(0)
#define Mix_Resume(x) do{}while(0)
#define Mix_LoadMUS(x) nullptr
#define Mix_FreeMusic(x) do{}while(0)
#define Mix_VolumeMusic(x) do{}while(0)
#define Mix_PlayMusic(x,y) (0)
#define Mix_Volume(x,y) do{}while(0)
#define Mix_VolumeMusic(x) do{}while(0)
#define Mix_FadeOutMusic(x) do{}while(0)
#define Mix_FadeInMusic(x,y,z) do{}while(0)
#define Mix_LoadWAV(x) nullptr
#define Mix_LoadWAV_RW(x,y) nullptr
#define Mix_FreeChunk(x) do{}while(0)
#define Mix_FadeInChannel(x,y,z,w) (-1)
#define Mix_FadeOutChannel(x,y) do{}while(0)
#define Mix_PlayChannel(x,y,z) (0)
#define Mix_SetReverseStereo(x,y) do{}while(0)
#define MIX_CHANNELS 16
#define MIX_MAX_VOLUME 128
#endif

#include <string.h>    // For memset
#include <stdio.h>     // For printf
#include "fixedptc.h"

typedef enum SD_SoundPlayFlags_e
{
    spf_None = 0,
    spf_FadeIn = 1,
    spf_FadeOut = 2,
} ASM_SoundPlayFlags_t;

typedef struct
{
    bool isStereo;
    union
    {
        int monoVolume;
        int stereoVolume[2];
    } u;
} voltype;

typedef struct SD_SoundPlay_s
{
    int sound; // soundnames
    bool posOn;
    fixedpt posGx, posGy;
    voltype vol;
    int loops;
    int flags;
    int lp;
    int rp;
    int dist;
    int fadeInTime;
    int fadeOutTime;
    bool foreground;
    bool noDistAtt;
} ASM_SoundPlay_t;

typedef struct
{
    Mix_Chunk *chunk;
    char *name;
} sample;

typedef struct activechan_s
{
    bool used;
    voltype vol;
    bool foreground;
    int sound; // soundnames
} activechan_t;

extern bool switching;

/* defines for management */

#define ASM_ABSMAXCHANNELS 256              // Absolute maximum amount for maxchan in ASM_Open

/* #defined functions */

// ASM_Start
// Calls ASM_Open with parameters and good defaults
// Has a max channel number of half of ASM_ABSMAXCHANNELS (128 by default)

#define ASM_Start(vol_sound, vol_music) ASM_Open(22050, 16, ASM_ABSMAXCHANNELS/2, 2048, vol_sound, vol_music)

// ASM_HaltMusic
// Ends music and frees it

#define ASM_HaltMusic() Mix_HaltMusic()

// ASM_PauseSound
// Pauses all sound channels

#define ASM_PauseSound() Mix_Pause(-1)

// ASM_ResumeSound
// Resumes all sound channels

#define ASM_ResumeSound() Mix_Resume(-1)

// ASM_PauseMusic
// Pauses music

#define ASM_PauseMusic() Mix_PauseMusic()

// ASM_ResumeMusic
// Resumes music

#define ASM_ResumeMusic() Mix_ResumeMusic()

// ASM_AbortIfClosed
// Checks if the device is open, returns if it isn't
// Cunning lack of semi-colon means return values can be used appropriately :)

// ASM_ChannelPlaying
// WSJ: checks if sound channel is playing

#define ASM_ChannelPlaying(channel) Mix_Playing(channel)

#ifdef VERBOSE_VIEASM
#define ASM_AbortIfClosed if(!ASM_IsOpen()) printf("Not open.\n"); if(!ASM_IsOpen()) return
#else
#define ASM_AbortIfClosed if(!ASM_IsOpen()) return
#endif

// ASM_Step
// Check if the music switching needs to be checked

#define ASM_Step() ASM_AbortIfClosed; if (switching) ASM_SwitchStep()

/* Other, 'real' functions */

extern bool ASM_Open(int frequency, int channels, int maxchan, int buffersize, Uint8 sndvolume, Uint8 musvolume, bool reverse);
extern bool ASM_IsOpen(void);
extern bool ASM_PlayMusic(char *musfile);
extern bool ASM_SwitchMus(char *loadmus, int fadems, bool fade);
extern bool ASM_FadeInMus(char *loadmus, int fadems);
extern sample ASM_Cache(char *sndfile, const char* name);
extern sample ASM_CacheFromMem(void *ptr, int size, const char *name);
extern int ASM_PlaySound(ASM_SoundPlay_t soundPlay);
extern void ASM_Uncache(sample &chunk);
extern void ASM_FadeOutMus(int fadems);
extern void ASM_HaltSound(void);
extern void ASM_Pause(void);
extern void ASM_Resume(void);
extern void ASM_Halt(void);
extern void ASM_ChangeVolume(Uint8 sndvolume, Uint8 musvolume);
extern void ASM_ReturnVolume(Uint8* retsnd, Uint8* retmus);
extern void ASM_Close(void);
extern void ASM_StopChannel(int channel);
extern void ASM_FadeOutChannel(int channel, int ms);
extern void ASM_SwitchStep(void);
extern void ASM_ReverseStereo(bool reverse);
extern void ASM_ChannelDone(int channel);
extern int ASM_CurChannels(void);
extern int ASM_GetSndVolume(void);
extern void ASM_SetChannelVol(int channel, voltype vol);
extern void ASM_UpdateForeground(void);
extern int ASM_SoundPlaying(void);

extern  voltype Vol_Zero(bool isStereo);
extern  voltype Vol_Mono(int volume);
extern  void    Vol_SetMonoVolume(voltype *vol, int volume);
extern  void    Vol_SetStereoVolume(voltype *vol, int side, int volume);
extern  bool    Vol_IsZero(voltype *vol);
extern  void    Vol_ApplyToChannel(voltype vol, int channel);
extern  voltype Vol_Adjust(voltype vol, fixedpt scale);

#endif  // _VIEASM_H_

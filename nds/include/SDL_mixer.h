/*
 * SDL_mixer.h - Kompatibilitaets-Shim auf MaxMod (DSi).
 * Mix_LoadMUS bildet Musik-Dateinamen auf die Module im
 * maxmod-Soundbank ab (data/soundbank.bin), PlayMusic auf mmStart.
 */
#ifndef MINI_SDL_MIXER_H
#define MINI_SDL_MIXER_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void Mix_Music;
typedef void Mix_Chunk;

int  Mix_OpenAudio(int freq, Uint16 format, int channels, int chunksize);
void Mix_CloseAudio(void);
int  Mix_AllocateChannels(int n);
int  Mix_ReserveChannels(int n);

Mix_Music *Mix_LoadMUS(const char *file);
void Mix_FreeMusic(Mix_Music *music);
int Mix_PlayMusic(Mix_Music *music, int loops);
void Mix_HaltMusic(void);
void Mix_SetPanning(int channel, Uint8 left, Uint8 right);
void Mix_UnregisterAllEffects(int channel);
Mix_Chunk *Mix_LoadWAV(const char *file);
void Mix_FreeChunk(Mix_Chunk *c);
int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops);

#ifdef __cplusplus
}
#endif

#endif

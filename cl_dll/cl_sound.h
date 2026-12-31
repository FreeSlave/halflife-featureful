#pragma once
#ifndef CL_SOUND_H
#define CL_SOUND_H

// Client side of the custom audio engine. It's used on GoldSource only:
// for music, which keeps playing through level changes, and for game_sound.

void CustomAudio_Init();
void CustomAudio_VidInit();
void CustomAudio_Frame(double frameTime);
void CustomAudio_Shutdown();
void CustomAudio_StopSounds();

// These return false if the custom engine is unavailable and the game engine should be used instead
bool CustomAudio_PlayMusic(const char* path, bool loop);
bool CustomAudio_StopMusic();

#endif

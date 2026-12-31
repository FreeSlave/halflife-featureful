#pragma once
#ifndef CUSTOM_SOUND_H
#define CUSTOM_SOUND_H

void CustomSound_RegisterMessages();

void NewMusicSession(edict_t* client);

// -1 stops the track
void SendCDTrack(edict_t* client, int track);
void SendGameSound(edict_t* client, const char* sample, float volume, bool stop);

#endif

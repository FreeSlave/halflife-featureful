#pragma once
#ifndef SOUND_PROTOCOL_H
#define SOUND_PROTOCOL_H

#define GAMESOUNDMSG_NAME "GameSound"
#define GAMESOUND_STOP			(1 << 0)
// GoldSource limits a user message to 192 bytes
#define GAMESOUND_MAX_SAMPLE	180

#define MUSICMSG_NAME "CDTrack"
#define MUSICMSG_CDTRACK		0
#define MUSICMSG_CDSTOP			1
#define MUSICMSG_NEWSESSION		2

#endif

#include <cstring>

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

#include "custom_sound.h"
#include "sound_protocol.h"

static int gmsgGameSound = 0;
static int gmsgCDTrack = 0;

void CustomSound_RegisterMessages()
{
	gmsgGameSound = REG_USER_MSG(GAMESOUNDMSG_NAME, -1);
	gmsgCDTrack = REG_USER_MSG(MUSICMSG_NAME, -1);
}

void NewMusicSession(edict_t* client)
{
	MESSAGE_BEGIN(MSG_ONE, gmsgCDTrack, nullptr, client);
		WRITE_BYTE(MUSICMSG_NEWSESSION);
	MESSAGE_END();
}

void SendCDTrack(edict_t* client, int track)
{
	if (!gmsgCDTrack)
		return;
	MESSAGE_BEGIN(MSG_ONE, gmsgCDTrack, nullptr, client);
	if (track < 0)
	{
		WRITE_BYTE(MUSICMSG_CDSTOP);
	}
	else
	{
		WRITE_BYTE(MUSICMSG_CDTRACK);
		WRITE_BYTE(track);
	}
	MESSAGE_END();
}

void SendGameSound(edict_t* client, const char* sample, float volume, bool stop)
{
	if (!gmsgGameSound || !sample || !*sample)
		return;
	if (strlen(sample) > GAMESOUND_MAX_SAMPLE)
	{
		ALERT(at_warning, "Sound name is too long: %s\n", sample);
		return;
	}
	MESSAGE_BEGIN(MSG_ONE, gmsgGameSound, nullptr, client);
		WRITE_BYTE(stop ? GAMESOUND_STOP : 0);
		WRITE_BYTE((int)(Q_min(Q_max(volume, 0.0f), 1.0f) * 255));
		WRITE_STRING(sample);
	MESSAGE_END();
}

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "cl_entity.h"
#include "event_api.h"
#include "const_sound.h"
#include "arraysize.h"

#include "cl_sound.h"
#include "sound_protocol.h"

#ifdef GOLDSOURCE_SUPPORT
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "sound/snd_backend.h"
#include "sound/snd_decode.h"
#include "sound/snd_mixer.h"
#include "filesystem_utils.h"

static std::unique_ptr<SoundMixer> g_mixer;
static std::unique_ptr<ISoundBackend> g_backend;
static bool g_initTried = false;

cvar_t* volumeCvar = nullptr;
cvar_t* mp3VolumeCvar = nullptr;

static std::map<std::string, std::shared_ptr<const PcmData>> g_cache;

static void MixCallback(float* output, int frames, void* userData)
{
	static_cast<SoundMixer*>(userData)->Mix(output, frames);
}

static bool EnsureEngine()
{
	if (g_backend)
		return true;
	if (g_initTried || IsAnyXash())
		return false;
	g_initTried = true;

	g_mixer.reset(new SoundMixer());
	std::unique_ptr<ISoundBackend> backend = CreateMiniaudioBackend();
	int sampleRate = 44100;
	std::string error;
	if (backend->Open(&MixCallback, g_mixer.get(), sampleRate, error))
	{
		g_mixer->Init(sampleRate);
		g_mixer->SetEnvironment(volumeCvar ? volumeCvar->value : 1.0f, mp3VolumeCvar ? mp3VolumeCvar->value : 1.0f, false, false);
		if (backend->Start())
		{
			gEngfuncs.Con_DPrintf("Custom audio engine: %s backend, %d Hz\n", backend->Name(), sampleRate);
			g_backend = std::move(backend);
			return true;
		}
		error = "couldn't start the device";
	}
	gEngfuncs.Con_Printf("Custom audio engine: %s backend failed: %s\n", backend->Name(), error.c_str());
	backend.reset();
	g_mixer.reset();
	return false;
}

static std::shared_ptr<const PcmData> LoadSoundData(const std::string& name)
{
	const auto it = g_cache.find(name);
	if (it != g_cache.end())
		return it->second;

	const std::string path = "sound/" + name;
	std::shared_ptr<const PcmData> pcm;
	int length = 0;
	byte* data = gEngfuncs.COM_LoadFile(path.c_str(), 5, &length);
	if (data)
	{
		pcm = DecodeSound(data, length);
		gEngfuncs.COM_FreeFile(data);
	}
	if (!pcm)
		gEngfuncs.Con_Printf("Custom audio engine: couldn't load %s\n", path.c_str());

	g_cache[name] = pcm;
	return pcm;
}

namespace
{
class EngineSoundFile : public ISoundFile
{
public:
	explicit EngineSoundFile(FSFile file) : _file(std::move(file)) {}
	int Read(void* dest, int size) override { return _file.Read(dest, size); }
private:
	FSFile _file;
};
}

static std::unique_ptr<ISoundFile> OpenSoundFile(const std::string& path)
{
	FSFile file(path.c_str(), "rb");
	if (!file)
		return nullptr;
	return std::unique_ptr<ISoundFile>(new EngineSoundFile(std::move(file)));
}

static std::string CDTrackPath(int track)
{
	static const char* const defaultTracks[] = {
		"", "", "Half-Life01", "Prospero01", "Half-Life12", "Half-Life07", "Half-Life10", "Suspense01",
		"Suspense03", "Half-Life09", "Half-Life02", "Half-Life13", "Half-Life04", "Half-Life15",
		"Half-Life14", "Half-Life16", "Suspense02", "Half-Life03", "Half-Life08", "Prospero02",
		"Half-Life05", "Prospero04", "Half-Life11", "Half-Life06", "Prospero03", "Half-Life17",
		"Prospero05", "Suspense05", "Suspense07"
	};

	std::string name;
	int length = 0;
	byte* data = gEngfuncs.COM_LoadFile("media/cdaudio.txt", 5, &length);
	if (data)
	{
		int line = 1;
		for (int i = 0; i < length && line <= track; ++i)
		{
			const char c = (char)data[i];
			if (c == '\n')
				++line;
			else if (line == track && c != '\r')
				name += c;
		}
		gEngfuncs.COM_FreeFile(data);
	}
	else if (track >= 0 && track < (int)ARRAYSIZE(defaultTracks))
		name = defaultTracks[track];

	if (name.empty() || name == "blank")
		return std::string();
	return "media/" + name;
}
#endif

bool CustomAudio_PlayMusic(const char* path, bool loop)
{
#ifdef GOLDSOURCE_SUPPORT
	if (!g_pFileSystem || !EnsureEngine())
		return false;

	if (loop && g_mixer->IsMusicPlaying(path, loop))
		return true;

	const std::string name = path;
	const std::string candidates[] = { name, name + ".mp3" };
	for (const std::string& candidate : candidates)
	{
		const SoundFileOpener opener = [candidate]() { return OpenSoundFile(candidate); };
		if (g_mixer->PlayMusic(path, opener, loop))
			return true;
	}
	gEngfuncs.Con_Printf("Custom audio engine: couldn't play music %s\n", path);
	g_mixer->StopMusic();
	return true;
#else
	return false;
#endif
}

bool CustomAudio_StopMusic()
{
#ifdef GOLDSOURCE_SUPPORT
	if (!EnsureEngine())
		return false;
	g_mixer->StopMusic();
	return true;
#else
	return false;
#endif
}

void CustomAudio_StopSounds()
{
#ifdef GOLDSOURCE_SUPPORT
	if (g_backend)
		g_mixer->StopSounds();
#endif
}

static int __MsgFunc_GameSound(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);
	const int flags = READ_BYTE();
	const float volume = READ_BYTE() / 255.0f;
	const char* sample = READ_STRING();

#ifdef GOLDSOURCE_SUPPORT
	if (EnsureEngine())
	{
		if (flags & GAMESOUND_STOP)
			g_mixer->StopSound(sample);
		else
			g_mixer->PlaySound(sample, LoadSoundData(sample), volume);
		return 1;
	}
#endif

	cl_entity_t* local = gEngfuncs.GetLocalPlayer();
	if (!local)
		return 1;
	if (flags & GAMESOUND_STOP)
		gEngfuncs.pEventAPI->EV_StopSound(local->index, CHAN_STATIC, sample);
	else
		gEngfuncs.pEventAPI->EV_PlaySound(local->index, local->origin, CHAN_STATIC, sample, volume, ATTN_NONE, 0, PITCH_NORM);
	return 1;
}

static int __MsgFunc_CDTrack(const char* pszName, int iSize, void* pbuf)
{
	BEGIN_READ(pbuf, iSize);
	const int command = READ_BYTE();

	switch (command)
	{
	case MUSICMSG_CDTRACK:
	{
		const int track = READ_BYTE();
#ifdef GOLDSOURCE_SUPPORT
		if (EnsureEngine())
		{
			const std::string path = CDTrackPath(track);
			if (!path.empty())
				CustomAudio_PlayMusic(path.c_str(), false);
			break;
		}
#endif
		char buffer[32];
		sprintf(buffer, "cd play %d\n", track);
		gEngfuncs.pfnClientCmd(buffer);
		break;
	}
	case MUSICMSG_CDSTOP:
		if (!CustomAudio_StopMusic())
			gEngfuncs.pfnClientCmd("cd stop\n");
		break;
	case MUSICMSG_NEWSESSION:
#ifdef GOLDSOURCE_SUPPORT
		if (g_backend)
			g_mixer->StopMusic();
#endif
		break;
	default:
		break;
	}
	return 1;
}

void CustomAudio_Init()
{
	gEngfuncs.pfnHookUserMsg(GAMESOUNDMSG_NAME, __MsgFunc_GameSound);
	gEngfuncs.pfnHookUserMsg(MUSICMSG_NAME, __MsgFunc_CDTrack);

#ifdef GOLDSOURCE_SUPPORT
	volumeCvar = gEngfuncs.pfnGetCvarPointer("volume");
	mp3VolumeCvar = gEngfuncs.pfnGetCvarPointer("MP3Volume");
#endif
}

void CustomAudio_VidInit()
{
#ifdef GOLDSOURCE_SUPPORT
	if (g_backend)
		g_mixer->StopSounds();
	g_cache.clear();
#endif
}

void CustomAudio_Frame(double frameTime)
{
#ifdef GOLDSOURCE_SUPPORT
	if (!g_backend)
		return;

	static double now = 0.0;
	now += frameTime;

	// stop everything after a disconnect.
	static int framesWithoutLevel = 0;
	static double lastLevelTime = 0.0;
	const char* level = gEngfuncs.pfnGetLevelName();
	if (level && *level)
	{
		framesWithoutLevel = 0;
		lastLevelTime = now;
	}
	else if (++framesWithoutLevel >= 60 && now - lastLevelTime > 2.0)
	{
		g_mixer->StopSounds();
		g_mixer->StopMusic();
	}

	static float lastClientTime = 0.0f;
	static double lastTimeChange = 0.0;
	const float clientTime = gEngfuncs.GetClientTime();
	if (clientTime != lastClientTime)
	{
		lastClientTime = clientTime;
		lastTimeChange = now;
	}
	const bool paused = gEngfuncs.GetMaxClients() == 1 && now - lastTimeChange > 0.1;

	g_mixer->UpdateMusic();

	g_mixer->SetEnvironment(volumeCvar ? volumeCvar->value : 1.0f, mp3VolumeCvar ? mp3VolumeCvar->value : 1.0f, paused, !SoundApplicationHasFocus());
#endif
}

void CustomAudio_Shutdown()
{
#ifdef GOLDSOURCE_SUPPORT
	g_backend.reset();
	g_mixer.reset();
	g_cache.clear();
	g_initTried = false;
#endif
}

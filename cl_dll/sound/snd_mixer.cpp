#include <algorithm>
#include <cstring>

#include "snd_mixer.h"
#include "snd_miniaudio.h"

static const int MAX_VOICES = 32;
static const int MIX_BLOCK = 512;

namespace
{
struct Voice
{
	std::string name;
	std::shared_ptr<const PcmData> pcm;
	double cursor = 0.0;
	float volume = 1.0f;
	bool active = false;
};

struct Lock
{
	explicit Lock(ma_mutex& mutex) : _mutex(mutex) { ma_mutex_lock(&_mutex); }
	~Lock() { ma_mutex_unlock(&_mutex); }
	ma_mutex& _mutex;
};
}

struct SoundMixer::Impl
{
	ma_mutex mutex;
	int rate = 44100;
	Voice voices[MAX_VOICES];

	std::unique_ptr<MusicTrack> music;
	std::unique_ptr<MusicTrack> nextMusic;	// the next repeat of looped music
	std::unique_ptr<MusicTrack> finishedMusic;
	bool musicPlaying = false;
	bool musicLoop = false;
	std::string musicName;
	SoundFileOpener musicOpener;

	float soundVolume = 1.0f;
	float musicVolume = 1.0f;
	bool paused = false;
	bool muted = false;

	void MixVoice(Voice& voice, float* out, int frames)
	{
		const PcmData& pcm = *voice.pcm;
		const int total = pcm.Frames();
		const double step = (double)pcm.rate / rate;

		for (int i = 0; i < frames; ++i)
		{
			if (voice.cursor >= total)
			{
				voice.active = false;
				return;
			}
			const int index = (int)voice.cursor;
			const int next = std::min(index + 1, total - 1);
			const float frac = (float)(voice.cursor - index);
			for (int c = 0; c < 2; ++c)
			{
				const int source = pcm.channels > 1 ? c : 0;
				const float a = pcm.samples[index * pcm.channels + source];
				const float b = pcm.samples[next * pcm.channels + source];
				out[i * 2 + c] += (a + (b - a) * frac) / 32768.0f * voice.volume * soundVolume;
			}
			voice.cursor += step;
		}
	}

	void MixMusic(float* out, int frames)
	{
		float buffer[MIX_BLOCK * 2];
		int filled = music->Read(buffer, frames);

		if (music->Ended())
		{
			if (!musicLoop)
			{
				musicPlaying = false;
			}
			else if (nextMusic && !finishedMusic)
			{
				finishedMusic = std::move(music);
				music = std::move(nextMusic);
				filled += music->Read(buffer + filled * 2, frames - filled);
			}
		}

		for (int i = 0; i < filled * 2; ++i)
			out[i] += buffer[i] * musicVolume;
	}
};

SoundMixer::SoundMixer() : _impl(new Impl())
{
	ma_mutex_init(&_impl->mutex);
}

SoundMixer::~SoundMixer()
{
	StopMusic();
	ma_mutex_uninit(&_impl->mutex);
}

void SoundMixer::Init(int sampleRate)
{
	Lock lock(_impl->mutex);
	_impl->rate = sampleRate;
}

void SoundMixer::PlaySound(const std::string& name, std::shared_ptr<const PcmData> pcm, float volume)
{
	if (!pcm || pcm->Frames() == 0)
		return;

	Lock lock(_impl->mutex);
	Voice* target = nullptr;
	for (Voice& voice : _impl->voices)
	{
		if (voice.active && voice.name == name)
		{
			target = &voice;
			break;
		}
		if (!voice.active && !target)
			target = &voice;
	}
	// no free slot: drop the new sound
	if (!target)
		return;

	target->name = name;
	target->pcm = std::move(pcm);
	target->cursor = 0.0;
	target->volume = std::max(0.0f, std::min(1.0f, volume));
	target->active = true;
}

void SoundMixer::StopSound(const std::string& name)
{
	Lock lock(_impl->mutex);
	for (Voice& voice : _impl->voices)
	{
		if (voice.name == name)
		{
			voice.active = false;
			voice.pcm.reset();
		}
	}
}

void SoundMixer::StopSounds()
{
	Lock lock(_impl->mutex);
	for (Voice& voice : _impl->voices)
	{
		voice.active = false;
		voice.pcm.reset();
	}
}

bool SoundMixer::PlayMusic(const std::string& name, const SoundFileOpener& opener, bool loop)
{
	std::unique_ptr<MusicTrack> track = MusicTrack::Open(opener(), name.c_str(), _impl->rate);
	if (!track)
		return false;

	StopMusic();

	Lock lock(_impl->mutex);
	_impl->music = std::move(track);
	_impl->musicPlaying = true;
	_impl->musicLoop = loop;
	_impl->musicName = name;
	_impl->musicOpener = opener;
	return true;
}

void SoundMixer::UpdateMusic()
{
	std::unique_ptr<MusicTrack> finished;
	MusicTrack* music = nullptr;
	MusicTrack* nextMusic = nullptr;
	bool needNext = false;
	{
		Lock lock(_impl->mutex);
		finished = std::move(_impl->finishedMusic);
		// close the file of a track which has ended
		if (!_impl->musicPlaying && _impl->music)
			finished = std::move(_impl->music);
		if (_impl->musicPlaying)
		{
			music = _impl->music.get();
			nextMusic = _impl->nextMusic.get();
			needNext = _impl->musicLoop && !nextMusic;
		}
	}
	finished.reset();

	if (music)
		music->Feed();
	if (nextMusic)
		nextMusic->Feed();

	if (needNext)
	{
		std::unique_ptr<MusicTrack> track = MusicTrack::Open(_impl->musicOpener(), _impl->musicName.c_str(), _impl->rate);
		Lock lock(_impl->mutex);
		if (track)
			_impl->nextMusic = std::move(track);
		else
			_impl->musicLoop = false;	// the file is gone
	}
}

void SoundMixer::StopMusic()
{
	std::unique_ptr<MusicTrack> music, nextMusic, finished;
	{
		Lock lock(_impl->mutex);
		music = std::move(_impl->music);
		nextMusic = std::move(_impl->nextMusic);
		finished = std::move(_impl->finishedMusic);
		_impl->musicPlaying = false;
		_impl->musicName.clear();
		_impl->musicOpener = nullptr;
	}
}

bool SoundMixer::IsMusicPlaying(const std::string& name, bool loop)
{
	Lock lock(_impl->mutex);
	return _impl->musicPlaying && _impl->musicLoop == loop && _impl->musicName == name;
}

void SoundMixer::SetEnvironment(float soundVolume, float musicVolume, bool soundsPaused, bool muted)
{
	Lock lock(_impl->mutex);
	_impl->soundVolume = std::max(0.0f, std::min(1.0f, soundVolume));
	_impl->musicVolume = std::max(0.0f, std::min(1.0f, musicVolume));
	_impl->paused = soundsPaused;
	_impl->muted = muted;
}

void SoundMixer::Mix(float* output, int frames)
{
	Lock lock(_impl->mutex);
	memset(output, 0, sizeof(float) * 2 * frames);
	if (_impl->muted)
		return;

	for (int done = 0; done < frames; done += MIX_BLOCK)
	{
		const int count = std::min(MIX_BLOCK, frames - done);
		float* out = output + done * 2;

		if (!_impl->paused)
		{
			for (Voice& voice : _impl->voices)
			{
				if (voice.active)
					_impl->MixVoice(voice, out, count);
			}
		}
		if (_impl->musicPlaying)
			_impl->MixMusic(out, count);

		for (int i = 0; i < count * 2; ++i)
			out[i] = std::max(-1.0f, std::min(1.0f, out[i]));
	}
}

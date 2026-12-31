#pragma once
#ifndef SND_MIXER_H
#define SND_MIXER_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "snd_decode.h"
#include "snd_stream.h"

// The mixer doesn't depend on the game engine, so it can be tested on its own.
// All public functions are thread safe. Mix is called from the audio thread.
class SoundMixer
{
public:
	SoundMixer();
	~SoundMixer();

	void Init(int sampleRate);

	// Plays a sound without positioning. Restarts it if it's playing already.
	void PlaySound(const std::string& name, std::shared_ptr<const PcmData> pcm, float volume);
	void StopSound(const std::string& name);
	void StopSounds();

	// Music is streamed. The opener is called again for every repeat of looped music.
	// These are called from the game thread. The current music isn't touched if the new one can't be opened.
	bool PlayMusic(const std::string& name, const SoundFileOpener& opener, bool loop);
	// Reads more of the music file. Call every frame.
	void UpdateMusic();
	void StopMusic();
	bool IsMusicPlaying(const std::string& name, bool loop);

	// soundsPaused doesn't affect music
	void SetEnvironment(float soundVolume, float musicVolume, bool soundsPaused, bool muted);

	// Writes interleaved stereo
	void Mix(float* output, int frames);

private:
	struct Impl;
	std::unique_ptr<Impl> _impl;
};

#endif

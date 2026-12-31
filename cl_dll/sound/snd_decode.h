#pragma once
#ifndef SND_DECODE_H
#define SND_DECODE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

struct PcmData
{
	std::vector<int16_t> samples;	// interleaved
	int channels = 1;				// 1 or 2
	int rate = 22050;

	int Frames() const { return (int)(samples.size() / channels); }
};

// Decodes a whole sound file: WAV (PCM of any bit depth, float, A-law, mu-law, ADPCM), MP3 or FLAC.
// Returns nullptr on failure.
std::shared_ptr<const PcmData> DecodeSound(const void* data, size_t size);

#endif

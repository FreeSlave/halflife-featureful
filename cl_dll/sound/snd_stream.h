#pragma once
#ifndef SND_STREAM_H
#define SND_STREAM_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include "snd_miniaudio.h"

class ISoundFile
{
public:
	virtual ~ISoundFile() {}
	virtual int Read(void* dest, int size) = 0;
};

typedef std::function<std::unique_ptr<ISoundFile>()> SoundFileOpener;

class MusicTrack
{
public:
	static const int BUFFER_SIZE = 1024 * 1024;

	static std::unique_ptr<MusicTrack> Open(std::unique_ptr<ISoundFile> file, const char* name, int outputRate);
	~MusicTrack();

	void Feed();
	int Read(float* output, int frames);
	bool Ended() const { return _ended; }

private:
	MusicTrack();
	bool ReadChunk(int size);

	static ma_result OnRead(ma_decoder* decoder, void* output, size_t bytesToRead, size_t* bytesRead);
	static ma_result OnSeek(ma_decoder* decoder, ma_int64 offset, ma_seek_origin origin);

	std::unique_ptr<ISoundFile> _file;
	std::vector<uint8_t> _chunk;

	ma_mutex _mutex;
	std::vector<uint8_t> _buffer;
	uint64_t _readPos = 0;
	uint64_t _writePos = 0;
	bool _fileEnd = false;

	ma_decoder _decoder;
	bool _decoderOpen = false;
	bool _opening = true;
	bool _ended = false;
};

#endif

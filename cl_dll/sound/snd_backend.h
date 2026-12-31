#pragma once
#ifndef SND_BACKEND_H
#define SND_BACKEND_H

#include <memory>
#include <string>

typedef void (*SoundMixCallback)(float* output, int frames, void* userData);

class ISoundBackend
{
public:
	virtual ~ISoundBackend() {}
	virtual bool Open(SoundMixCallback callback, void* userData, int& sampleRate, std::string& error) = 0;
	virtual bool Start() = 0;
	virtual const char* Name() const = 0;
};

std::unique_ptr<ISoundBackend> CreateMiniaudioBackend();

bool SoundApplicationHasFocus();

#endif

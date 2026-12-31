#include "snd_backend.h"
#include "snd_miniaudio.h"

namespace
{
class MiniaudioBackend : public ISoundBackend
{
public:
	~MiniaudioBackend() override
	{
		if (_opened)
			ma_device_uninit(&_device);
	}

	bool Open(SoundMixCallback callback, void* userData, int& sampleRate, std::string& error) override
	{
		_callback = callback;
		_userData = userData;

		ma_device_config config = ma_device_config_init(ma_device_type_playback);
		config.playback.format = ma_format_f32;
		config.playback.channels = 2;
		config.sampleRate = 44100;
		config.dataCallback = &DataCallback;
		config.pUserData = this;

		const ma_result result = ma_device_init(nullptr, &config, &_device);
		if (result != MA_SUCCESS)
		{
			error = ma_result_description(result);
			return false;
		}
		_opened = true;

		if (_device.pContext->backend == ma_backend_null)
		{
			error = "no audio device";
			return false;
		}
		sampleRate = (int)_device.sampleRate;
		return true;
	}

	bool Start() override
	{
		return _opened && ma_device_start(&_device) == MA_SUCCESS;
	}

	const char* Name() const override { return "miniaudio"; }

private:
	static void DataCallback(ma_device* device, void* output, const void*, ma_uint32 frames)
	{
		MiniaudioBackend* self = static_cast<MiniaudioBackend*>(device->pUserData);
		self->_callback(static_cast<float*>(output), (int)frames, self->_userData);
	}

	ma_device _device;
	bool _opened = false;
	SoundMixCallback _callback = nullptr;
	void* _userData = nullptr;
};
}

std::unique_ptr<ISoundBackend> CreateMiniaudioBackend()
{
	return std::unique_ptr<ISoundBackend>(new MiniaudioBackend());
}

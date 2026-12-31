#include "snd_decode.h"
#include "snd_miniaudio.h"

std::shared_ptr<const PcmData> DecodeSound(const void* data, size_t size)
{
	if (!data || !size)
		return nullptr;

	ma_decoder_config config = ma_decoder_config_init(ma_format_s16, 0, 0);
	ma_decoder decoder;
	if (ma_decoder_init_memory(data, size, &config, &decoder) != MA_SUCCESS)
		return nullptr;

	if (decoder.outputChannels > 2)
	{
		ma_decoder_uninit(&decoder);
		config.channels = 2;
		if (ma_decoder_init_memory(data, size, &config, &decoder) != MA_SUCCESS)
			return nullptr;
	}

	auto pcm = std::make_shared<PcmData>();
	pcm->channels = (int)decoder.outputChannels;
	pcm->rate = (int)decoder.outputSampleRate;

	int16_t buffer[4096];
	const ma_uint64 chunk = 4096 / pcm->channels;
	for (;;)
	{
		ma_uint64 read = 0;
		const ma_result result = ma_decoder_read_pcm_frames(&decoder, buffer, chunk, &read);
		if (read > 0)
			pcm->samples.insert(pcm->samples.end(), buffer, buffer + read * pcm->channels);
		if (result != MA_SUCCESS || read < chunk)
			break;
	}
	ma_decoder_uninit(&decoder);

	if (pcm->samples.empty() || pcm->rate <= 0)
		return nullptr;
	return pcm;
}

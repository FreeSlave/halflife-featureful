#include <algorithm>
#include <cstring>
#include <cctype>

#include "snd_stream.h"

static const int CHUNK_SIZE = 32 * 1024;
static const int PREFILL_SIZE = 4 * CHUNK_SIZE;
static const int MIN_DECODE_SIZE = CHUNK_SIZE;

static bool HasExtension(const char* name, const char* extension)
{
	const size_t nameLength = strlen(name);
	const size_t length = strlen(extension);
	if (nameLength < length)
		return false;
	name += nameLength - length;
	for (size_t i = 0; i < length; ++i)
	{
		if (tolower((unsigned char)name[i]) != tolower((unsigned char)extension[i]))
			return false;
	}
	return true;
}

MusicTrack::MusicTrack() : _chunk(CHUNK_SIZE), _buffer(BUFFER_SIZE)
{
	ma_mutex_init(&_mutex);
}

MusicTrack::~MusicTrack()
{
	if (_decoderOpen)
		ma_decoder_uninit(&_decoder);
	ma_mutex_uninit(&_mutex);
}

std::unique_ptr<MusicTrack> MusicTrack::Open(std::unique_ptr<ISoundFile> file, const char* name, int outputRate)
{
	if (!file)
		return nullptr;

	std::unique_ptr<MusicTrack> track(new MusicTrack());
	track->_file = std::move(file);
	while (track->_writePos < PREFILL_SIZE && track->ReadChunk(CHUNK_SIZE))
	{
	}

	ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 2, outputRate);
	if (HasExtension(name, ".mp3"))
		config.encodingFormat = ma_encoding_format_mp3;
	else if (HasExtension(name, ".wav"))
		config.encodingFormat = ma_encoding_format_wav;

	if (ma_decoder_init(&OnRead, &OnSeek, track.get(), &config, &track->_decoder) != MA_SUCCESS)
		return nullptr;

	track->_decoderOpen = true;
	track->_opening = false;
	return track;
}

bool MusicTrack::ReadChunk(int size)
{
	if (_fileEnd)
		return false;

	const int read = _file->Read(_chunk.data(), size);

	ma_mutex_lock(&_mutex);
	if (read > 0)
	{
		const int offset = (int)(_writePos % BUFFER_SIZE);
		const int first = std::min(read, BUFFER_SIZE - offset);
		memcpy(&_buffer[offset], _chunk.data(), first);
		memcpy(&_buffer[0], _chunk.data() + first, read - first);
		_writePos += read;
	}
	else
	{
		_fileEnd = true;
	}
	ma_mutex_unlock(&_mutex);
	return read > 0;
}

void MusicTrack::Feed()
{
	ma_mutex_lock(&_mutex);
	const bool hasSpace = _writePos - _readPos <= (uint64_t)(BUFFER_SIZE - CHUNK_SIZE);
	ma_mutex_unlock(&_mutex);

	if (hasSpace)
		ReadChunk(CHUNK_SIZE);
}

ma_result MusicTrack::OnRead(ma_decoder* decoder, void* output, size_t bytesToRead, size_t* bytesRead)
{
	MusicTrack* track = static_cast<MusicTrack*>(decoder->pUserData);

	while (track->_opening && track->_writePos - track->_readPos < bytesToRead
		&& track->_writePos - track->_readPos <= (uint64_t)(BUFFER_SIZE - CHUNK_SIZE)
		&& track->ReadChunk(CHUNK_SIZE))
	{
	}

	ma_mutex_lock(&track->_mutex);
	const size_t count = (size_t)std::min<uint64_t>(bytesToRead, track->_writePos - track->_readPos);
	const size_t offset = (size_t)(track->_readPos % BUFFER_SIZE);
	const size_t first = std::min(count, (size_t)BUFFER_SIZE - offset);
	memcpy(output, &track->_buffer[offset], first);
	memcpy(static_cast<uint8_t*>(output) + first, &track->_buffer[0], count - first);
	track->_readPos += count;
	ma_mutex_unlock(&track->_mutex);

	*bytesRead = count;
	return count > 0 ? MA_SUCCESS : MA_AT_END;
}

ma_result MusicTrack::OnSeek(ma_decoder* decoder, ma_int64 offset, ma_seek_origin origin)
{
	MusicTrack* track = static_cast<MusicTrack*>(decoder->pUserData);

	ma_int64 target = offset;
	if (origin == ma_seek_origin_current)
		target += (ma_int64)track->_readPos;
	else if (origin != ma_seek_origin_start)
		return MA_NOT_IMPLEMENTED;

	if (target < 0)
		return MA_BAD_SEEK;

	while (track->_opening && (uint64_t)target > track->_writePos)
	{
		track->_readPos = track->_writePos;
		if (!track->ReadChunk(CHUNK_SIZE))
			break;
	}

	ma_mutex_lock(&track->_mutex);
	const uint64_t oldest = track->_writePos > BUFFER_SIZE ? track->_writePos - BUFFER_SIZE : 0;
	const bool available = (uint64_t)target >= oldest && (uint64_t)target <= track->_writePos;
	if (available)
		track->_readPos = (uint64_t)target;
	ma_mutex_unlock(&track->_mutex);

	return available ? MA_SUCCESS : MA_BAD_SEEK;
}

int MusicTrack::Read(float* output, int frames)
{
	int filled = 0;
	while (filled < frames && !_ended)
	{
		ma_mutex_lock(&_mutex);
		const bool enough = _fileEnd || _writePos - _readPos >= MIN_DECODE_SIZE;
		ma_mutex_unlock(&_mutex);
		if (!enough)
			break;

		ma_uint64 read = 0;
		ma_decoder_read_pcm_frames(&_decoder, output + filled * 2, frames - filled, &read);
		if (read == 0)
			_ended = true;
		filled += (int)read;
	}
	return filled;
}

/* opus_packet.h - header for raw Opus packet encoding and decoding, used for example for voice chat
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2026 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

#pragma once
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <miniaudio.h>

class asIScriptEngine;
class CScriptArray;
struct OpusEncoder;
struct OpusDecoder;

// Converts interleaved float audio between sample rates and channel counts, keeping the resampler's state between calls.
class opus_packet_converter {
	ma_data_converter converter;
	unsigned int in_rate, in_channels, out_rate, out_channels;
	bool active;
	void init();
public:
	opus_packet_converter(unsigned int in_rate, unsigned int in_channels, unsigned int out_rate, unsigned int out_channels);
	~opus_packet_converter();
	opus_packet_converter(const opus_packet_converter&) = delete;
	opus_packet_converter& operator=(const opus_packet_converter&) = delete;
	void reset();
	void process(const float* frames_in, size_t frame_count, std::vector<float>& out); // Appends to out.
};

// Turns audio into Opus packets without any container, each of which can be sent over a network by itself. Every method locks the object, so one can be shared between threads.
class opus_packet_encoder {
	int refcount;
	mutable std::mutex mtx;
	unsigned int sample_rate, channels, packet_channels, codec_rate, frame_size; // frame_size is per channel at codec_rate.
	float frame_duration;
	int application;
	std::unique_ptr<OpusEncoder, void (*)(OpusEncoder*)> encoder;
	opus_packet_converter converter;
	std::vector<float> pending; // Converted audio that doesn't fill a packet yet.
	std::string encode_frame(const float* frame);
	int get(int request) const;
	void set(int request, int value);
public:
	opus_packet_encoder(unsigned int sample_rate, unsigned int channels, unsigned int packet_channels, float frame_duration, int application);
	void add_ref();
	void release();
	std::vector<std::string> encode(const float* frames, size_t frame_count);
	CScriptArray* encode_script(CScriptArray* frames);
	std::string flush();
	void reset();
	unsigned int get_sample_rate() const { return sample_rate; }
	unsigned int get_channels() const { return channels; }
	unsigned int get_packet_channels() const { return packet_channels; }
	float get_frame_duration() const { return frame_duration; }
	int get_application() const { return application; }
	int get_bitrate() const;
	void set_bitrate(int bitrate);
	int get_complexity() const;
	void set_complexity(int complexity);
	int get_signal_type() const;
	void set_signal_type(int signal_type);
	int get_packet_loss_percent() const;
	void set_packet_loss_percent(int percent);
	bool get_vbr() const;
	void set_vbr(bool enabled);
	bool get_cvbr() const;
	void set_cvbr(bool enabled);
	bool get_dtx() const;
	void set_dtx(bool enabled);
	bool get_fec() const;
	void set_fec(bool enabled);
	static opus_packet_encoder* create(unsigned int sample_rate, unsigned int channels, unsigned int packet_channels, float frame_duration, int application);
};

// Turns packets back into audio. Packets are untrusted, since they usually come from a network: a bad one is refused without touching the decoder's state, and no packet can produce more than 120 ms of audio.
class opus_packet_decoder {
	int refcount;
	std::mutex mtx;
	unsigned int sample_rate, channels, codec_rate, codec_channels, last_frame_size; // last_frame_size is what the last good packet held per channel at codec_rate, or 0.
	std::unique_ptr<OpusDecoder, void (*)(OpusDecoder*)> decoder;
	opus_packet_converter converter;
	std::vector<float> scratch;
	float clip_memory[2];
	bool decode_impl(const std::string* packet, unsigned int frame_size, bool fec, std::vector<float>& out);
public:
	opus_packet_decoder(unsigned int sample_rate, unsigned int channels);
	void add_ref();
	void release();
	// These return false and set the sound system's last error on failure.
	bool decode(const std::string& packet, std::vector<float>& out);
	bool decode_fec(const std::string& next_packet, std::vector<float>& out);
	bool conceal(float duration, std::vector<float>& out);
	CScriptArray* decode_script(const std::string& packet);
	CScriptArray* decode_fec_script(const std::string& next_packet);
	CScriptArray* conceal_script(float duration);
	void reset();
	unsigned int get_sample_rate() const { return sample_rate; }
	unsigned int get_channels() const { return channels; }
	static float get_packet_duration(const std::string& packet);
	static opus_packet_decoder* create(unsigned int sample_rate, unsigned int channels);
};

void RegisterOpusPackets(asIScriptEngine* engine);

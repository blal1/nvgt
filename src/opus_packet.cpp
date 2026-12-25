/* opus_packet.cpp - raw Opus packet encoding and decoding, used for example for voice chat
 * Unlike audio_opus_encoder, which writes an Ogg stream that has to arrive complete and in order, these classes work with single packets so that any of them can be lost. Ordering packets, noticing that one is missing and buffering against jitter are left to the script, as only it knows how its packets travel.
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

#define NOMINMAX
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <angelscript.h>
#include <scriptarray.h>
#include <opus/opus.h>
#include <miniaudio_wdl_resampler.h>
#include "nvgt_angelscript.h" // get_array_type
#include "last_error.h"
#include "opus_packet.h"
#include "sound.h" // g_soundsystem_last_error

using namespace std;

static const size_t MAX_ENCODED_PACKET = 1276 * 6 + 32; // The longest packet the encoder makes is 120 ms, stored as 6 frames of at most 1275 bytes plus their lengths.
static const size_t MAX_DECODED_PACKET = 1275 * 48 + 98; // The specification allows 48 frames of 1275 bytes plus their lengths, any more could only be padding.
static const unsigned int MIN_RATE = 8000, MAX_RATE = 384000;

static bool is_codec_rate(unsigned int rate) { return rate == 8000 || rate == 12000 || rate == 16000 || rate == 24000 || rate == 48000; }
static unsigned int get_codec_rate(unsigned int rate) { return is_codec_rate(rate) ? rate : 48000; }
// Script integers can be negative or huge, so this has to run before anything is allocated.
static unsigned int check_rate(unsigned int rate) {
	if (rate < MIN_RATE || rate > MAX_RATE) throw invalid_argument("sample rate must be from 8000 to 384000");
	return rate;
}
static unsigned int check_channels(unsigned int channels, unsigned int max_channels) {
	if (channels < 1 || channels > max_channels) throw invalid_argument("unsupported number of channels");
	return channels;
}
static unsigned int get_encoder_frame_size(float duration, unsigned int codec_rate) {
	for (int units : {1, 2, 4, 8, 16, 24, 32, 40, 48}) { // In steps of 2.5 ms.
		if (duration == units * 2.5f) return codec_rate / 400 * units;
	}
	throw invalid_argument("frame duration must be 2.5, 5, 10, 20, 40, 60, 80, 100 or 120 ms");
}
static float sanitize(float sample) { return isfinite(sample) ? clamp(sample, -1.0f, 1.0f) : 0.0f; } // A single NaN would otherwise stay in the resampler's and codec's state for good.

opus_packet_converter::opus_packet_converter(unsigned int in_rate, unsigned int in_channels, unsigned int out_rate, unsigned int out_channels) : in_rate(in_rate), in_channels(in_channels), out_rate(out_rate), out_channels(out_channels), active(false) { init(); }
opus_packet_converter::~opus_packet_converter() { if (active) ma_data_converter_uninit(&converter, nullptr); }
void opus_packet_converter::init() {
	if (in_rate == out_rate && in_channels == out_channels) return;
	ma_data_converter_config cfg = ma_data_converter_config_init(ma_format_f32, ma_format_f32, in_channels, out_channels, in_rate, out_rate);
	cfg.resampling.algorithm = ma_resample_algorithm_custom;
	cfg.resampling.pBackendVTable = &wdl_resampler_backend_vtable;
	if ((g_soundsystem_last_error = ma_data_converter_init(&cfg, nullptr, &converter)) != MA_SUCCESS) throw runtime_error("failed to initialize audio converter");
	active = true;
}
void opus_packet_converter::reset() {
	if (!active) return;
	ma_data_converter_uninit(&converter, nullptr);
	active = false;
	init();
}
void opus_packet_converter::process(const float* frames_in, size_t frame_count, vector<float>& out) {
	if (!active) {
		out.insert(out.end(), frames_in, frames_in + frame_count * in_channels);
		return;
	}
	const size_t block = 1024;
	while (frame_count) {
		size_t start = out.size();
		out.resize(start + block * out_channels);
		ma_uint64 count_in = frame_count, count_out = block;
		ma_result result = ma_data_converter_process_pcm_frames(&converter, frames_in, &count_in, &out[start], &count_out);
		if (result != MA_SUCCESS) count_out = 0;
		out.resize(start + size_t(count_out) * out_channels);
		if (result != MA_SUCCESS) g_soundsystem_last_error = result;
		if (result != MA_SUCCESS || (!count_in && !count_out)) return;
		frames_in += count_in * in_channels;
		frame_count -= size_t(count_in);
	}
}

opus_packet_encoder::opus_packet_encoder(unsigned int sample_rate, unsigned int channels, unsigned int packet_channels, float frame_duration, int application) : refcount(1), sample_rate(check_rate(sample_rate)), channels(check_channels(channels, MA_MAX_CHANNELS)), packet_channels(check_channels(packet_channels, 2)), codec_rate(get_codec_rate(sample_rate)), frame_size(get_encoder_frame_size(frame_duration, codec_rate)), frame_duration(frame_duration), application(application), encoder(nullptr, opus_encoder_destroy), converter(sample_rate, channels, codec_rate, packet_channels) {
	if (application != OPUS_APPLICATION_VOIP && application != OPUS_APPLICATION_AUDIO && application != OPUS_APPLICATION_RESTRICTED_LOWDELAY) throw invalid_argument("unknown opus application type");
	int error = OPUS_OK;
	encoder.reset(opus_encoder_create(codec_rate, packet_channels, application, &error));
	if (!encoder || error != OPUS_OK) throw runtime_error("failed to create opus encoder");
	set(OPUS_SET_BITRATE_REQUEST, 32000 * packet_channels);
}
void opus_packet_encoder::add_ref() { asAtomicInc(refcount); }
void opus_packet_encoder::release() { if (asAtomicDec(refcount) < 1) delete this; }
string opus_packet_encoder::encode_frame(const float* frame) {
	unsigned char packet[MAX_ENCODED_PACKET];
	int size = opus_encode_float(encoder.get(), frame, frame_size, packet, sizeof(packet));
	if (size <= 0) {
		g_soundsystem_last_error = MA_ERROR;
		return "";
	}
	return string((const char*)packet, size);
}
vector<string> opus_packet_encoder::encode(const float* frames, size_t frame_count) {
	lock_guard<mutex> lock(mtx);
	vector<string> packets;
	if (!frames || !frame_count) return packets;
	vector<float> clean(frames, frames + frame_count * channels);
	for (float& sample : clean) sample = sanitize(sample);
	converter.process(clean.data(), frame_count, pending);
	size_t position = 0, packet_samples = size_t(frame_size) * packet_channels;
	for (; pending.size() - position >= packet_samples; position += packet_samples) {
		string packet = encode_frame(&pending[position]);
		if (!packet.empty()) packets.push_back(std::move(packet));
	}
	pending.erase(pending.begin(), pending.begin() + position);
	return packets;
}
CScriptArray* opus_packet_encoder::encode_script(CScriptArray* frames) {
	vector<string> packets;
	if (frames) packets = encode((const float*)frames->GetBuffer(), frames->GetSize() / channels);
	CScriptArray* result = CScriptArray::Create(get_array_type("array<string>"), uint32_t(packets.size()));
	for (size_t i = 0; i < packets.size(); i++) ((string*)result->At(uint32_t(i)))->swap(packets[i]);
	return result;
}
string opus_packet_encoder::flush() {
	lock_guard<mutex> lock(mtx);
	if (pending.empty()) return "";
	pending.resize(size_t(frame_size) * packet_channels, 0.0f);
	string packet = encode_frame(pending.data());
	pending.clear();
	return packet;
}
void opus_packet_encoder::reset() {
	lock_guard<mutex> lock(mtx);
	opus_encoder_ctl(encoder.get(), OPUS_RESET_STATE);
	converter.reset();
	pending.clear();
}
// All of the settings used here share the same two signatures, so going through these saves locking in each accessor.
int opus_packet_encoder::get(int request) const {
	lock_guard<mutex> lock(mtx);
	opus_int32 value = 0;
	opus_encoder_ctl(encoder.get(), request, &value);
	return value;
}
void opus_packet_encoder::set(int request, int value) {
	lock_guard<mutex> lock(mtx);
	opus_encoder_ctl(encoder.get(), request, opus_int32(value)); // Values out of range are refused, leaving the setting as it was.
}
int opus_packet_encoder::get_bitrate() const { return get(OPUS_GET_BITRATE_REQUEST); }
void opus_packet_encoder::set_bitrate(int bitrate) { if (bitrate >= 6000 && bitrate <= 510000) set(OPUS_SET_BITRATE_REQUEST, bitrate); }
int opus_packet_encoder::get_complexity() const { return get(OPUS_GET_COMPLEXITY_REQUEST); }
void opus_packet_encoder::set_complexity(int complexity) { set(OPUS_SET_COMPLEXITY_REQUEST, complexity); }
int opus_packet_encoder::get_signal_type() const { return get(OPUS_GET_SIGNAL_REQUEST); }
void opus_packet_encoder::set_signal_type(int signal_type) { set(OPUS_SET_SIGNAL_REQUEST, signal_type); }
int opus_packet_encoder::get_packet_loss_percent() const { return get(OPUS_GET_PACKET_LOSS_PERC_REQUEST); }
void opus_packet_encoder::set_packet_loss_percent(int percent) { set(OPUS_SET_PACKET_LOSS_PERC_REQUEST, percent); }
bool opus_packet_encoder::get_vbr() const { return get(OPUS_GET_VBR_REQUEST) != 0; }
void opus_packet_encoder::set_vbr(bool enabled) { set(OPUS_SET_VBR_REQUEST, enabled ? 1 : 0); }
bool opus_packet_encoder::get_cvbr() const { return get(OPUS_GET_VBR_CONSTRAINT_REQUEST) != 0; }
void opus_packet_encoder::set_cvbr(bool enabled) { set(OPUS_SET_VBR_CONSTRAINT_REQUEST, enabled ? 1 : 0); }
bool opus_packet_encoder::get_dtx() const { return get(OPUS_GET_DTX_REQUEST) != 0; }
void opus_packet_encoder::set_dtx(bool enabled) { set(OPUS_SET_DTX_REQUEST, enabled ? 1 : 0); }
bool opus_packet_encoder::get_fec() const { return get(OPUS_GET_INBAND_FEC_REQUEST) != 0; }
void opus_packet_encoder::set_fec(bool enabled) { set(OPUS_SET_INBAND_FEC_REQUEST, enabled ? 1 : 0); }
opus_packet_encoder* opus_packet_encoder::create(unsigned int sample_rate, unsigned int channels, unsigned int packet_channels, float frame_duration, int application) { return new opus_packet_encoder(sample_rate, channels, packet_channels, frame_duration, application); }

// Returns how many frames a packet holds at the given rate, or 0 if it is not a valid packet. Checks the whole layout of the packet and not only its header.
static unsigned int get_packet_frame_size(const string& packet, unsigned int codec_rate) {
	if (packet.empty() || packet.size() > MAX_DECODED_PACKET) return 0;
	const unsigned char* data = (const unsigned char*)packet.data();
	const unsigned char* frames[48];
	opus_int16 sizes[48];
	if (opus_packet_parse(data, opus_int32(packet.size()), nullptr, frames, sizes, nullptr) <= 0) return 0;
	return max(opus_packet_get_nb_samples(data, opus_int32(packet.size()), codec_rate), 0);
}
opus_packet_decoder::opus_packet_decoder(unsigned int sample_rate, unsigned int channels) : refcount(1), sample_rate(check_rate(sample_rate)), channels(check_channels(channels, MA_MAX_CHANNELS)), codec_rate(get_codec_rate(sample_rate)), codec_channels(min(channels, 2u)), last_frame_size(0), decoder(nullptr, opus_decoder_destroy), converter(codec_rate, codec_channels, sample_rate, channels), scratch(size_t(codec_rate / 400 * 48) * codec_channels), clip_memory{} {
	int error = OPUS_OK;
	decoder.reset(opus_decoder_create(codec_rate, codec_channels, &error));
	if (!decoder || error != OPUS_OK) throw runtime_error("failed to create opus decoder");
}
void opus_packet_decoder::add_ref() { asAtomicInc(refcount); }
void opus_packet_decoder::release() { if (asAtomicDec(refcount) < 1) delete this; }
// The mutex must be held, and frame_size must be a multiple of 2.5 ms up to 120 ms. A null packet conceals a loss.
bool opus_packet_decoder::decode_impl(const string* packet, unsigned int frame_size, bool fec, vector<float>& out) {
	int count = opus_decode_float(decoder.get(), packet ? (const unsigned char*)packet->data() : nullptr, packet ? opus_int32(packet->size()) : 0, scratch.data(), frame_size, fec ? 1 : 0);
	if (count <= 0) {
		g_soundsystem_last_error = MA_INVALID_DATA;
		return false;
	}
	opus_pcm_soft_clip(scratch.data(), count, codec_channels, clip_memory);
	for (size_t i = 0; i < size_t(count) * codec_channels; i++) scratch[i] = sanitize(scratch[i]);
	converter.process(scratch.data(), count, out);
	return true;
}
bool opus_packet_decoder::decode(const string& packet, vector<float>& out) {
	lock_guard<mutex> lock(mtx);
	unsigned int frame_size = get_packet_frame_size(packet, codec_rate);
	if (!frame_size) {
		g_soundsystem_last_error = MA_INVALID_DATA;
		return false;
	}
	if (!decode_impl(&packet, frame_size, false, out)) return false;
	last_frame_size = frame_size;
	return true;
}
bool opus_packet_decoder::decode_fec(const string& next_packet, vector<float>& out) {
	lock_guard<mutex> lock(mtx);
	unsigned int frame_size = get_packet_frame_size(next_packet, codec_rate);
	if (!frame_size) {
		g_soundsystem_last_error = MA_INVALID_DATA;
		return false;
	}
	return decode_impl(&next_packet, last_frame_size ? last_frame_size : frame_size, true, out); // The lost packet most likely was as long as the one before it.
}
bool opus_packet_decoder::conceal(float duration, vector<float>& out) {
	lock_guard<mutex> lock(mtx);
	unsigned int step = codec_rate / 400, frame_size = last_frame_size ? last_frame_size : step * 8;
	if (duration != 0) {
		if (!(duration > 0 && duration <= 120)) { // Written so that NaN is refused too.
			g_soundsystem_last_error = MA_INVALID_ARGS;
			return false;
		}
		frame_size = step * (unsigned int)ceil(duration / 2.5f);
	}
	return decode_impl(nullptr, frame_size, false, out);
}
static CScriptArray* make_float_array(const vector<float>& samples) {
	CScriptArray* result = CScriptArray::Create(get_array_type("array<float>"), uint32_t(samples.size()));
	if (!samples.empty() && result->GetSize() == samples.size()) memcpy(result->GetBuffer(), samples.data(), samples.size() * sizeof(float));
	return result;
}
// Only for scripts, as voice chats decode in threads that must not wait for memory.
static void report_invalid_packet() { set_last_error(LAST_ERROR_INVALID_DATA, "this isn't a valid opus packet"); }
CScriptArray* opus_packet_decoder::decode_script(const string& packet) {
	vector<float> out;
	if (!decode(packet, out)) report_invalid_packet();
	return make_float_array(out);
}
CScriptArray* opus_packet_decoder::decode_fec_script(const string& next_packet) {
	vector<float> out;
	if (!decode_fec(next_packet, out)) report_invalid_packet();
	return make_float_array(out);
}
CScriptArray* opus_packet_decoder::conceal_script(float duration) {
	vector<float> out;
	if (!conceal(duration, out)) set_last_error(LAST_ERROR_INVALID_ARGUMENT, "the duration must be more than 0 and at most 120 milliseconds, or 0 for that of the last packet");
	return make_float_array(out);
}
void opus_packet_decoder::reset() {
	lock_guard<mutex> lock(mtx);
	opus_decoder_ctl(decoder.get(), OPUS_RESET_STATE);
	converter.reset();
	last_frame_size = 0;
	clip_memory[0] = clip_memory[1] = 0;
}
float opus_packet_decoder::get_packet_duration(const string& packet) { return get_packet_frame_size(packet, 48000) / 48.0f; }
opus_packet_decoder* opus_packet_decoder::create(unsigned int sample_rate, unsigned int channels) { return new opus_packet_decoder(sample_rate, channels); }

void RegisterOpusPackets(asIScriptEngine* engine) {
	engine->RegisterObjectType("opus_packet_encoder", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("opus_packet_encoder", asBEHAVE_FACTORY, "opus_packet_encoder@ e(uint sample_rate, uint channels, uint packet_channels = 1, float frame_duration = 20, opus_application_type application = OPUS_APPLICATION_VOIP)", asFUNCTION(opus_packet_encoder::create), asCALL_CDECL);
	engine->RegisterObjectBehaviour("opus_packet_encoder", asBEHAVE_ADDREF, "void f()", asMETHOD(opus_packet_encoder, add_ref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("opus_packet_encoder", asBEHAVE_RELEASE, "void f()", asMETHOD(opus_packet_encoder, release), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "string[]@ encode(const float[]@+ frames)", asMETHOD(opus_packet_encoder, encode_script), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "string flush()", asMETHOD(opus_packet_encoder, flush), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void reset()", asMETHOD(opus_packet_encoder, reset), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "uint get_sample_rate() const property", asMETHOD(opus_packet_encoder, get_sample_rate), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "uint get_channels() const property", asMETHOD(opus_packet_encoder, get_channels), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "uint get_packet_channels() const property", asMETHOD(opus_packet_encoder, get_packet_channels), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "float get_frame_duration() const property", asMETHOD(opus_packet_encoder, get_frame_duration), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "opus_application_type get_application() const property", asMETHOD(opus_packet_encoder, get_application), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "int get_bitrate() const property", asMETHOD(opus_packet_encoder, get_bitrate), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_bitrate(int bitrate) property", asMETHOD(opus_packet_encoder, set_bitrate), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "int get_complexity() const property", asMETHOD(opus_packet_encoder, get_complexity), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_complexity(int complexity) property", asMETHOD(opus_packet_encoder, set_complexity), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "int get_signal_type() const property", asMETHOD(opus_packet_encoder, get_signal_type), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_signal_type(int signal_type) property", asMETHOD(opus_packet_encoder, set_signal_type), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "int get_packet_loss_percent() const property", asMETHOD(opus_packet_encoder, get_packet_loss_percent), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_packet_loss_percent(int percent) property", asMETHOD(opus_packet_encoder, set_packet_loss_percent), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "bool get_vbr() const property", asMETHOD(opus_packet_encoder, get_vbr), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_vbr(bool enabled) property", asMETHOD(opus_packet_encoder, set_vbr), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "bool get_cvbr() const property", asMETHOD(opus_packet_encoder, get_cvbr), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_cvbr(bool enabled) property", asMETHOD(opus_packet_encoder, set_cvbr), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "bool get_dtx() const property", asMETHOD(opus_packet_encoder, get_dtx), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_dtx(bool enabled) property", asMETHOD(opus_packet_encoder, set_dtx), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "bool get_fec() const property", asMETHOD(opus_packet_encoder, get_fec), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_encoder", "void set_fec(bool enabled) property", asMETHOD(opus_packet_encoder, set_fec), asCALL_THISCALL);
	engine->RegisterObjectType("opus_packet_decoder", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("opus_packet_decoder", asBEHAVE_FACTORY, "opus_packet_decoder@ d(uint sample_rate, uint channels)", asFUNCTION(opus_packet_decoder::create), asCALL_CDECL);
	engine->RegisterObjectBehaviour("opus_packet_decoder", asBEHAVE_ADDREF, "void f()", asMETHOD(opus_packet_decoder, add_ref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("opus_packet_decoder", asBEHAVE_RELEASE, "void f()", asMETHOD(opus_packet_decoder, release), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "float[]@ decode(const string&in packet)", asMETHOD(opus_packet_decoder, decode_script), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "float[]@ decode_fec(const string&in next_packet)", asMETHOD(opus_packet_decoder, decode_fec_script), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "float[]@ conceal(float duration = 0)", asMETHOD(opus_packet_decoder, conceal_script), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "void reset()", asMETHOD(opus_packet_decoder, reset), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "uint get_sample_rate() const property", asMETHOD(opus_packet_decoder, get_sample_rate), asCALL_THISCALL);
	engine->RegisterObjectMethod("opus_packet_decoder", "uint get_channels() const property", asMETHOD(opus_packet_decoder, get_channels), asCALL_THISCALL);
	engine->RegisterGlobalFunction("float opus_get_packet_duration(const string&in packet)", asFUNCTION(opus_packet_decoder::get_packet_duration), asCALL_CDECL);
}

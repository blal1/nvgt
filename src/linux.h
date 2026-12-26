/* linux.h - header containing functions only applicable to Linux and Unix platforms
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

#pragma once
#include <cstdint>
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "message_box.h"
#include "tts.h"

bool screen_reader_is_speaking();
uint64_t linux_idle_ticks();
void ignore_broken_pipes(); // Call this before libspeechd is used.
bool linux_message_box(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags, int& result); // Returns false if neither zenity nor kdialog can show it.
std::string linux_input_box(const std::string& title, const std::string& text, const std::string& default_value); // Returns "\xff" if the dialog was canceled or could not be shown.
bool linux_info_box(const std::string& title, const std::string& text, const std::string& value);

// Makes libspeechd notice the end of a connection, see linux.cpp. Destroy it before the connection is closed.
class connection_watcher {
	int wake[2];
	std::thread watcher;
public:
	connection_watcher(int socket);
	~connection_watcher();
	connection_watcher(const connection_watcher&) = delete;
	connection_watcher& operator=(const connection_watcher&) = delete;
};

class speechd_engine : public tts_engine_impl {
	struct voice {
		std::string name, language, module, id; // The default voice has no module, and that of a module has no id.
	};
	void* connection;
	std::unique_ptr<connection_watcher> watcher;
	std::atomic<int> client_id; // 0 if Speech Dispatcher can't tell when it has finished speaking.
	int rate, pitch, volume; // From -100 to 100.
	std::string default_language, default_module, default_voice_type;
	std::vector<voice> voices;
	int current_voice;
	// The members below are also used by the thread of libspeechd, which calls on_event.
	std::mutex speech_mutex;
	std::deque<std::pair<int, size_t>> pending; // The messages that aren't finished, as their ID and size in bytes.
	int begun_id, finished_id; // The highest IDs so far. Speech Dispatcher numbers its messages in the order in which it receives them.
	uint64_t last_progress;
	last_error failure; // The reason of the last thing that didn't work. Only recorded for scripts by the functions that they call, as creating an engine must not fail because of one that nobody asked for.
	uint64_t next_attempt; // When to try again to connect to Speech Dispatcher.
	static void on_event(size_t message_id, size_t client_id, int type);
	bool fail(int code, const std::string& text);
	bool report(const std::string& reason);
	bool connect();
	void disconnect();
	bool is_connection_lost();
	bool ensure_connection();
	bool command(const std::string& text, std::vector<std::string>* values = nullptr);
	std::string get_setting(const std::string& name, const std::string& default_value);
	bool set_setting(const std::string& name, const std::string& value);
	void initialize(bool query_voices);
	bool apply_voice(int index);
public:
	speechd_engine();
	virtual ~speechd_engine();
	virtual bool is_available() override;
	virtual bool refresh() override;
	virtual bool speak(const std::string &text, bool interrupt = false, bool blocking = false) override;
	virtual bool is_speaking() override;
	virtual bool stop() override;
	virtual float get_rate() override;
	virtual float get_pitch() override;
	virtual float get_volume() override;
	virtual void set_rate(float rate) override;
	virtual void set_pitch(float pitch) override;
	virtual void set_volume(float volume) override;
	virtual bool get_rate_range(float& minimum, float& midpoint, float& maximum) override;
	virtual bool get_pitch_range(float& minimum, float& midpoint, float& maximum) override;
	virtual bool get_volume_range(float& minimum, float& midpoint, float& maximum) override;
	virtual int get_voice_count() override;
	virtual std::string get_voice_name(int index) override;
	virtual std::string get_voice_language(int index) override;
	virtual bool set_voice(int voice) override;
	virtual int get_current_voice() override;
	virtual last_error get_failure() override { return failure; }
};

/* linux.cpp - module containing functions only applicable to Linux and Unix platforms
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

#if !defined(__ANDROID__) && (defined(__linux__) || defined(__unix__) || defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__) || defined(__DragonFly__))
#include "linux.h"
#include "message_box.h"
#include "tts.h"
#include "UI.h" // wait
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fcntl.h>
#include <memory>
#include <mutex>
#include <poll.h>
#include <signal.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <Poco/File.h>
#include <Poco/SharedLibrary.h>
#include <Poco/String.h>
#include <stdexcept>
#include <vector>
#include <SDL3/SDL.h>
using namespace std;

#define spd_open2 (*spd_open2)
#define spd_close (*spd_close)
#define spd_say (*spd_say)
#define spd_stop (*spd_stop)
#define spd_cancel (*spd_cancel)
#define spd_send_data (*spd_send_data)
#include <speech-dispatcher/libspeechd.h>
#undef spd_open2
#undef spd_close
#undef spd_say
#undef spd_stop
#undef spd_cancel
#undef spd_send_data

static Poco::SharedLibrary g_speechd_lib;
static bool g_speechd_lib_loaded = false;

// Libspeechd writes to its socket without protection from the signal that ends the program if the server has just closed the connection. SDL ignores this signal too, but only once it has started a process.
void ignore_broken_pipes() {
	struct sigaction action;
	if (sigaction(SIGPIPE, nullptr, &action) == 0 && action.sa_handler == SIG_DFL) signal(SIGPIPE, SIG_IGN);
}

static bool load_speechd_library(string& error) {
	if (g_speechd_lib_loaded) return true;
	ignore_broken_pipes();
	try {
		try {
			g_speechd_lib.load("libspeechd.so.2");
		} catch (Poco::Exception&) {
			g_speechd_lib.load("libspeechd.so");
		}
		*(void**)&spd_open2 = g_speechd_lib.getSymbol("spd_open2");
		*(void**)&spd_close = g_speechd_lib.getSymbol("spd_close");
		*(void**)&spd_say = g_speechd_lib.getSymbol("spd_say");
		*(void**)&spd_stop = g_speechd_lib.getSymbol("spd_stop");
		*(void**)&spd_cancel = g_speechd_lib.getSymbol("spd_cancel");
		if (g_speechd_lib.hasSymbol("spd_send_data")) *(void**)&spd_send_data = g_speechd_lib.getSymbol("spd_send_data"); // Without it, only the default voice and settings can be used.
		g_speechd_lib_loaded = true;
		return true;
	} catch (Poco::Exception& e) {
		error = e.message();
		return false;
	}
}

// The libspeechd of Ubuntu 24.04, a preview of version 0.12, doesn't notice when the server closes the connection: its thread reads nothing in an endless loop, and whoever waits for a reply waits forever. So if the socket is still in use a moment after the end of the connection, put something in its place that can't be read, which the library does notice.
connection_watcher::connection_watcher(int socket) : wake{-1, -1} {
	#ifdef POLLRDHUP
	if (pipe2(wake, O_CLOEXEC) != 0) return;
	watcher = thread([socket, stop = wake[0]] {
		struct stat original, current;
		if (fstat(socket, &original) != 0) return;
		pollfd events[2] = {{socket, POLLRDHUP, 0}, {stop, POLLIN, 0}};
		while (poll(events, 2, -1) < 0) if (errno != EINTR) return;
		if (events[1].revents || poll(&events[1], 1, 200) != 0) return; // The delay lets the library read what has arrived before.
		if (fstat(socket, &current) != 0 || current.st_dev != original.st_dev || current.st_ino != original.st_ino) return; // Closed, and the number may already belong to something else.
		int unreadable = open("/dev/null", O_WRONLY | O_CLOEXEC);
		if (unreadable < 0) return;
		dup2(unreadable, socket);
		close(unreadable);
	});
	#endif
}
connection_watcher::~connection_watcher() {
	if (wake[1] >= 0) close(wake[1]); // Ends the wait of the thread.
	if (watcher.joinable()) watcher.join();
	if (wake[0] >= 0) close(wake[0]);
}

// The callbacks of libspeechd receive no user data, so on_event looks for the engine that an event is for in this list. Never send a command while holding this mutex or the speech_mutex of an engine: the thread that locks them in on_event is also the one that receives the replies.
static mutex g_speechd_engines_mutex;
static vector<speechd_engine*> g_speechd_engines;

speechd_engine::speechd_engine() : tts_engine_impl("Speech Dispatcher"), connection(nullptr), client_id(0), rate(0), pitch(0), volume(100), current_voice(0), begun_id(0), finished_id(0), last_progress(0), next_attempt(0) {
	{
		lock_guard<mutex> lock(g_speechd_engines_mutex);
		g_speechd_engines.push_back(this);
	}
	if (connect()) initialize(false);
}

speechd_engine::~speechd_engine() {
	{
		lock_guard<mutex> lock(g_speechd_engines_mutex);
		g_speechd_engines.erase(remove(g_speechd_engines.begin(), g_speechd_engines.end(), this), g_speechd_engines.end());
	}
	disconnect();
}

bool speechd_engine::fail(int code, const string& text) {
	failure = {code, "Speech Dispatcher: " + text};
	return false;
}

// Records the reason of a failure for the script. The given one is used if there is no better one.
bool speechd_engine::report(const string& reason) {
	if (failure.code == LAST_ERROR_NONE) fail(LAST_ERROR_UNKNOWN, reason);
	set_last_error(failure);
	return false;
}

bool speechd_engine::connect() {
	next_attempt = SDL_GetTicks() + 10000;
	string library_error;
	if (!load_speechd_library(library_error)) return fail(LAST_ERROR_NOT_FOUND, "its library can't be loaded: " + library_error);
	// A null address makes spd_open2 use (and free) the default one. Its error pointer must not be null: libspeechd stores a message through it on failure without checking, which crashed whenever Speech Dispatcher couldn't be reached.
	char* error = nullptr;
	SPDConnection* c = spd_open2("NVGT", nullptr, nullptr, SPD_MODE_THREADED, nullptr, true, &error);
	const string reason = error ? Poco::trim(string(error)) : "";
	free(error);
	if (!c) return fail(LAST_ERROR_CONNECTION_FAILED, reason.empty() ? "it can't be reached" : reason);
	failure = last_error();
	connection = c;
	watcher = make_unique<connection_watcher>(c->socket);
	vector<string> id;
	if (!command("HISTORY GET CLIENT_ID", &id) || id.empty()) {
		if (!is_connection_lost()) return true;
		disconnect(); // The server has accepted the connection only to close it.
		return false;
	}
	c->callback_begin = c->callback_end = c->callback_cancel = [](size_t message_id, size_t client_id, SPDNotificationType type) { on_event(message_id, client_id, type); };
	if (set_setting("NOTIFICATION BEGIN", "on") && set_setting("NOTIFICATION END", "on") && set_setting("NOTIFICATION CANCEL", "on")) client_id = atoi(id[0].c_str());
	return true;
}

void speechd_engine::disconnect() {
	watcher.reset();
	if (connection && is_connection_lost()) ((SPDConnection*)connection)->socket = -1; // It is already closed, but up to version 0.11, spd_close closes it again, which would close any file that has been opened since and got the same number.
	if (connection) spd_close((SPDConnection*)connection); // Ends the thread that calls on_event.
	connection = nullptr;
	client_id = 0;
	lock_guard<mutex> lock(speech_mutex);
	pending.clear();
	begun_id = finished_id = 0; // A new server starts to count again.
}

// The thread of libspeechd closes the stream when the connection breaks, there is no callback for it.
bool speechd_engine::is_connection_lost() { return !connection || !__atomic_load_n(&((SPDConnection*)connection)->stream, __ATOMIC_ACQUIRE); }

// Connects again if Speech Dispatcher was restarted, and gives it the voice and settings that this object had.
bool speechd_engine::ensure_connection() {
	if (!is_connection_lost()) return true;
	if (connection) fail(LAST_ERROR_CONNECTION_LOST, "the connection is lost");
	if (voices.empty() || (!connection && SDL_GetTicks() < next_attempt)) return false; // An attempt tries to start the server, which takes too long to do for every text.
	disconnect();
	if (!connect()) return false;
	set_setting("RATE", to_string(rate));
	set_setting("PITCH", to_string(pitch));
	set_setting("VOLUME", to_string(volume));
	apply_voice(current_voice);
	return true;
}

// Sends a command of the SSIP protocol, whose replies consist of lines such as 249-value and end with one such as 249 OK. The functions of libspeechd for these commands crash if the connection is lost, and in version 0.11 the one that lists the voices searches the whole reply again for each of the more than 10000 of eSpeak NG.
bool speechd_engine::command(const string& text, vector<string>* values) {
	if (!connection) return fail(LAST_ERROR_CONNECTION_LOST, "the connection is lost");
	if (!spd_send_data) return fail(LAST_ERROR_NOT_SUPPORTED, "its library is too old to choose voices and settings");
	char* data = spd_send_data((SPDConnection*)connection, (text + "\r\n").c_str(), SPD_WAIT_REPLY);
	if (!data) return fail(LAST_ERROR_CONNECTION_LOST, "it doesn't answer");
	string reply = data;
	free(data);
	if (reply[0] != '1' && reply[0] != '2') return fail(reply[0] == '4' || reply[0] == '5' ? LAST_ERROR_INVALID_ARGUMENT : LAST_ERROR_UNKNOWN, text + ": " + Poco::trim(reply)); // 3 is an error of the server, 4 and 5 are those of the client.
	for (size_t start = 0, end; values && (end = reply.find("\r\n", start)) != string::npos; start = end + 2)
		if (end - start >= 4 && reply[start + 3] == '-') values->push_back(reply.substr(start + 4, end - start - 4));
	return true;
}

string speechd_engine::get_setting(const string& name, const string& default_value) {
	vector<string> values;
	return command("GET " + name, &values) && !values.empty() && values[0] != "(null)" ? values[0] : default_value;
}

bool speechd_engine::set_setting(const string& name, const string& value) { return command("SET SELF " + name + " " + value); }

void speechd_engine::initialize(bool query_voices) {
	if (voices.empty()) {
		rate = atoi(get_setting("RATE", "0").c_str());
		pitch = atoi(get_setting("PITCH", "0").c_str());
		volume = atoi(get_setting("VOLUME", "100").c_str());
		default_language = get_setting("LANGUAGE", "");
		default_module = get_setting("OUTPUT_MODULE", "");
		default_voice_type = get_setting("VOICE_TYPE", "MALE1");
		if (default_voice_type == "NO_VOICE") default_voice_type = "MALE1";
	}
	// Listing the voices can take a good part of a second, so new objects use the list of the previous ones, until a script calls refresh.
	static mutex cache_mutex;
	static vector<voice> cache;
	vector<voice> found;
	if (!query_voices) {
		lock_guard<mutex> lock(cache_mutex);
		found = cache;
	}
	bool modules_changed = found.empty();
	if (modules_changed) {
		vector<string> modules;
		command("LIST OUTPUT_MODULES", &modules);
		for (const string& module : modules) {
			if (!set_setting("OUTPUT_MODULE", module)) continue;
			vector<string> lines;
			command("LIST SYNTHESIS_VOICES", &lines);
			size_t previous_count = found.size();
			for (const string& line : lines) { // The name, the language and the variant, separated by tabs.
				size_t language = line.find('\t'), variant = line.find('\t', language == string::npos ? language : language + 1);
				voice v;
				v.module = module;
				v.id = line.substr(0, language);
				if (language != string::npos) v.language = line.substr(language + 1, variant == string::npos ? variant : variant - language - 1);
				if (v.language == "(null)" || v.language == "none") v.language.clear();
				// eSpeak NG also lists each of its voices again with each of its about 100 variants, such as English (America)+Andy. No player could find a voice in such a list.
				string suffix = variant == string::npos ? "" : "+" + line.substr(variant + 1);
				if (v.id.empty() || (suffix.size() > 1 && v.id.size() > suffix.size() && v.id.compare(v.id.size() - suffix.size(), suffix.size(), suffix) == 0)) continue;
				v.name = v.id + " (" + module + ")";
				found.push_back(v);
			}
			if (found.size() == previous_count) found.push_back({module, default_language, module, ""}); // Not all modules can list their voices.
		}
		lock_guard<mutex> lock(cache_mutex);
		cache = found;
	}
	string old_module, old_id;
	if (current_voice < voices.size()) {
		old_module = voices[current_voice].module;
		old_id = voices[current_voice].id;
	}
	voices.assign(1, voice{engine_name, default_language, "", ""}); // Whatever the user has chosen in the configuration of Speech Dispatcher.
	voices.insert(voices.end(), found.begin(), found.end());
	current_voice = 0;
	for (size_t i = 0; i < voices.size(); i++) if (voices[i].module == old_module && voices[i].id == old_id) {
		current_voice = i;
		break;
	}
	if (modules_changed) apply_voice(current_voice);
}

bool speechd_engine::apply_voice(int index) {
	const voice& v = voices[index];
	// The order matters: a language can have its own output module in the configuration, and changing the module resets the voice.
	if (!v.language.empty()) set_setting("LANGUAGE", v.language);
	const string& module = v.module.empty() ? default_module : v.module;
	if (!module.empty() && !set_setting("OUTPUT_MODULE", module)) return false;
	return v.id.empty() ? set_setting("VOICE_TYPE", default_voice_type) : set_setting("SYNTHESIS_VOICE", v.id);
}

bool speechd_engine::is_available() { return connection && !voices.empty(); }

bool speechd_engine::refresh() {
	next_attempt = 0;
	if (voices.empty() ? !connection && !connect() : !ensure_connection()) return report("it can't be reached");
	initialize(true);
	return true;
}

bool speechd_engine::speak(const string &text, bool interrupt, bool blocking) {
	if (text.empty()) {
		set_last_error(LAST_ERROR_INVALID_ARGUMENT, "there is no text to speak");
		return false;
	}
	if (!ensure_connection()) return report("it can't be reached");
	failure = last_error(); // Settings that weren't accepted don't matter here.
	if (interrupt) stop();
	int id = spd_say((SPDConnection*)connection, interrupt ? SPD_IMPORTANT : SPD_MESSAGE, text.c_str());
	if (id < 0) {
		if (!is_connection_lost()) return report("it hasn't accepted the text");
		if (!ensure_connection()) return report("it can't be reached");
		id = spd_say((SPDConnection*)connection, interrupt ? SPD_IMPORTANT : SPD_MESSAGE, text.c_str());
		if (id < 0) return report("it hasn't accepted the text");
	}
	if (client_id) {
		lock_guard<mutex> lock(speech_mutex);
		if (id > finished_id) { // Otherwise it has finished before we got here.
			if (pending.empty()) last_progress = SDL_GetTicks();
			pending.emplace_back(id, text.size());
		}
	}
	if (blocking) while (is_speaking()) wait(5);
	return true;
}

// Called by the thread of libspeechd.
void speechd_engine::on_event(size_t message_id, size_t client_id, int type) {
	lock_guard<mutex> lock(g_speechd_engines_mutex);
	for (speechd_engine* e : g_speechd_engines) {
		if (e->client_id != client_id) continue;
		lock_guard<mutex> speech_lock(e->speech_mutex);
		int id = message_id;
		// The messages of a client are spoken in order, so this also ends any previous one whose own event was not sent.
		if (type == SPD_EVENT_BEGIN) e->begun_id = max(e->begun_id, id--);
		e->finished_id = max(e->finished_id, id);
		while (!e->pending.empty() && e->pending.front().first <= e->finished_id) e->pending.pop_front();
		e->last_progress = SDL_GetTicks();
	}
}

bool speechd_engine::is_speaking() {
	bool lost = is_connection_lost();
	lock_guard<mutex> lock(speech_mutex);
	if (pending.empty()) return false;
	// Speech Dispatcher drops some messages without an event, for example if the output module fails. So give up if a message doesn't begin within 20 seconds, or if it takes far longer than the slowest voice needs for its text.
	uint64_t limit = 20000;
	if (pending.front().first <= begun_id) limit += pending.front().second * 2000;
	if (lost || SDL_GetTicks() - last_progress > limit) pending.clear();
	return !pending.empty();
}

bool speechd_engine::stop() {
	if (is_connection_lost()) {
		if (connection) fail(LAST_ERROR_CONNECTION_LOST, "the connection is lost");
		return report("it can't be reached");
	}
	spd_cancel((SPDConnection*)connection);
	spd_stop((SPDConnection*)connection);
	lock_guard<mutex> lock(speech_mutex);
	pending.clear();
	return true;
}

float speechd_engine::get_rate() { return rate; }
float speechd_engine::get_pitch() { return pitch; }
float speechd_engine::get_volume() { return volume; }
void speechd_engine::set_rate(float rate) { set_setting("RATE", to_string(this->rate = clamp(int(lround(rate)), -100, 100))); }
void speechd_engine::set_pitch(float pitch) { set_setting("PITCH", to_string(this->pitch = clamp(int(lround(pitch)), -100, 100))); }
void speechd_engine::set_volume(float volume) { set_setting("VOLUME", to_string(this->volume = clamp(int(lround(volume)), -100, 100))); }
bool speechd_engine::get_rate_range(float& minimum, float& midpoint, float& maximum) { minimum = -100; midpoint = 0; maximum = 100; return spd_send_data != nullptr; }
bool speechd_engine::get_pitch_range(float& minimum, float& midpoint, float& maximum) { return get_rate_range(minimum, midpoint, maximum); }
bool speechd_engine::get_volume_range(float& minimum, float& midpoint, float& maximum) { return get_rate_range(minimum, midpoint, maximum); }
int speechd_engine::get_voice_count() { return voices.size(); }
string speechd_engine::get_voice_name(int index) { return index >= 0 && index < voices.size() ? voices[index].name : ""; }
string speechd_engine::get_voice_language(int index) { return index >= 0 && index < voices.size() ? voices[index].language : ""; }
int speechd_engine::get_current_voice() { return current_voice; }

bool speechd_engine::set_voice(int index) {
	if (index < 0 || index >= voices.size()) return false;
	if (!ensure_connection()) return report("it can't be reached");
	if (!apply_voice(index)) {
		const last_error reason = failure;
		apply_voice(current_voice);
		if (index == 0 && current_voice == 0) return true; // A libspeechd without spd_send_data only has the default voice.
		failure = reason;
		return report("it can't use this voice");
	}
	current_voice = index;
	return true;
}

std::string platform_get_font() {
	for (const char* dir : {"/usr/share/fonts/truetype/dejavu/", "/usr/share/fonts/dejavu/", "/usr/share/fonts/TTF/", "/usr/share/fonts/truetype/liberation/", "/usr/share/fonts/liberation/", "/usr/share/fonts/truetype/noto/", "/usr/share/fonts/noto/", "/usr/share/fonts/truetype/freefont/", "/usr/share/fonts/truetype/"})
		for (const char* name : {"DejaVuSans.ttf", "LiberationSans-Regular.ttf", "NotoSans-Regular.ttf", "FreeSans.ttf"}) if (Poco::File(std::string(dir) + name).exists()) return std::string(dir) + name;
	return "";
}
void register_native_tts() { tts_engine_register("speechd", []() -> shared_ptr<tts_engine> { return make_shared<speechd_engine>(); }); }

// There is no native dialog api that every Linux desktop shares, so just like SDL does for message boxes, we launch zenity or failing that kdialog. SDL_CreateProcess passes each argument straight to the program with no shell in between, and script provided text is always joined to its option as in --title=text so that it can't be mistaken for another option.
// Returns the program's exit code, or -1 if it couldn't be started or didn't exit normally.
static int run_dialog(const vector<string>& args, const string& input, string& output, const vector<pair<string, string>>& environment = {}) {
	vector<const char*> argv;
	for (const string& arg : args) argv.push_back(arg.c_str());
	argv.push_back(nullptr);
	SDL_PropertiesID props = SDL_CreateProperties();
	if (!props) return -1;
	SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
	SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, input.empty() ? SDL_PROCESS_STDIO_NULL : SDL_PROCESS_STDIO_APP);
	SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
	SDL_Environment* variables = environment.empty() ? nullptr : SDL_CreateEnvironment(true);
	for (const auto& variable : environment) if (variables) SDL_SetEnvironmentVariable(variables, variable.first.c_str(), variable.second.c_str(), true);
	if (variables) SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, variables);
	SDL_Process* process = SDL_CreateProcessWithProperties(props);
	SDL_DestroyProperties(props);
	SDL_DestroyEnvironment(variables);
	if (!process) return -1;
	// Both pipes are non-blocking, so service them while pumping events to stop the desktop from reporting the game window as unresponsive. The program closes its output when it exits.
	SDL_IOStream* in = input.empty() ? nullptr : SDL_GetProcessInput(process);
	SDL_IOStream* out = SDL_GetProcessOutput(process);
	size_t written = 0;
	char buffer[4096];
	while (out) {
		if (in) {
			written += SDL_WriteIO(in, input.data() + written, input.size() - written);
			if (written >= input.size() || SDL_GetIOStatus(in) == SDL_IO_STATUS_ERROR) {
				SDL_CloseIO(in); // The program waits for the end of its input.
				in = nullptr;
			}
		}
		size_t count = SDL_ReadIO(out, buffer, sizeof(buffer));
		output.append(buffer, count);
		if (count) continue;
		if (SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY) break;
		if (SDL_IsMainThread()) SDL_PumpEvents();
		SDL_Delay(5);
	}
	int exit_code = -1;
	if (!SDL_WaitProcess(process, true, &exit_code)) exit_code = -1;
	SDL_DestroyProcess(process);
	return exit_code == 255 ? -1 : exit_code; // Both programs exit with -1 when they reject their arguments or fail to create the dialog.
}

string linux_input_box(const string& title, const string& text, const string& default_value) {
	string output;
	int exit_code = run_dialog({"zenity", "--entry", "--title=" + title, "--text=" + escape_dialog_label(text, true), "--entry-text=" + default_value}, "", output, g_zenity_environment);
	bool accepted = exit_code == 0 || exit_code == 10, canceled = exit_code == 11 || exit_code == 12; // With 1, it couldn't reach the display. Programs that imitate zenity can still return 0.
	if (!accepted && !canceled) {
		output.clear();
		vector<string> args = {"kdialog", "--title=" + (title.empty() ? " " : title), "--inputbox=" + escape_dialog_label(escape_qt_text(text), false)};
		// The default value can only be a separate argument here, and Qt looks for its own options such as -stylesheet=file even after --. Such a value is left out, while negative numbers are harmless.
		if (default_value.size() < 2 || default_value[0] != '-' || (default_value[1] >= '0' && default_value[1] <= '9')) args.insert(args.end(), {"--", default_value});
		exit_code = run_dialog(args, "", output);
		accepted = exit_code == 0;
		canceled = exit_code == 1;
	}
	if (!accepted && !canceled) set_last_error(LAST_ERROR_NOT_SUPPORTED, "the dialog can't be shown, as neither zenity nor kdialog works");
	if (!accepted) return "\xff";
	if (!output.empty() && output.back() == '\n') output.pop_back(); // Added by the program.
	return output;
}

bool linux_info_box(const string& title, const string& text, const string& value) {
	// Neither program can show a label above its text viewer, so the label becomes the beginning of the text. This goes through standard input because the length of an argument is limited.
	string content = text.empty() ? value : text + "\n\n" + value, output;
	int exit_code = run_dialog({"zenity", "--text-info", "--title=" + title}, content, output, g_zenity_environment);
	bool shown = exit_code == 0 || (exit_code >= 10 && exit_code <= 12); // As in linux_input_box.
	if (!shown) {
		string escaped; // Kdialog adds one line after the other to its viewer, which looks for HTML in each of them.
		for (size_t start = 0, end; start < content.size(); start = end) {
			end = content.find('\n', start);
			const bool last = end == string::npos;
			escaped += escape_qt_text(content.substr(start, last ? end : end - start));
			if (!last) escaped += '\n';
			end = last ? content.size() : end + 1;
		}
		exit_code = run_dialog({"kdialog", "--title=" + (title.empty() ? " " : title), "--textbox=-"}, escaped, output);
		shown = exit_code == 0 || exit_code == 1;
	}
	if (!shown) set_last_error(LAST_ERROR_NOT_SUPPORTED, "the dialog can't be shown, as neither zenity nor kdialog works");
	return shown;
}

// SDL's own message boxes also use zenity, but only with buttons that no key is connected to, and without it they are drawn directly on the screen, where Orca can't read them. The buttons of both programs have access keys. GTK is not loaded into this process because it could conflict with the version that a plugin or the tray icons of SDL have loaded.
bool linux_message_box(const string& title, const string& text, const vector<message_box_button>& buttons, unsigned int flags, int& result) {
	if (buttons.empty()) return false;
	for (const char* icon_option : {"--icon-name", "--icon"}) {
		string output;
		const int exit_code = run_dialog(zenity_message_box_command(title, text, buttons, flags, icon_option), "", output, g_zenity_environment); // Not within the next call, which could copy the output first.
		if (zenity_message_box_result(exit_code, output, buttons, result)) return true;
	}
	vector<string> args = kdialog_message_box_command(title, text, buttons, flags);
	string output;
	if (args.empty()) return false;
	const int exit_code = run_dialog(args, "", output);
	return kdialog_message_box_result(exit_code, output, buttons, result);
}

uint64_t system_running_milliseconds() {
	struct timespec ts;
	if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) return 0;
	return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Asks logind how long the user's session has been idle. The session is only marked idle after the desktop's own delay, or on a text console after 5 minutes without input, so this is 0 until then and also wherever logind isn't available. sd-bus is loaded at runtime so that NVGT and compiled games don't depend on systemd.
uint64_t linux_idle_ticks() {
	static int (*bus_open_system)(void**) = nullptr;
	static void* (*bus_unref)(void*) = nullptr;
	static int (*bus_get_property_trivial)(void*, const char*, const char*, const char*, const char*, void*, char, void*) = nullptr;
	static Poco::SharedLibrary lib;
	static void* bus = nullptr;
	static bool load_attempted = false;
	static mutex bus_mutex; // An sd_bus connection must not be used by several threads at once.
	lock_guard<mutex> lock(bus_mutex);
	if (!load_attempted) {
		load_attempted = true;
		for (const char* name : {"libsystemd.so.0", "libelogind.so.0"}) {
			try {
				lib.load(name);
				*(void**)&bus_open_system = lib.getSymbol("sd_bus_open_system");
				*(void**)&bus_unref = lib.getSymbol("sd_bus_unref");
				*(void**)&bus_get_property_trivial = lib.getSymbol("sd_bus_get_property_trivial");
				break;
			} catch (Poco::Exception&) {
				if (lib.isLoaded()) lib.unload();
			}
		}
	}
	if (!lib.isLoaded() || (!bus && bus_open_system(&bus) < 0)) return 0;
	auto get_property = [](const char* name, char type, void* value) { return bus_get_property_trivial(bus, "org.freedesktop.login1", "/org/freedesktop/login1/session/auto", "org.freedesktop.login1.Session", name, nullptr, type, value) >= 0; };
	int idle = 0;
	uint64_t idle_since = 0; // Microseconds on CLOCK_MONOTONIC.
	if (!get_property("IdleHint", 'b', &idle) || (idle && !get_property("IdleSinceHintMonotonic", 't', &idle_since))) {
		bus = bus_unref(bus); // Reconnect next time in case the connection was lost.
		return 0;
	}
	struct timespec ts;
	if (!idle || clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
	uint64_t now = uint64_t(ts.tv_sec) * 1000000 + ts.tv_nsec / 1000;
	return now > idle_since ? (now - idle_since) / 1000 : 0;
}

#endif

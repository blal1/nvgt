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
#include "tts.h"
#include <cstdlib>
#include <memory>
#include <mutex>
#include <time.h>
#include <Poco/File.h>
#include <Poco/SharedLibrary.h>
#include <stdexcept>
#include <vector>
#include <SDL3/SDL.h>
using namespace std;

#define spd_open2 (*spd_open2)
#define spd_close (*spd_close)
#define spd_say (*spd_say)
#define spd_stop (*spd_stop)
#define spd_cancel (*spd_cancel)
#include <speech-dispatcher/libspeechd.h>
#undef spd_open2
#undef spd_close
#undef spd_say
#undef spd_stop
#undef spd_cancel

static Poco::SharedLibrary g_speechd_lib;
static bool g_speechd_lib_loaded = false;

static bool load_speechd_library() {
	if (g_speechd_lib_loaded) return true;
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
		g_speechd_lib_loaded = true;
		return true;
	} catch (Poco::Exception&) {
		return false;
	}
}

speechd_engine::speechd_engine() : tts_engine_impl("Speech Dispatcher"), connection(nullptr), loaded(false) {
	if (!load_speechd_library()) return;
	// A null address makes spd_open2 use (and free) the default one. Its error pointer must not be null: libspeechd stores a message through it on failure without checking, which crashed whenever Speech Dispatcher couldn't be reached.
	char* error = nullptr;
	connection = spd_open2("NVGT", nullptr, nullptr, SPD_MODE_THREADED, nullptr, true, &error);
	free(error);
	if (!connection) return;
	loaded = true;
}

speechd_engine::~speechd_engine() {
	if (connection) {
		spd_close((SPDConnection*)connection);
		connection = nullptr;
	}
}

bool speechd_engine::is_available() { return loaded && connection != nullptr; }

bool speechd_engine::speak(const std::string &text, bool interrupt, bool blocking) {
	if (!is_available() || text.empty()) return false;
	if (interrupt) {
		spd_stop((SPDConnection*)connection);
		spd_cancel((SPDConnection*)connection);
	}
	return spd_say((SPDConnection*)connection, interrupt ? SPD_IMPORTANT : SPD_MESSAGE, text.c_str()) >= 0;
}

bool speechd_engine::is_speaking() { return false; }

bool speechd_engine::stop() {
	if (!is_available()) return false;
	spd_cancel((SPDConnection*)connection);
	spd_stop((SPDConnection*)connection);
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
static int run_dialog(const vector<string>& args, const string& input, string& output) {
	vector<const char*> argv;
	for (const string& arg : args) argv.push_back(arg.c_str());
	argv.push_back(nullptr);
	SDL_PropertiesID props = SDL_CreateProperties();
	if (!props) return -1;
	SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
	SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, input.empty() ? SDL_PROCESS_STDIO_NULL : SDL_PROCESS_STDIO_APP);
	SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
	SDL_Process* process = SDL_CreateProcessWithProperties(props);
	SDL_DestroyProperties(props);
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

// Both programs expand backslash escapes in label text, and zenity also treats an underscore as the marker of an access key.
static string escape_dialog_label(const string& text, bool escape_underscores) {
	string result;
	for (char c : text) {
		if (c == '\\' || (c == '_' && escape_underscores)) result += c;
		result += c;
	}
	return result;
}

string linux_input_box(const string& title, const string& text, const string& default_value) {
	string output;
	int exit_code = run_dialog({"zenity", "--entry", "--title=" + title, "--text=" + escape_dialog_label(text, true), "--entry-text=" + default_value}, "", output);
	if (exit_code < 0) {
		output.clear();
		vector<string> args = {"kdialog", "--title=" + title, "--inputbox=" + escape_dialog_label(text, false)};
		// The default value can only be a separate argument here, and Qt looks for its own options such as -stylesheet=file even after --. Such a value is left out, while negative numbers are harmless.
		if (default_value.size() < 2 || default_value[0] != '-' || (default_value[1] >= '0' && default_value[1] <= '9')) args.insert(args.end(), {"--", default_value});
		exit_code = run_dialog(args, "", output);
	}
	if (exit_code != 0) return "\xff";
	if (!output.empty() && output.back() == '\n') output.pop_back(); // Added by the program.
	return output;
}

bool linux_info_box(const string& title, const string& text, const string& value) {
	// Neither program can show a label above its text viewer, so the label becomes the beginning of the text. This goes through standard input because the length of an argument is limited.
	string content = text.empty() ? value : text + "\n\n" + value, output;
	int exit_code = run_dialog({"zenity", "--text-info", "--title=" + title}, content, output);
	if (exit_code < 0) exit_code = run_dialog({"kdialog", "--title=" + title, "--textbox=-"}, content, output);
	return exit_code >= 0;
}

unsigned long long system_running_milliseconds() {
	struct timespec ts;
	if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) return 0;
	return (unsigned long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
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

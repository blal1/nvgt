/* win.cpp - code that only gets built when compiling for windows, things like SAPI, keyhooks etc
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

#ifdef _WIN32 // Never include win.h outside of windows builds and this file can be lazy wildcarded into builds.
#define VC_EXTRALEAN

#define NOMINMAX
#include <windows.h>
#include <winuser.h>
#include <commctrl.h>
#include <windows_process_watcher.h>
#include <algorithm>
#include <thread>
#include <memory>
#include <atomic>
#include <chrono>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <stdexcept>
#include <Poco/File.h>
#include <Poco/UnicodeConverter.h>
#include <SDL3/SDL_messagebox.h>
#include "win.h"

using namespace std;

std::string platform_get_font() {
	const char* root = getenv("SystemRoot");
	std::string dir = std::string(root ? root : "C:/Windows") + "/Fonts/";
	for (const char* name : {"arial.ttf", "segoeui.ttf", "tahoma.ttf", "verdana.ttf"}) if (Poco::File(dir + name).exists()) return dir + name;
	return "";
}
void register_native_tts() { tts_engine_register("sapi5", []() -> shared_ptr<tts_engine> { return make_shared<sapi5_engine>(); }); }

sapi5_engine::sapi5_engine() : tts_engine_impl("SAPI5") {
	inst = (sb_sapi *)malloc(sizeof(sb_sapi));
	if (!inst) throw runtime_error("Failed to allocate SAPI5 instance");
	memset(inst, 0, sizeof(sb_sapi));
	if (!sb_sapi_initialise(inst)) {
		free(inst);
		throw runtime_error("Failed to initialize SAPI5 engine");
	}
}
sapi5_engine::~sapi5_engine() {
	if (inst) {
		sb_sapi_cleanup(inst);
		free(inst);
	}
}
bool sapi5_engine::is_available() { return true; }
tts_pcm_generation_state sapi5_engine::get_pcm_generation_state() { return PCM_PREFERRED; }
tts_audio_data* sapi5_engine::speak_to_pcm(const string &text) {
	if (text.empty()) return nullptr;
	void *temp = nullptr;
	int bufsize = 0;
	if (!sb_sapi_speak_to_memory(inst, const_cast<char*>(text.c_str()), &temp, &bufsize)) return nullptr;
	if (!temp || bufsize <= 0) return nullptr;
	return new tts_audio_data(this, temp, bufsize, sb_sapi_get_sample_rate(inst), sb_sapi_get_channels(inst), sb_sapi_get_bit_depth(inst));
}
float sapi5_engine::get_rate() { return sb_sapi_get_rate(inst); }
float sapi5_engine::get_pitch() { return sb_sapi_get_pitch(inst); }
float sapi5_engine::get_volume() { return sb_sapi_get_volume(inst); }
void sapi5_engine::set_rate(float rate) { sb_sapi_set_rate(inst, rate); }
void sapi5_engine::set_pitch(float pitch) { sb_sapi_set_pitch(inst, pitch); }
void sapi5_engine::set_volume(float volume) { sb_sapi_set_volume(inst, volume); }
bool sapi5_engine::get_rate_range(float& minimum, float& midpoint, float& maximum) { minimum = -10; midpoint = 0; maximum = 10; return true; }
bool sapi5_engine::get_pitch_range(float& minimum, float& midpoint, float& maximum) { minimum = -10; midpoint = 0; maximum = 10; return true; }
bool sapi5_engine::get_volume_range(float& minimum, float& midpoint, float& maximum) { minimum = 0; midpoint = 50; maximum = 100; return true; }
int sapi5_engine::get_voice_count() { return inst->voice_count; }
string sapi5_engine::get_voice_name(int index) {
	if (index < 0 || index >= inst->voice_count) return "";
	char *result = sb_sapi_get_voice_name(inst, index);
	return result? string(result) : "";
}
string sapi5_engine::get_voice_language(int index) {
	if (!inst || index < 0 || index >= get_voice_count()) return "";
	char *lang = sb_sapi_get_voice_language(inst, index);
	return lang ? string(lang) : "";
}
bool sapi5_engine::set_voice(int voice) {
	if (voice < 0 || voice >= inst->voice_count) return false;
	if (!sb_sapi_set_voice(inst, voice)) return false;
	return true;
}
int sapi5_engine::get_current_voice() { return sb_sapi_get_voice(inst); }
bool sapi5_engine::refresh() { return sb_sapi_refresh_voices(inst); }

// Thanks Quentin Cosendey (Universal Speech) for this jaws keyboard hook code as well as to male-srdiecko and silak for various improvements and fixes that have taken place since initial implementation.
bool g_alt_pressed = false;
bool g_caps_pressed = false;
bool g_insert_pressed = false;
static HHOOK g_keyhook_handle = nullptr;
std::atomic<bool> g_keyhook_active{false};
static std::unique_ptr<ProcessWatcher> g_process_watcher = nullptr;
static std::thread g_process_watcher_thread;
static std::atomic<bool> g_process_watcher_running{false};
static std::atomic<bool> g_window_focused{false};
static std::atomic<bool> g_jhookldr_process_running{false};
static std::atomic<bool> g_keyhook_needs_uninstall{false};
static std::atomic<bool> g_keyhook_needs_install{false};
// Used to control/reset various keys, usually insert, when toggling keyhook.
void send_keyboard_input(WORD vk_code, bool key_up) {
	INPUT input = {};
	input.type = INPUT_KEYBOARD;
	input.ki.wVk = vk_code;
	input.ki.dwFlags = key_up ? KEYEVENTF_KEYUP : 0;
	input.ki.time = 0;
	input.ki.dwExtraInfo = 0;
	SendInput(1, &input, sizeof(INPUT));
}
LRESULT CALLBACK HookKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
	if (nCode != HC_ACTION)
		return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
	bool window_focused = g_window_focused.load();
	bool process_running = g_jhookldr_process_running.load();
	// Block keys only if both conditions are met:
	// 1. Our NVGT window is focused
	// 2. jhookldr.exe process is running
	if (!window_focused || !process_running)
		return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
	PKBDLLHOOKSTRUCT p = reinterpret_cast<PKBDLLHOOKSTRUCT>(lParam);
	UINT vkCode = p->vkCode;
	bool altDown = p->flags & LLKHF_ALTDOWN;
	bool keyDown = (p->flags & LLKHF_UP) == 0;
	g_alt_pressed = altDown;
	if (vkCode != VK_CAPITAL && vkCode != VK_INSERT && (g_caps_pressed || g_insert_pressed))
		return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
	switch (vkCode) {
		case VK_INSERT:
			g_insert_pressed = keyDown;
			return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
		case VK_CAPITAL:
			g_caps_pressed = keyDown;
			return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
		case VK_NUMLOCK:
		case VK_LCONTROL:
		case VK_RCONTROL:
		case VK_LSHIFT:
		case VK_RSHIFT:
			return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
		default:
			return 0; // Block other keys when window is focused
	}
	return CallNextHookEx(g_keyhook_handle, nCode, wParam, lParam);
}
void process_watcher_thread_func(const std::string& process_name) {
	g_process_watcher = std::make_unique<ProcessWatcher>(process_name);
	int elapsed_time = 10; // Start with fast checking
	bool found_process = false;
	while (g_process_watcher_running.load()) {
		std::this_thread::sleep_for(std::chrono::milliseconds(elapsed_time));
		// Check if hook is still installed.
		if (!g_keyhook_active) break;
		// Process watcher runs independently but only sends commands when window is focused
		if (!g_window_focused.load()) continue;
		// Check if process died.
		if (found_process && !g_process_watcher->monitor()) {
			elapsed_time = 60; // Slow down checking when process is dead
			found_process = false;
			g_jhookldr_process_running.store(false);
			g_keyhook_needs_uninstall = true;
			continue;
		} else if (!found_process) {
			if (g_process_watcher->find()) {
				found_process = true;
				elapsed_time = 10; // Speed up checking when process is found
				g_jhookldr_process_running.store(true);
				g_keyhook_needs_install = true;
			} else g_jhookldr_process_running.store(false);
		} else g_jhookldr_process_running.store(true);
	}
}
bool start_process_watcher(const std::string& process_name) {
	if (g_process_watcher_running.load()) {
		return false; // Already running
	}
	g_process_watcher_running.store(true);
	g_process_watcher_thread = std::thread(process_watcher_thread_func, process_name);
	return true;
}
void stop_process_watcher() {
	if (g_process_watcher_running.load()) {
		g_process_watcher_running.store(false);
		if (g_process_watcher_thread.joinable())
			g_process_watcher_thread.join();
		g_process_watcher.reset();
		g_jhookldr_process_running.store(false);
	}
}
// Function to only reinstall keyhook without affecting process watcher
bool reinstall_keyhook_only() {
	// Remove existing hook
	if (g_keyhook_handle) {
		UnhookWindowsHookEx(g_keyhook_handle);
		g_keyhook_handle = nullptr;
	}
	// Install new hook
	g_keyhook_handle = SetWindowsHookEx(WH_KEYBOARD_LL, HookKeyboardProc, GetModuleHandle(NULL), NULL);
	g_keyhook_active = true;
	if (g_keyhook_handle) {
		send_keyboard_input(VK_INSERT, true);
		return true;
	} else {
		g_keyhook_active = false;
		return false;
	}
}
bool install_keyhook() {
	if (g_keyhook_handle)
		uninstall_keyhook();
	g_keyhook_handle = SetWindowsHookEx(WH_KEYBOARD_LL, HookKeyboardProc, GetModuleHandle(NULL), NULL);
	g_keyhook_active = true;
	if (g_keyhook_handle) {
		send_keyboard_input(VK_INSERT, true);
		// Automatically start process watcher for jhookldr.exe (only on first install)
		if (!g_process_watcher_running.load())
			start_process_watcher("jhookldr.exe");
		return true;
	} else {
		set_last_system_error(GetLastError(), "the keyboard hook", "it can't be installed");
		return false;
	}
}
void remove_keyhook() {
	if (!g_keyhook_handle)
		return;
	UnhookWindowsHookEx(g_keyhook_handle);
	g_keyhook_handle = nullptr;
}
void uninstall_keyhook() {
	remove_keyhook();
	stop_process_watcher();
	g_keyhook_active = false;
}
// Function to process keyhook commands in main thread.
void process_keyhook_commands() {
	if (g_keyhook_needs_uninstall) {
		g_keyhook_needs_uninstall = false;
		// Process died - actually uninstall hook via WinAPI to prevent JAWS from replacing it
		if (g_keyhook_handle) {
			UnhookWindowsHookEx(g_keyhook_handle);
			g_keyhook_handle = nullptr;
		}
	}
	if (g_keyhook_needs_install) {
		g_keyhook_needs_install = false;
		// Process found - if window is focused and hook not installed, install it
		if (!g_keyhook_handle && g_window_focused.load()) {
			g_keyhook_handle = SetWindowsHookEx(WH_KEYBOARD_LL, HookKeyboardProc, GetModuleHandle(NULL), NULL);
			if (g_keyhook_handle)
				send_keyboard_input(VK_INSERT, true);
		}
	}
}
void lost_window_focus_platform() {
	g_window_focused.store(false);
	if (g_keyhook_handle) {
		UnhookWindowsHookEx(g_keyhook_handle);
		g_keyhook_handle = nullptr;
	}
}
void regained_window_focus_platform() {
	g_window_focused.store(true);
	if (!g_keyhook_handle && g_keyhook_active) {
		g_keyhook_handle = SetWindowsHookEx(WH_KEYBOARD_LL, HookKeyboardProc, GetModuleHandle(NULL), NULL);
		if (g_keyhook_handle)
			send_keyboard_input(VK_INSERT, true);
	}
}

uint64_t system_running_milliseconds() {
	return GetTickCount64();
}

std::string win_button_name(const std::string& name) {
	int index = name == "OK" ? 0 : name == "Cancel" ? 1 : name == "Yes" ? 5 : name == "No" ? 6 : name == "Close" ? 7 : -1;
	auto get_string = (const wchar_t*(WINAPI*)(int))GetProcAddress(GetModuleHandleW(L"user32.dll"), "MB_GetString"); // Documented, but in no header.
	const wchar_t* text = index > -1 && get_string ? get_string(index) : nullptr;
	std::string result;
	if (text) Poco::UnicodeConverter::convert(text, result);
	return result;
}
// Only version 6 of the common controls has task dialogs, and a program gets version 5 unless a manifest asks for the newer one. The manifest in nvgt.rc is only activated while a message box is shown, so nothing else in the process changes.
static HANDLE common_controls_context() {
	static HANDLE context = []() {
		wchar_t path[MAX_PATH];
		DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
		ACTCTXW info = {};
		info.cbSize = sizeof(info);
		info.dwFlags = ACTCTX_FLAG_HMODULE_VALID | ACTCTX_FLAG_RESOURCE_NAME_VALID;
		if (length && length < MAX_PATH) info.lpSource = path;
		info.lpResourceName = MAKEINTRESOURCEW(2);
		info.hModule = GetModuleHandleW(nullptr);
		return CreateActCtxW(&info);
	}();
	return context;
}
bool win_message_box(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags, bool system_names, HWND owner, int& result) {
	const int first_id = 100; // Lower numbers are those of the system's buttons.
	std::wstring title_u, text_u;
	Poco::UnicodeConverter::convert(title, title_u);
	Poco::UnicodeConverter::convert(text, text_u);
	if (title_u.empty()) title_u = L" "; // Otherwise the name of the program's file is shown.
	std::vector<std::wstring> names(buttons.size());
	std::vector<TASKDIALOG_BUTTON> custom_buttons;
	TASKDIALOGCONFIG config = {};
	int cancel_result = -1;
	for (size_t i = 0; i < buttons.size(); i++) {
		const message_box_button& button = buttons[i];
		int id = first_id + int(i);
		if (system_names) {
			if (button.text == "OK") {
				id = IDOK;
				config.dwCommonButtons |= TDCBF_OK_BUTTON;
			} else if (button.text == "Yes") {
				id = IDYES;
				config.dwCommonButtons |= TDCBF_YES_BUTTON;
			} else if (button.text == "No") {
				id = IDNO;
				config.dwCommonButtons |= TDCBF_NO_BUTTON;
			} else {
				id = IDCANCEL;
				config.dwCommonButtons |= TDCBF_CANCEL_BUTTON;
			}
		} else {
			if (button.is_cancel && cancel_result == -1) id = IDCANCEL;
			Poco::UnicodeConverter::convert(button.text, names[i]);
			custom_buttons.push_back({id, names[i].c_str()});
		}
		if (button.is_cancel && cancel_result == -1) cancel_result = button.id;
		if (button.is_default && !config.nDefaultButton) config.nDefaultButton = id;
	}
	if (flags & SDL_MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT) std::reverse(custom_buttons.begin(), custom_buttons.end());
	config.cbSize = sizeof(config);
	config.hwndParent = owner;
	config.dwFlags = TDF_SIZE_TO_CONTENT | TDF_ALLOW_DIALOG_CANCELLATION; // Escape and alt+f4 close the dialog even if there is no cancel button.
	config.pszWindowTitle = title_u.c_str();
	config.pszContent = text_u.c_str();
	config.pszMainIcon = flags & SDL_MESSAGEBOX_ERROR ? TD_ERROR_ICON : flags & SDL_MESSAGEBOX_WARNING ? TD_WARNING_ICON : flags & SDL_MESSAGEBOX_INFORMATION ? TD_INFORMATION_ICON : nullptr;
	config.cButtons = UINT(custom_buttons.size());
	config.pButtons = custom_buttons.data();
	ULONG_PTR cookie;
	HANDLE context = common_controls_context();
	if (context == INVALID_HANDLE_VALUE || !ActivateActCtx(context, &cookie)) return false;
	int pressed = 0;
	HRESULT status = E_FAIL;
	if (HMODULE library = LoadLibraryW(L"comctl32.dll")) {
		if (auto show = (decltype(&TaskDialogIndirect))GetProcAddress(library, "TaskDialogIndirect")) {
			// Without this, the dialog of a program that has no window yet is blurry on screens with a high resolution.
			auto set_dpi_awareness = (decltype(&SetThreadDpiAwarenessContext))GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext");
			DPI_AWARENESS_CONTEXT previous = set_dpi_awareness ? set_dpi_awareness(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2) : nullptr;
			status = show(&config, &pressed, nullptr, nullptr);
			if (previous) set_dpi_awareness(previous);
		}
		FreeLibrary(library);
	}
	DeactivateActCtx(0, cookie);
	if (FAILED(status)) return false;
	result = -1;
	if (pressed == IDCANCEL) result = cancel_result;
	else if (pressed >= first_id && pressed - first_id < int(buttons.size())) result = buttons[pressed - first_id].id;
	else if (system_names) {
		const char* name = pressed == IDOK ? "OK" : pressed == IDYES ? "Yes" : "No";
		for (const message_box_button& button : buttons) if (button.text == name) result = button.id;
	}
	return true;
}

#endif

/* xplatform.cpp - code and routines that compile on multiple platforms
 * The intent of this module is to reduce the number of preprocessor platform checks in other parts of NVGT's codebase, and to provide a common place for small bits of platform compatibility code that could otherwise cause clutter.
 * It also contains some function registrations (mostly from SDL3) to ease cross platform development. If a function's effect might dramatically change or even be available on certain platforms it is OK to register it here unless it fits better somewhere else.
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

#include <SDL3/SDL.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#ifdef __ANDROID__
#include <Poco/AutoPtr.h>
#include <Poco/DOM/DOMParser.h>
#include <Poco/DOM/Document.h>
#include <Poco/DOM/Element.h>
#include <Poco/DOM/NodeList.h>
#include <Poco/Exception.h>
#endif
#include <filesystem>
#include <string>
#include <vector>
#include <Poco/Clock.h>
#include <Poco/Environment.h>
#include <Poco/File.h>
#include <Poco/Path.h>
#include <Poco/String.h>
#include <Poco/Thread.h>
#include <Poco/UnicodeConverter.h>
#include <Poco/Util/Application.h>
#include <obfuscate.h>
#include <angelscript.h>
#include "nvgt.h"
#include "xplatform.h"

using namespace Poco;

bool running_on_mobile() {
	#if defined(__ANDROID__) || defined(__APPLE__) && TARGET_OS_IPHONE
		return true;
	#else
		return false;
	#endif
}
#ifndef NVGT_STUB
std::string get_nvgt_executable_path() {
	const std::string path = Path::self();
	#ifdef _WIN32
	return path;
	#else
	std::error_code ec;
	const std::filesystem::path resolved = std::filesystem::canonical(path, ec); // The link that a package manager puts in a directory of the PATH is resolved by Linux, but not by macOS.
	return ec ? path : resolved.string();
	#endif
}
void determine_compile_platform() {
	if (g_platform != "auto") return;
	#ifdef _WIN32
		#if defined(_M_ARM64) || defined(__aarch64__)
		g_platform = "windows_arm64";
		#else
		g_platform = "windows";
		#endif
	#elif defined(__linux__) && !defined(__ANDROID__)
		#ifdef __aarch64__
		g_platform = "linux_arm64";
		#else
		g_platform = "linux";
		#endif
	#elif defined(__APPLE__)
	g_platform = "mac"; // Todo: detect difference between IOS and macos (need to look up the correct macros).
	#elif defined(__ANDROID__)
	g_platform = "android";
	#endif
	// else compilation is not supported on this platform.
}
void xplatform_correct_path_to_stubs(Poco::Path& stubpath) {
	#ifdef __APPLE__ // Stub may be in Resources directory of an app bundle.
	if (!File(stubpath).exists() && !icompare(stubpath[stubpath.depth() -2], "MacOS") && !icompare(stubpath[stubpath.depth() -3], "Contents")) stubpath.makeParent().makeParent().pushDirectory("Resources").pushDirectory("stub");
	#endif
}
std::string get_nvgt_lib_directory(const std::string& platform) {
	// The directory containing the libraries for the NVGT currently running is usually just called lib, while all other directories are lib_platform. In any case try to return an absolute path to the libraries given a platform.
	std::string dir;
	bool apple_bundle = File(Path(get_nvgt_executable_path()).makeParent().makeParent().pushDirectory("Frameworks").toString()).exists();
	if (platform == "windows") {
		#if defined(_WIN32) && !defined(_M_ARM64) && !defined(__aarch64__)
		dir = "lib";
		#else
		dir = "lib_windows";
		#endif
	} else if (platform == "windows_arm64") {
		#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
		dir = "lib";
		#else
		dir = "lib_windows_arm64";
		#endif
	} else if (platform == "mac") dir = Environment::os() == POCO_OS_MAC_OS_X? (apple_bundle? "Frameworks" : "lib") : "lib_mac";
	else if (platform == "linux") dir = Poco::Environment::os() == POCO_OS_LINUX && POCO_ARCH != POCO_ARCH_ARM64? "lib" : "lib_linux";
	else if (platform == "linux_arm64") dir = Poco::Environment::os() == POCO_OS_LINUX && POCO_ARCH == POCO_ARCH_ARM64? "lib" : "lib_linux_arm64";
	else if (platform == "android") dir = "lib_android";
	else return ""; // libs not applicable for this platform.
	Path result(get_nvgt_executable_path());
	result.makeParent();
	#ifdef __APPLE__
		if (apple_bundle) {
			result.makeParent();
			if (platform != "mac") result.append("Resources");
		}
	#endif
	result.pushDirectory(dir);
	return result.toString();
}
#else // NVGT_STUB
std::string get_data_location() {
	std::string executable = Poco::Util::Application::instance().commandPath();
	#if defined(__ANDROID__)
	return android_get_main_shared_object();
	#elif defined(__APPLE__)
		#ifndef NVGT_MOBILE
		Path payload_file = Path(Util::Application::instance().commandPath()).makeParent().makeParent().append("Resources/exec");
		#else
		Path payload_file = Path(Util::Application::instance().commandPath()).makeParent().append("exec");
		#endif
		payload_file.makeFile();
		return (Poco::Environment::has("MACOS_BUNDLED_APP") || running_on_mobile()) && File(payload_file).exists()? payload_file.toString() : executable;
	#else
		return executable;
	#endif
}
#endif

#if !defined(_WIN32) && !defined(NVGT_MOBILE)
std::string get_application_path(const std::string& command) {
	#ifndef NVGT_STUB
	return get_nvgt_executable_path();
	#else
	// Poco would do the same, but without following a link. Links to a directory above are left alone, so that a game which isn't started through a link sees the same path as ever.
	std::string path = command;
	Path found;
	if (command.find('/') == std::string::npos) path = Path::find(Environment::get("PATH", ""), command, found) ? found.makeAbsolute().toString() : "";
	std::error_code ec;
	if (path.empty() || !std::filesystem::exists(path, ec)) path = Path::self();
	if (std::filesystem::is_symlink(path, ec)) {
		const std::filesystem::path resolved = std::filesystem::canonical(path, ec);
		if (!ec) path = resolved.string();
	}
	#ifdef __APPLE__
	// The system only sets this variable if it opens the bundle itself, not if the executable within it is started from a terminal or through a link, and the game wouldn't find its code then.
	if (!Environment::has("MACOS_BUNDLED_APP") && File(Path(path).makeAbsolute().makeParent().makeParent().append("Resources/exec")).exists()) Environment::set("MACOS_BUNDLED_APP", "1");
	#endif
	return path;
	#endif
}
#endif

#if defined(__APPLE__) || defined(__ANDROID__)
// The following code allows nvgt's compiler to open files sent to it from finder or other android apps. SDL handles the needed event for us, so we just need to snatch it from the event queue before our normal cross platform sdl event handling takes over after the nvgt script has begun executing.
void InputInit(); // Forward declared from input.cpp
void InputDestroy();
std::string event_requested_file() {
	#ifdef __APPLE__
		if (!Poco::Environment::has("MACOS_BUNDLED_APP")) return ""; // This will certainly not happen outside of the app bundle.
	#endif
	InputInit();
	std::string result;
	Poco::Clock timeout;
	bool old_dropfile_state = SDL_EventEnabled(SDL_EVENT_DROP_FILE);
	SDL_SetEventEnabled(SDL_EVENT_DROP_FILE, true);
	while (!timeout.isElapsed(50000)) {
		Poco::Thread::sleep(5);
		SDL_Event e;
		SDL_PumpEvents();
		if (SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_EVENT_DROP_FILE, SDL_EVENT_DROP_FILE) < 1) continue;
		result = e.drop.data;
		break;
	}
	SDL_SetEventEnabled(SDL_EVENT_DROP_FILE, old_dropfile_state);
	InputDestroy();
	return result;
}
#endif
#ifdef __ANDROID__
std::string android_get_main_shared_object() {
	std::string p;
	Dl_info inf;
	if (dladdr((void*)android_get_main_shared_object, &inf)) p = inf.dli_fname;
	return p;
}
#endif

#ifndef _WIN32
// Dummy versions of functions that are currently only implemented on windows. If some of these get defined on other platforms, this define can be made more complex to avoid the dummy versions clashing.
void lost_window_focus_platform() {}
void regained_window_focus_platform() {}
#endif

static bool has_font_extension(const std::string& path) {
	if (path.size() < 4) return false;
	std::string ext = Poco::toLower(path.substr(path.size() - 4));
	return ext == ".ttf" || ext == ".otf" || ext == ".ttc";
}

#ifdef _WIN32
static std::string strip_win_font_suffix(const std::string& reg_name) {
	std::string s = Poco::trim(reg_name);
	if (!s.empty() && s.back() == ')') {
		std::size_t lp = s.rfind(" (");
		if (lp != std::string::npos) s = Poco::trim(s.substr(0, lp));
	}
	return s;
}

static bool match_win_font_name(const std::string& stripped, const std::string& query, bool allow_regular_suffix) {
	if (Poco::icompare(stripped, query) == 0) return true;
	if (allow_regular_suffix && Poco::icompare(stripped, query + " Regular") == 0) return true;
	// Font collections (.ttc) are registered as "Cambria & Cambria Math (TrueType)".
	std::size_t start = 0;
	while (start < stripped.size()) {
		std::size_t amp = stripped.find(" & ", start);
		std::string part = Poco::trim(amp == std::string::npos ? stripped.substr(start) : stripped.substr(start, amp - start));
		if (Poco::icompare(part, query) == 0) return true;
		if (allow_regular_suffix && Poco::icompare(part, query + " Regular") == 0) return true;
		if (amp == std::string::npos) break;
		start = amp + 3;
	}
	return false;
}

static std::string resolve_win_font_file(const std::string& value, const std::string& base_dir) {
	if (value.empty()) return "";
	if (Path(value).isAbsolute()) return File(value).exists() ? value : "";
	std::string candidate = base_dir + value;
	if (File(candidate).exists()) return candidate;
	std::string win_fonts = Poco::Environment::get("WINDIR", "C:\\Windows") + "\\Fonts\\" + value;
	if (File(win_fonts).exists()) return win_fonts;
	return "";
}

static std::string find_win_font_in_hive(HKEY hive, const std::string& base_dir, const std::string& query) {
	HKEY key = nullptr;
	if (RegOpenKeyExW(hive, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, KEY_READ, &key) != ERROR_SUCCESS) return "";
	std::string exact_match;
	std::string regular_match;
	DWORD index = 0;
	wchar_t name_buf[512];
	BYTE data_buf[1024];
	while (true) {
		DWORD name_len = static_cast<DWORD>(std::size(name_buf));
		DWORD data_len = sizeof(data_buf);
		DWORD type = 0;
		LONG rc = RegEnumValueW(key, index++, name_buf, &name_len, nullptr, &type, data_buf, &data_len);
		if (rc == ERROR_NO_MORE_ITEMS) break;
		if (rc != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) continue;
		std::wstring wname(name_buf, name_len);
		std::wstring wdata(reinterpret_cast<const wchar_t*>(data_buf), data_len / sizeof(wchar_t));
		while (!wdata.empty() && wdata.back() == L'\0') wdata.pop_back();
		std::string utf8_name, utf8_data;
		Poco::UnicodeConverter::toUTF8(wname, utf8_name);
		Poco::UnicodeConverter::toUTF8(wdata, utf8_data);
		std::string stripped = strip_win_font_suffix(utf8_name);
		if (match_win_font_name(stripped, query, false)) {
			std::string resolved = resolve_win_font_file(utf8_data, base_dir);
			if (!resolved.empty()) {
				exact_match = resolved;
				break;
			}
		} else if (regular_match.empty() && match_win_font_name(stripped, query, true)) {
			std::string resolved = resolve_win_font_file(utf8_data, base_dir);
			if (!resolved.empty()) regular_match = resolved;
		}
	}
	RegCloseKey(key);
	return !exact_match.empty() ? exact_match : regular_match;
}

static std::string platform_find_font(const std::string& name) {
	std::string local_app = Poco::Environment::get("LOCALAPPDATA", "");
	if (!local_app.empty()) {
		std::string user_hit = find_win_font_in_hive(HKEY_CURRENT_USER, local_app + "\\Microsoft\\Windows\\Fonts\\", name);
		if (!user_hit.empty()) return user_hit;
	}
	std::string win_dir = Poco::Environment::get("WINDIR", "C:\\Windows");
	return find_win_font_in_hive(HKEY_LOCAL_MACHINE, win_dir + "\\Fonts\\", name);
}
#elif defined(__linux__) && !defined(__ANDROID__)
// Fontconfig is loaded at runtime so that NVGT and compiled games don't depend on it. A family that isn't installed is not replaced by a similar one, so that the script can tell and choose another.
static std::string find_font_via_fontconfig(const std::string& name) {
	struct FcPattern;
	struct FcConfig;
	struct FcObjectSet;
	struct FcFontSet { int nfont; int sfont; FcPattern** fonts; };

	static void* lib = dlopen("libfontconfig.so.1", RTLD_LAZY);
	if (!lib) return "";
	static auto fn_pattern_create = reinterpret_cast<FcPattern* (*)()>(dlsym(lib, "FcPatternCreate"));
	static auto fn_add_str = reinterpret_cast<int (*)(FcPattern*, const char*, const unsigned char*)>(dlsym(lib, "FcPatternAddString"));
	static auto fn_cfg_sub = reinterpret_cast<int (*)(FcConfig*, FcPattern*, int)>(dlsym(lib, "FcConfigSubstitute"));
	static auto fn_def_sub = reinterpret_cast<void (*)(FcPattern*)>(dlsym(lib, "FcDefaultSubstitute"));
	static auto fn_match = reinterpret_cast<FcPattern* (*)(FcConfig*, FcPattern*, int*)>(dlsym(lib, "FcFontMatch"));
	static auto fn_get_str = reinterpret_cast<int (*)(const FcPattern*, const char*, int, unsigned char**)>(dlsym(lib, "FcPatternGetString"));
	static auto fn_destroy = reinterpret_cast<void (*)(FcPattern*)>(dlsym(lib, "FcPatternDestroy"));
	static auto fn_objects_create = reinterpret_cast<FcObjectSet* (*)()>(dlsym(lib, "FcObjectSetCreate"));
	static auto fn_objects_add = reinterpret_cast<int (*)(FcObjectSet*, const char*)>(dlsym(lib, "FcObjectSetAdd"));
	static auto fn_objects_destroy = reinterpret_cast<void (*)(FcObjectSet*)>(dlsym(lib, "FcObjectSetDestroy"));
	static auto fn_list = reinterpret_cast<FcFontSet* (*)(FcConfig*, FcPattern*, FcObjectSet*)>(dlsym(lib, "FcFontList"));
	static auto fn_set_destroy = reinterpret_cast<void (*)(FcFontSet*)>(dlsym(lib, "FcFontSetDestroy"));
	if (!fn_pattern_create || !fn_add_str || !fn_cfg_sub || !fn_def_sub || !fn_match || !fn_get_str || !fn_destroy || !fn_objects_create || !fn_objects_add || !fn_objects_destroy || !fn_list || !fn_set_destroy) return "";

	const unsigned char* fc_name = reinterpret_cast<const unsigned char*>(name.c_str());
	std::string result_path;
	unsigned char* file = nullptr;
	FcPattern* pat = fn_pattern_create();
	if (!pat) return "";
	fn_add_str(pat, "family", fc_name);
	fn_cfg_sub(nullptr, pat, 0); // FcMatchPattern = 0
	fn_def_sub(pat);
	int res = 0;
	FcPattern* match = fn_match(nullptr, pat, &res);
	fn_destroy(pat);
	if (match) {
		bool family_matches = Poco::icompare(name, "sans") == 0 || Poco::icompare(name, "sans-serif") == 0 || Poco::icompare(name, "serif") == 0 || Poco::icompare(name, "monospace") == 0;
		unsigned char* family = nullptr;
		for (int i = 0; !family_matches && fn_get_str(match, "family", i, &family) == 0 && family; i++) family_matches = Poco::icompare(name, reinterpret_cast<const char*>(family)) == 0;
		if (family_matches && fn_get_str(match, "file", 0, &file) == 0 && file && File(reinterpret_cast<const char*>(file)).exists()) result_path = reinterpret_cast<const char*>(file);
		fn_destroy(match);
	}
	if (!result_path.empty()) return result_path;

	// Matching only considers families, so list the fonts to find a full name such as DejaVu Sans Bold.
	pat = fn_pattern_create();
	FcObjectSet* objects = fn_objects_create();
	if (pat && objects) {
		fn_add_str(pat, "fullname", fc_name);
		fn_objects_add(objects, "file");
		if (FcFontSet* fonts = fn_list(nullptr, pat, objects)) {
			for (int i = 0; i < fonts->nfont && result_path.empty(); i++) {
				if (fn_get_str(fonts->fonts[i], "file", 0, &file) == 0 && file && File(reinterpret_cast<const char*>(file)).exists()) result_path = reinterpret_cast<const char*>(file);
			}
			fn_set_destroy(fonts);
		}
	}
	if (objects) fn_objects_destroy(objects);
	if (pat) fn_destroy(pat);
	return result_path;
}

static std::string platform_find_font(const std::string& name) {
	std::string fc_path = find_font_via_fontconfig(name);
	if (!fc_path.empty()) return fc_path;
	std::vector<std::string> roots = {"/usr/share/fonts", "/usr/local/share/fonts"};
	std::string home = Poco::Environment::get("HOME", "");
	if (!home.empty()) roots.push_back(home + "/.local/share/fonts");
	for (const std::string& root : roots) {
		std::error_code ec;
		if (!std::filesystem::exists(root, ec)) continue;
		for (auto it = std::filesystem::recursive_directory_iterator(root, std::filesystem::directory_options::skip_permission_denied, ec); !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
			if (!it->is_regular_file(ec)) continue;
			const auto& p = it->path();
			std::string s = p.string();
			if (has_font_extension(s) && Poco::icompare(p.stem().string(), name) == 0) return s;
		}
	}
	return "";
}
#elif defined(__APPLE__)
static std::string platform_find_font(const std::string& name) {
	std::string installed = apple_find_font(name);
	if (!installed.empty()) return installed;
	std::vector<std::string> roots = {"/Library/Fonts", "/System/Library/Fonts"};
	std::string home = Poco::Environment::get("HOME", "");
	if (!home.empty()) roots.insert(roots.begin(), home + "/Library/Fonts");
	for (const std::string& root : roots) {
		std::error_code ec;
		if (!std::filesystem::exists(root, ec)) continue;
		for (auto it = std::filesystem::recursive_directory_iterator(root, std::filesystem::directory_options::skip_permission_denied, ec); !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
			if (!it->is_regular_file(ec)) continue;
			const auto& p = it->path();
			std::string s = p.string();
			if (has_font_extension(s) && Poco::icompare(p.stem().string(), name) == 0) return s;
		}
	}
	return "";
}
#elif defined(__ANDROID__)
static std::string find_android_font_file(const std::string& file) {
	for (const char* dir : {"/system/fonts/", "/system/font/"}) if (File(dir + file).exists()) return dir + file;
	return "";
}
// Android only names a few families such as sans-serif in fonts.xml, along with aliases for them such as arial. Any other family is found by the usual name of its regular font's file, as in NotoSerif-Regular.ttf for Noto Serif.
static std::string platform_find_font(const std::string& name) {
	std::string file_name = Poco::remove(name, ' ');
	for (const char* suffix : {"-Regular.ttf", "-Regular.otf", "-Regular.ttc", ".ttf", ".otf", ".ttc"}) {
		std::string path = find_android_font_file(file_name + suffix);
		if (!path.empty()) return path;
	}
	try {
		Poco::XML::DOMParser parser;
		Poco::AutoPtr<Poco::XML::Document> doc = parser.parse("/system/etc/fonts.xml");
		std::string family_name = Poco::toLower(name);
		Poco::AutoPtr<Poco::XML::NodeList> aliases = doc->getElementsByTagName("alias");
		for (unsigned long i = 0; i < aliases->length(); i++) {
			auto* alias = static_cast<Poco::XML::Element*>(aliases->item(i));
			if (alias->getAttribute("name") != family_name || alias->hasAttribute("weight")) continue;
			family_name = alias->getAttribute("to");
			break;
		}
		Poco::AutoPtr<Poco::XML::NodeList> families = doc->getElementsByTagName("family");
		for (unsigned long i = 0; i < families->length(); i++) {
			auto* family = static_cast<Poco::XML::Element*>(families->item(i));
			if (family->getAttribute("name") != family_name) continue;
			Poco::AutoPtr<Poco::XML::NodeList> fonts = family->getElementsByTagName("font");
			for (unsigned long j = 0; j < fonts->length(); j++) {
				auto* font = static_cast<Poco::XML::Element*>(fonts->item(j));
				if (font->getAttribute("weight") != "400" || font->getAttribute("style") == "italic") continue;
				std::string path = find_android_font_file(Poco::trim(font->innerText()));
				if (!path.empty()) return path;
			}
		}
	} catch (Poco::Exception&) {} // The file is missing or can't be parsed.
	return "";
}
#else
static std::string platform_find_font(const std::string& name) {
	return "";
}
#endif

std::string get_font_path(const std::string& name) {
	if (name.empty()) return "";
	// If the name already ends in a known font extension (.ttf, .otf, .ttc), treat it as a path directly.
	if (has_font_extension(name)) return name;
	// See if name or name+".ttf" already exists as a relative or absolute path.
	if (File(name).exists() && !File(name).isDirectory()) return name;
	std::string with_ext = name + ".ttf";
	if (File(with_ext).exists()) return with_ext;
	// Search platform system font directories by filename first (preserves direct stem lookups like "arial").
	static const char* font_dirs[] = {
		#ifdef _WIN32
		"C:/Windows/Fonts/",
		#elif defined(__APPLE__)
		"/Library/Fonts/",
		"/System/Library/Fonts/",
		"/System/Library/Fonts/Supplemental/",
		#elif defined(__ANDROID__)
		"/system/fonts/",
		"/system/font/",
		#else // Linux and other Unix-likes
		"/usr/share/fonts/truetype/",
		"/usr/share/fonts/",
		"/usr/local/share/fonts/",
		#endif
		nullptr
	};
	static const char* exts[] = {".ttf", ".otf", ".ttc", nullptr};
	for (int i = 0; font_dirs[i]; i++) {
		for (int j = 0; exts[j]; j++) {
			std::string candidate = std::string(font_dirs[i]) + name + exts[j];
			if (File(candidate).exists()) return candidate;
		}
	}
	// Resolve by installed font family/display name via platform lookup (Windows Registry, Linux fontconfig, etc.).
	std::string resolved = platform_find_font(name);
	if (!resolved.empty()) return resolved;
	// Couldn't resolve — return name+".ttf" and let the caller handle the error.
	return with_ext;
}

// Anything below this point is function registrations.
// Usually this involves defining no-op versions of functions that are only available on certain platforms, though can sometimes include wrappers as well to get around char* and other things that we can't directly register.
#ifndef SDL_PLATFORM_LINUX
bool SDL_SetLinuxThreadPriority(int64_t threadID, int priority) { return false; }
bool SDL_SetLinuxThreadPriorityAndPolicy(int64_t threadID, int priority, int schedPolicy) { return false; }
#endif
#ifndef SDL_PLATFORM_ANDROID
int SDL_GetAndroidSDKVersion() { return -1; }
bool SDL_IsChromebook() { return false; }
bool SDL_IsDeXMode() { return false; }
void SDL_SendAndroidBackButton() {}
bool request_android_permission(const std::string& permission, asIScriptFunction* callback, const std::string& callback_data) {
	if (callback) callback->Release();
	return false;
}
bool show_android_toast(const std::string& message, int duration, int gravity, int x_offset, int y_offset) { return false; }
std::string get_directory_appdata() {
	return Path::configHome();
}
std::string get_directory_temp() {
	return Path::temp();
}
#else
struct android_permission_request_callback_data {
	asIScriptFunction* func;
	std::string callback_data;
	Event completed;
	bool was_granted;
	android_permission_request_callback_data(asIScriptFunction* func, const std::string& callback_data) : func(func), callback_data(callback_data), was_granted(false) {}
	void execute(std::string permission, bool granted) {
		was_granted = granted;
		if (!func) {
			completed.set();
			return;
		}
		asIScriptContext* ctx = g_script_engine->RequestContext();
		if (!ctx || ctx->Prepare(func) < 0) goto done;
		if (ctx->SetArgObject(0, &permission) < 0 || ctx->SetArgByte(1, granted) < 0 || ctx->SetArgObject(2, &callback_data) < 0) goto done;
		ctx->Execute();
		done:
		g_script_engine->ReturnContext(ctx);
		if (func) func->Release();
		completed.set();
	}
};
void android_permission_request_callback(void* raw_data, const char* permission, bool granted) {
	android_permission_request_callback_data* data = reinterpret_cast<android_permission_request_callback_data*>(raw_data);
	data->execute(permission, granted);
}
bool request_android_permission(const std::string& permission, asIScriptFunction* callback, const std::string& callback_data) {
	android_permission_request_callback_data* data = new android_permission_request_callback_data(callback, callback_data);
	bool result = SDL_RequestAndroidPermission(permission.c_str(), android_permission_request_callback, data);
	if (!callback) {
		data->completed.wait();
		result = data->was_granted;
		delete data;
	}
	return result;
}
bool show_android_toast(const std::string& message, int duration, int gravity, int x_offset, int y_offset) {
	return SDL_ShowAndroidToast(message.c_str(), duration, gravity, x_offset, y_offset);
}
std::string get_directory_appdata() {
	return SDL_GetAndroidInternalStoragePath();
}
std::string get_directory_temp() {
	return SDL_GetAndroidCachePath();
}
#endif
void RegisterXplatform(asIScriptEngine* engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_OS);
	engine->RegisterGlobalFunction("bool set_linux_thread_priority(int64 thread_id, int priority)", asFUNCTION(SDL_SetLinuxThreadPriority), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool set_linux_thread_priority_and_policy(int64 thread_id, int priority, int policy)", asFUNCTION(SDL_SetLinuxThreadPriorityAndPolicy), asCALL_CDECL);
	engine->RegisterGlobalFunction("void android_send_back_button()", asFUNCTION(SDL_SendAndroidBackButton), asCALL_CDECL);
	engine->RegisterFuncdef("void android_permission_request_callback(string permission, bool granted, string user_data)");
	engine->RegisterGlobalFunction("bool android_request_permission(const string&in permission, android_permission_request_callback@ callback = null, const string&in callback_data = \"\")", asFUNCTION(request_android_permission), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool android_show_toast(const string&in message, int duration, int gravity = -1, int x_offset = 0, int y_offset = 0)", asFUNCTION(show_android_toast), asCALL_CDECL);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->RegisterGlobalFunction("int get_ANDROID_SDK_VERSION() property", asFUNCTION(SDL_GetAndroidSDKVersion), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_system_is_chromebook() property", asFUNCTION(SDL_IsChromebook), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_system_is_DeX_mode() property", asFUNCTION(SDL_IsDeXMode), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_system_is_tablet() property", asFUNCTION(SDL_IsTablet), asCALL_CDECL);
	//engine->RegisterGlobalFunction("bool get_system_is_tv() property", asFUNCTION(SDL_IsTV), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string get_DIRECTORY_APPDATA() property"), asFUNCTION(get_directory_appdata), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string get_DIRECTORY_TEMP() property"), asFUNCTION(get_directory_temp), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_system_is_mobile() property", asFUNCTION(running_on_mobile), asCALL_CDECL);
}

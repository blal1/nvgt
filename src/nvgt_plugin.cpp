/* nvgt_plugin.cpp - code for loading and serializing plugins
 * These are usually loaded with a "#pragma plugin pluginname" in nvgt code, and consist of either a dll file with an nvgt_plugin entry point or a static library.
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

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#ifdef _WIN32
	#define NOMINMAX
	#define WIN32_LEAN_AND_MEAN
	#include <windows.h>
#else
	#include <dlfcn.h>
#endif
#include <Poco/BinaryReader.h>
#include <Poco/BinaryWriter.h>
#include <Poco/Format.h>
#include <Poco/UnicodeConverter.h>
#include <SDL3/SDL.h>
#include "datastreams.h"
#include "nvgt.h"
#include "nvgt_plugin.h"
#include "script_permissions.h"
#include "plugin_verification.h"
#include "embedding.h"
#include "sound_nodes.h"
#include "UI.h"
#include "xplatform.h"

// Helper functions that are shared with plugins.
void* nvgt_datastream_create(std::ios* stream, const std::string& encoding, int byteorder) { return new datastream(stream, encoding, byteorder); }
std::ios* nvgt_datastream_get_ios(void* stream) { return reinterpret_cast<datastream*>(stream)->get_iostr(); }
#if defined(NVGT_STUB) || defined(NVGT_MOBILE) || defined(NVGT_LIBRARY)
// We need a no-op wrapper for nvgt_bundle_shared_library which is only needed on script compilation and thus is not included in stubs, mobile platforms or the library.
void nvgt_bundle_shared_library(const std::string& libname) {}
#endif
#if defined(_WIN32) && defined(_DEBUG)
// Every module linked with the static debug CRT keeps its own list of heap blocks, so memory such as a std::string's buffer that a plugin allocates and NVGT frees, or the reverse, trips a debug heap assertion. Debug plugins find these with GetProcAddress and route their operator new and delete through NVGT's, see nvgt_plugin.h. Release builds don't need this, as the static CRT allocates from the process heap that every module shares.
extern "C" __declspec(dllexport) void* nvgt_debug_operator_new(size_t size, size_t alignment) { return alignment ? ::operator new(size, std::align_val_t(alignment)) : ::operator new(size); }
extern "C" __declspec(dllexport) void nvgt_debug_operator_delete(void* ptr, size_t alignment) { if (alignment) ::operator delete(ptr, std::align_val_t(alignment)); else ::operator delete(ptr); }
#endif
typedef struct {
	nvgt_plugin_entry* e;
	nvgt_plugin_version_func* v;
} static_plugin_vtable;
std::unordered_map<std::string, SDL_SharedObject*> g_loaded_plugins; // Contains handles to sdl objects.
std::unordered_map<std::string, static_plugin_vtable>* g_static_plugins = NULL; // Contains pointers to static plugin entry points. This doesn't contain entry points for plugins loaded from a dll, rather those that have been linked statically into the executable produced by a custom build of nvgt. This is a pointer because the map is initialized the first time register_static_plugin is called so that we are not trusting in global initialization order.
std::vector<nvgt_plugin_shutdown_callback*> g_plugin_shutdown_callbacks; // Called in reverse registration order by notify_nvgt_plugins_shutdown.

void nvgt_register_shutdown_notification(nvgt_plugin_shutdown_callback* callback) {
	if (!callback || std::find(g_plugin_shutdown_callbacks.begin(), g_plugin_shutdown_callbacks.end(), callback) != g_plugin_shutdown_callbacks.end()) return;
	g_plugin_shutdown_callbacks.push_back(callback);
}
static std::unordered_map<int, nvgt_raycast_provider_getter*> g_raycast_provider_types; // Keyed by script type id without handle flags.
void nvgt_register_raycast_provider_type(int type_id, nvgt_raycast_provider_getter* getter) {
	type_id &= ~(asTYPEID_OBJHANDLE | asTYPEID_HANDLETOCONST);
	if (getter) g_raycast_provider_types[type_id] = getter;
	else g_raycast_provider_types.erase(type_id);
}
nvgt_raycast_provider* nvgt_get_raycast_provider(void* object, int type_id) { // object is the object itself, as returned by CScriptHandle::GetRef, any handle flags in type_id are ignored.
	if (!object) return nullptr;
	auto it = g_raycast_provider_types.find(type_id & ~(asTYPEID_OBJHANDLE | asTYPEID_HANDLETOCONST));
	return it == g_raycast_provider_types.end() ? nullptr : it->second(object);
}
int nvgt_register_audio_panner(nvgt_spatializer_component_factory* factory, bool default_enabled) { return factory ? register_audio_panner(factory, default_enabled) : -1; }
int nvgt_register_audio_attenuator(nvgt_spatializer_component_factory* factory, bool default_enabled, nvgt_audio_attenuation_function* attenuation) { return factory ? register_audio_attenuator(factory, default_enabled, attenuation) : -1; }
float nvgt_get_audio_attenuation(int attenuator_id, const audio_spatialization_parameters* params, float distance) { return params ? get_audio_attenuation(attenuator_id, *params, distance) : 1.0f; }
spatializer_component_node* nvgt_audio_spatializer_component_create(audio_plugin_spatializer_component_interface* impl, audio_spatializer* spatializer, audio_engine* engine, unsigned int input_channels, unsigned int output_channels) { return create_plugin_spatializer_component(impl, spatializer, engine, input_channels, output_channels); }
audio_engine* nvgt_get_default_audio_engine() { return init_sound() ? g_audio_engine : nullptr; }
reverb3d* nvgt_reverb3d_create_with_handler(reverb3d_attachment_handler* handler, audio_node* reverb, mixer* destination, audio_engine* engine) { return reverb3d::create_with_handler(handler, reverb, destination, engine ? engine : nvgt_get_default_audio_engine()); }
void notify_nvgt_plugins_shutdown() {
	while (!g_plugin_shutdown_callbacks.empty()) {
		nvgt_plugin_shutdown_callback* callback = g_plugin_shutdown_callbacks.back();
		g_plugin_shutdown_callbacks.pop_back();
		callback();
	}
}

bool load_nvgt_plugin(const std::string& name, std::string* errmsg, void* user) {
	nvgt_plugin_entry* entry = NULL;
	nvgt_plugin_version_func* version = NULL;
	SDL_SharedObject* obj = NULL;
	if (g_loaded_plugins.contains(name)) return true; // plugin already loaded
	if (g_static_plugins && g_static_plugins->contains(name)) {
		entry = (*g_static_plugins)[name].e;
		version = (*g_static_plugins)[name].v;
	}
	else {
		std::string dllname = name;
		#ifdef _WIN32
		dllname += ".dll";
		#elif defined(__APPLE__)
		dllname += ".dylib";
		#else
		dllname += ".so";
		#endif
		std::string load_error;
		bool verified = false;
		#ifdef NVGT_STUB
		for (const std::string& file_name : {dllname, "lib" + dllname}) {
			if (!is_plugin_library_verified(file_name)) continue;
			verified = true;
			obj = load_verified_plugin_library(file_name, load_error);
			break;
		}
		#endif
		#ifdef NVGT_LIBRARY
		for (const std::string& file_name : {dllname, "lib" + dllname}) {
			if ((obj = library_load_plugin(file_name))) break;
		}
		#endif
		if (!obj && !verified) {
			obj = SDL_LoadObject(dllname.c_str());
			if (!obj) load_error = SDL_GetError();
		}
		if (!obj && !verified) {
			obj = SDL_LoadObject(Poco::format("lib%s", dllname).c_str());
			#ifndef _WIN32
			if (!obj) load_error += std::string("; ") + SDL_GetError(); // The usual name there, so this tells if a library that the plugin needs is missing.
			#endif
		}
		if (!obj) {
			if (errmsg) *errmsg = Poco::format("Failed to load plugin %s: %s", name, load_error);
			return false;
		}
		entry = (nvgt_plugin_entry*)SDL_LoadFunction(obj, "nvgt_plugin");
		version = (nvgt_plugin_version_func*)SDL_LoadFunction(obj, "nvgt_plugin_version");
	}
	if (!version) {
		if (errmsg) *(errmsg) = Poco::format("Failed to determine API version used for plugin %s, the plugin is old or defective.", name);
		if (obj) SDL_UnloadObject(obj);
		return false;
	}
	else if (version() != NVGT_PLUGIN_API_VERSION) {
		if (errmsg) (*errmsg) = Poco::format("Failed API version check for plugin %s, plugin was compiled with API version %d while NVGT is using version %d. A compatible version of the plugin must be used.", name, version(), NVGT_PLUGIN_API_VERSION);
		if (obj) SDL_UnloadObject(obj);
		return false;
	}
	nvgt_plugin_shared* shared = (nvgt_plugin_shared*)malloc(sizeof(nvgt_plugin_shared));
	prepare_plugin_shared(shared, g_script_engine, user);
	script_permissions_plugin_begin();
	const uint32_t previous_mask = g_script_engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_UNCLASSIFIED | UNCLASSIFIED_PLUGIN_MASK); // Nobody knows what a plugin does that doesn't choose a subsystem, so a sandboxed module must not get it.
	bool success = entry && entry(shared);
	g_script_engine->SetDefaultAccessMask(previous_mask); // The plugin may have changed it for itself only.
	script_permissions_plugin_end(name);
	if (!success) {
		free(shared);
		if (obj) SDL_UnloadObject(obj);
		return false;
	}
	if (obj) {
		g_loaded_plugins[name] = obj;
		nvgt_bundle_shared_library(name);
	}
	else g_loaded_plugins[name] = NULL;
	free(shared);
	return true;
}

bool register_static_plugin(const std::string& name, nvgt_plugin_entry* e, nvgt_plugin_version_func* v) {
	if (!g_static_plugins) g_static_plugins = new std::unordered_map<std::string, static_plugin_vtable>;
	g_static_plugins->insert(std::make_pair(name, static_plugin_vtable {e, v}));
	return true;
}
std::string get_nvgt_plugin_path(const std::string& name) {
	auto it = g_loaded_plugins.find(name);
	if (it == g_loaded_plugins.end() || !it->second) return "";
	std::string path;
	#ifdef _WIN32
	std::wstring path_u(32768, 0);
	path_u.resize(GetModuleFileNameW(reinterpret_cast<HMODULE>(it->second), path_u.data(), DWORD(path_u.size())));
	Poco::UnicodeConverter::convert(path_u, path);
	#else
	Dl_info info;
	if (dladdr(reinterpret_cast<void*>(SDL_LoadFunction(it->second, "nvgt_plugin")), &info) && info.dli_fname) path = info.dli_fname;
	#endif
	return path;
}
bool is_static_nvgt_plugin(const std::string& name) { return g_static_plugins && g_static_plugins->contains(name); }
void list_loaded_nvgt_plugins(std::vector<std::string>& output) {
	for (auto kv : g_loaded_plugins) output.push_back(kv.first);
}

bool read_serialized_nvgt_plugins(Poco::BinaryReader& br, std::vector<std::string>& names) {
	uint16_t count;
	br >> count;
	for (int i = 0; i < count; i++) {
		std::string name;
		br >> name;
		names.push_back(name);
	}
	return br.good();
}

void serialize_nvgt_plugins(Poco::BinaryWriter& bw) {
	uint16_t count = g_loaded_plugins.size();
	bw << count;
	for (const auto& i : g_loaded_plugins)
		bw << i.first;
}

void unload_nvgt_plugins() {
	notify_nvgt_plugins_shutdown();
	for (const auto& i : g_loaded_plugins) {
		if (i.second) SDL_UnloadObject(i.second);
	}
	g_loaded_plugins.clear();
}

/* android.cpp - module containing functions only applicable to the Android platform, usually wrapping java counterparts via JNI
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

#ifdef __ANDROID__
#include "android.h"
#include "last_error.h"
#include "UI.h"
#include <jni.h>
#include <time.h>
#include <algorithm>
#include <list>
#include <mutex>
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/Format.h>
#include <SDL3/SDL.h>
#include <stdexcept>
#include <memory>

static jclass g_tts_class = nullptr;
static jclass g_dialog_utils_class = nullptr;
static jmethodID g_mid_is_screen_reader_active = nullptr;
static jmethodID g_mid_screen_reader_detect = nullptr;
static jmethodID g_mid_screen_reader_speak = nullptr;
static jmethodID g_mid_screen_reader_silence = nullptr;
static jmethodID g_mid_tts_get_engine_packages = nullptr;
static jmethodID g_mid_get_exception_info = nullptr;

// Java must not be called while an exception is pending, that would end the program. Use this where a failure needs no details.
static bool clear_jni_exception(JNIEnv* env) {
	if (!env->ExceptionCheck()) return false;
	env->ExceptionDescribe(); // Writes it to the log of the system.
	env->ExceptionClear();
	return true;
}

// The UTF-8 functions of JNI use a variant of UTF-8, and rely on the text being valid.
static jstring to_jstring(JNIEnv* env, const std::string& text) {
	std::vector<jchar> result;
	result.reserve(text.size());
	const char* pos = text.c_str();
	size_t remaining = text.size();
	while (remaining > 0) {
		const Uint32 c = SDL_StepUTF8(&pos, &remaining);
		if (c == 0) break;
		if (c < 0x10000) result.push_back(jchar(c));
		else {
			result.push_back(jchar(0xd800 + ((c - 0x10000) >> 10)));
			result.push_back(jchar(0xdc00 + ((c - 0x10000) & 0x3ff)));
		}
	}
	static const jchar empty = 0;
	return env->NewString(result.empty() ? &empty : result.data(), jsize(result.size()));
}
static std::string from_jstring(JNIEnv* env, jstring text) {
	if (!text) return "";
	const jsize length = env->GetStringLength(text);
	const jchar* chars = env->GetStringChars(text, nullptr);
	if (!chars) {
		clear_jni_exception(env);
		return "";
	}
	std::string result;
	result.reserve(length);
	for (jsize i = 0; i < length; i++) {
		Uint32 c = chars[i];
		if (c >= 0xd800 && c < 0xdc00 && i + 1 < length && chars[i + 1] >= 0xdc00 && chars[i + 1] < 0xe000) c = 0x10000 + ((c - 0xd800) << 10) + (chars[++i] - 0xdc00);
		char buffer[4];
		result.append(buffer, SDL_UCS4ToUTF8(c, buffer) - buffer);
	}
	env->ReleaseStringChars(text, chars);
	return result;
}

static jclass find_class(JNIEnv* env, const char* name) {
	LocalRef<jclass> result(env, env->FindClass(name));
	if (result) return (jclass)env->NewGlobalRef(result);
	env->ExceptionClear();
	// In a thread that Java didn't start, such as those of scripts, only the classes of the system are found. The class loader of the activity knows ours.
	LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
	if (!activity) return nullptr;
	LocalRef<jclass> activity_class(env, env->GetObjectClass(activity)), class_class(env, env->FindClass("java/lang/Class")), loader_class(env, env->FindClass("java/lang/ClassLoader"));
	LocalRef<jobject> loader(env, env->CallObjectMethod(activity_class, env->GetMethodID(class_class, "getClassLoader", "()Ljava/lang/ClassLoader;")));
	if (clear_jni_exception(env) || !loader) return nullptr;
	std::string dotted(name);
	std::replace(dotted.begin(), dotted.end(), '/', '.');
	LocalRef<jstring> jname(env, to_jstring(env, dotted));
	LocalRef<jclass> loaded(env, (jclass)env->CallObjectMethod(loader, env->GetMethodID(loader_class, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"), jname.get()));
	return clear_jni_exception(env) || !loaded ? nullptr : (jclass)env->NewGlobalRef(loaded);
}

void android_setup_jni() {
	static std::mutex mutex;
	std::lock_guard<std::mutex> lock(mutex);
	if (g_mid_get_exception_info) return;
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env) throw Poco::Exception("cannot retrieve JNI environment");
	if (!g_tts_class) g_tts_class = find_class(env, "com/samtupy/nvgt/TTS");
	if (!g_tts_class) throw Poco::Exception("cannot find TTS class");
	if (!g_dialog_utils_class) g_dialog_utils_class = find_class(env, "com/samtupy/nvgt/DialogUtils");
	if (!g_dialog_utils_class) throw Poco::Exception("cannot find DialogUtils class");
	g_mid_is_screen_reader_active = env->GetStaticMethodID(g_tts_class, "isScreenReaderActive", "()Z");
	g_mid_screen_reader_detect = env->GetStaticMethodID(g_tts_class, "screenReaderDetect", "()Ljava/lang/String;");
	g_mid_screen_reader_speak = env->GetStaticMethodID(g_tts_class, "screenReaderSpeak", "(Ljava/lang/String;Z)Z");
	g_mid_screen_reader_silence = env->GetStaticMethodID(g_tts_class, "screenReaderSilence", "()Z");
	g_mid_tts_get_engine_packages = env->GetStaticMethodID(g_tts_class, "getEnginePackages", "()Ljava/util/List;");
	g_mid_get_exception_info = env->GetStaticMethodID(g_dialog_utils_class, "getExceptionInfo", "(Ljava/lang/Throwable;)Ljava/lang/String;");
}

std::string get_java_exception_details(JNIEnv* env, jthrowable ex) {
	if (!g_mid_get_exception_info) {
		try {
			android_setup_jni();
		} catch(...) {
			return "CRITICAL: Unable to setup JNI to print exception.";
		}
	}
	LocalRef<jstring> details(env, (jstring)env->CallStaticObjectMethod(g_dialog_utils_class, g_mid_get_exception_info, ex));
	if (clear_jni_exception(env) || !details) return "Unknown Java Exception (null details)";
	return from_jstring(env, details);
}

void check_jni_exception(JNIEnv* env, const std::string& context) {
	if (env->ExceptionCheck()) {
		LocalRef<jthrowable> ex(env, env->ExceptionOccurred());
		env->ExceptionClear();
		std::string details = get_java_exception_details(env, ex.get());
		throw JNIException(Poco::format("JNI exception:\nContext: %s\nException details: %s", context, details));
	}
}

bool android_is_screen_reader_active() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	const bool result = env->CallStaticBooleanMethod(g_tts_class, g_mid_is_screen_reader_active);
	return !clear_jni_exception(env) && result;
}

std::string android_screen_reader_detect() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	LocalRef<jstring> reader(env, (jstring)env->CallStaticObjectMethod(g_tts_class, g_mid_screen_reader_detect));
	return clear_jni_exception(env) ? "" : from_jstring(env, reader);
}

bool android_screen_reader_speak(const std::string& text, bool interrupt) {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	LocalRef<jstring> jtext(env, to_jstring(env, text));
	const bool result = env->CallStaticBooleanMethod(g_tts_class, g_mid_screen_reader_speak, jtext.get(), interrupt ? JNI_TRUE : JNI_FALSE);
	return !clear_jni_exception(env) && result;
}

bool android_screen_reader_silence() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	const bool result = env->CallStaticBooleanMethod(g_tts_class, g_mid_screen_reader_silence);
	return !clear_jni_exception(env) && result;
}

std::string android_button_name(const std::string& name) {
	try {
		android_setup_jni();
		JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
		jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, "getButtonName", "(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
		check_jni_exception(env, "GetStaticMethodID getButtonName");
		LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
		LocalRef<jstring> jname(env, to_jstring(env, name));
		LocalRef<jstring> jresult(env, static_cast<jstring>(env->CallStaticObjectMethod(g_dialog_utils_class, mid, activity.get(), jname.get())));
		check_jni_exception(env, "CallStaticObjectMethod getButtonName");
		return from_jstring(env, jresult.get());
	} catch (std::exception&) {
		return "";
	}
}

// Shows a dialog of DialogUtils, all of which take an activity and strings, and waits for its result. Returns false if there is none.
static bool show_dialog(const char* method, const std::vector<std::string>& strings, std::string& result) {
	try {
		android_setup_jni();
		JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
		std::string signature = "(Landroid/app/Activity;";
		for (size_t i = 0; i < strings.size(); i++) signature += "Ljava/lang/String;";
		jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, method, (signature + ")Ljava/lang/String;").c_str());
		check_jni_exception(env, std::string("GetStaticMethodID ") + method);
		LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
		std::list<LocalRef<jstring>> texts;
		std::vector<jvalue> args(strings.size() + 1);
		args[0].l = activity;
		for (size_t i = 0; i < strings.size(); i++) args[i + 1].l = texts.emplace_back(env, to_jstring(env, strings[i]));
		LocalRef<jstring> jresult(env, (jstring)env->CallStaticObjectMethodA(g_dialog_utils_class, mid, args.data()));
		check_jni_exception(env, std::string("CallStaticObjectMethod ") + method);
		result = from_jstring(env, jresult);
		if (!jresult) set_last_error(LAST_ERROR_CANCELED, "the user canceled the dialog");
		return jresult;
	} catch (Poco::Exception& e) {
		set_last_error(LAST_ERROR_UNKNOWN, "the dialog: " + e.displayText());
	} catch (std::exception& e) {
		set_last_error(LAST_ERROR_UNKNOWN, std::string("the dialog: ") + e.what());
	}
	return false;
}

std::string android_input_box(const std::string& title, const std::string& text, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button) {
	std::string result;
	return show_dialog("inputBox", {title, text, default_value, ok_button, cancel_button}, result) ? result : "";
}

bool android_info_box(const std::string& title, const std::string& text, const std::string& value, const std::string& close_button) {
	std::string result;
	return show_dialog("infoBox", {title, text, value, close_button}, result);
}

bool android_is_window_active() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();

	jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, "isWindowActive", "(Landroid/app/Activity;)Z");
	if (!mid) {
		check_jni_exception(env, "GetStaticMethodID isWindowActive");
		return false;
	}

	LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
	bool result = env->CallStaticBooleanMethod(g_dialog_utils_class, mid, activity.get());
	check_jni_exception(env, "CallStaticBooleanMethod isWindowActive");
	
	return result;
}

std::string android_get_device_id() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env) return "";
	LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
	if (!activity.get()) return "";
	LocalRef<jclass> context_class(env, env->GetObjectClass(activity.get()));
	LocalRef<jclass> settings_class(env, env->FindClass("android/provider/Settings$Secure"));
	check_jni_exception(env, "FindClass Settings.Secure");
	jmethodID get_resolver = env->GetMethodID(context_class.get(), "getContentResolver", "()Landroid/content/ContentResolver;");
	check_jni_exception(env, "GetMethodID getContentResolver");
	jmethodID get_string = env->GetStaticMethodID(settings_class.get(), "getString", "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
	check_jni_exception(env, "GetStaticMethodID Settings.Secure.getString");
	LocalRef<jobject> resolver(env, env->CallObjectMethod(activity.get(), get_resolver));
	check_jni_exception(env, "CallObjectMethod getContentResolver");
	LocalRef<jstring> name(env, to_jstring(env, "android_id"));
	LocalRef<jstring> id(env, (jstring)env->CallStaticObjectMethod(settings_class.get(), get_string, resolver.get(), name.get()));
	check_jni_exception(env, "CallStaticObjectMethod Settings.Secure.getString");
	return from_jstring(env, id.get());
}

std::vector<std::string> android_get_tts_engine_packages() {
	try {
		android_setup_jni();
	} catch (...) {
		return {};
	}
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !g_mid_tts_get_engine_packages) return {};
	jobject jpackageList = env->CallStaticObjectMethod(g_tts_class, g_mid_tts_get_engine_packages);
	if (env->ExceptionCheck()) {
		env->ExceptionClear();
		return {};
	}
	if (!jpackageList) return {};
	jclass listClass = env->FindClass("java/util/List");
	if (!listClass) {
		env->DeleteLocalRef(jpackageList);
		return {};
	}
	jmethodID midSize = env->GetMethodID(listClass, "size", "()I");
	jmethodID midGet = env->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
	if (!midSize || !midGet) {
		env->DeleteLocalRef(listClass);
		env->DeleteLocalRef(jpackageList);
		return {};
	}
	jint size = env->CallIntMethod(jpackageList, midSize);
	std::vector<std::string> result;
	for (int i = 0; i < size; i++) {
		jstring jpackage = (jstring)env->CallObjectMethod(jpackageList, midGet, i);
		if (jpackage) {
			result.push_back(from_jstring(env, jpackage));
			env->DeleteLocalRef(jpackage);
		}
	}
	env->DeleteLocalRef(listClass);
	env->DeleteLocalRef(jpackageList);
	return result;
}

std::string platform_get_font() {
	for (const char* dir : {"/system/fonts/", "/system/font/"})
		for (const char* name : {"Roboto-Regular.ttf", "NotoSans-Regular.ttf", "DroidSans.ttf"}) if (Poco::File(std::string(dir) + name).exists()) return std::string(dir) + name;
	return "";
}
void register_native_tts() {
	std::vector<std::string> android_engines = android_get_tts_engine_packages();
	for (const auto& engine_pkg : android_engines) tts_engine_register(engine_pkg, [engine_pkg]() -> std::shared_ptr<tts_engine> { return std::make_shared<android_tts_engine>(engine_pkg); });
}

android_tts_engine::android_tts_engine(const std::string& enginePkg) : tts_engine_impl(enginePkg.empty()? "Android" : enginePkg), engine_package(enginePkg) {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	TTSClass = g_tts_class;
	constructor = env->GetMethodID(TTSClass, "<init>", "(Ljava/lang/String;)V");
	if (clear_jni_exception(env) || !constructor) throw std::runtime_error("Cannot find NVGT TTS constructor!");
	LocalRef<jstring> jengine(env, engine_package.empty() ? nullptr : to_jstring(env, engine_package));
	LocalRef<jobject> object(env, env->NewObject(TTSClass, constructor, jengine.get()));
	if (clear_jni_exception(env) || !object) throw std::runtime_error("Can't instantiate TTS object!");
	midIsActive = env->GetMethodID(TTSClass, "isActive", "()Z");
	midIsSpeaking = env->GetMethodID(TTSClass, "isSpeaking", "()Z");
	midSpeak = env->GetMethodID(TTSClass, "speak", "(Ljava/lang/String;Z)Z");
	midSilence = env->GetMethodID(TTSClass, "silence", "()Z");
	midGetVoice = env->GetMethodID(TTSClass, "getVoice", "()Ljava/lang/String;");
	midSetRate = env->GetMethodID(TTSClass, "setRate", "(F)Z");
	midSetPitch = env->GetMethodID(TTSClass, "setPitch", "(F)Z");
	midSetPan = env->GetMethodID(TTSClass, "setPan", "(F)V");
	midSetVolume = env->GetMethodID(TTSClass, "setVolume", "(F)V");
	midGetVoices = env->GetMethodID(TTSClass, "getVoices", "()Ljava/util/List;");
	midSetVoice = env->GetMethodID(TTSClass, "setVoice", "(Ljava/lang/String;)Z");
	midGetMaxSpeechInputLength = env->GetMethodID(TTSClass, "getMaxSpeechInputLength", "()I");
	midGetRate = env->GetMethodID(TTSClass, "getRate", "()F");
	midGetPitch = env->GetMethodID(TTSClass, "getPitch", "()F");
	midGetPan = env->GetMethodID(TTSClass, "getPan", "()F");
	midGetVolume = env->GetMethodID(TTSClass, "getVolume", "()F");
	midSpeakPcm = env->GetMethodID(TTSClass, "speakPcm", "(Ljava/lang/String;)[B");
	midGetPcmSampleRate = env->GetMethodID(TTSClass, "getPcmSampleRate", "()I");
	midGetPcmAudioFormat = env->GetMethodID(TTSClass, "getPcmAudioFormat", "()I");
	midGetPcmChannelCount = env->GetMethodID(TTSClass, "getPcmChannelCount", "()I");
	midGetVoiceCount = env->GetMethodID(TTSClass, "getVoiceCount", "()I");
	midGetVoiceName = env->GetMethodID(TTSClass, "getVoiceName", "(I)Ljava/lang/String;");
	midGetVoiceLanguage = env->GetMethodID(TTSClass, "getVoiceLanguage", "(I)Ljava/lang/String;");
	midSetVoiceByIndex = env->GetMethodID(TTSClass, "setVoiceByIndex", "(I)Z");
	midGetCurrentVoiceIndex = env->GetMethodID(TTSClass, "getCurrentVoiceIndex", "()I");
	if (clear_jni_exception(env) || !midIsActive || !midIsSpeaking || !midSpeak || !midSilence || !midGetVoice || !midSetRate || !midSetPitch || !midSetPan || !midSetVolume || !midGetVoices || !midSetVoice || !midGetMaxSpeechInputLength || !midGetPitch || !midGetPan || !midGetRate || !midGetVolume || !midSpeakPcm || !midGetPcmSampleRate || !midGetPcmAudioFormat || !midGetPcmChannelCount || !midGetVoiceCount || !midGetVoiceName || !midGetVoiceLanguage || !midSetVoiceByIndex || !midGetCurrentVoiceIndex) throw std::runtime_error("One or more methods on the TTS class could not be retrieved from JNI!");
	if (!env->CallBooleanMethod(object, midIsActive)) throw std::runtime_error("TTS engine could not be initialized!");
	TTSObj = env->NewGlobalRef(object); // The voice may be used and destroyed by other threads than this one.
}

android_tts_engine::~android_tts_engine() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (env && TTSObj) env->DeleteGlobalRef(TTSObj);
}

bool android_tts_engine::is_available() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	return env && TTSObj && env->CallBooleanMethod(TTSObj, midIsActive);
}
tts_pcm_generation_state android_tts_engine::get_pcm_generation_state() { return PCM_SUPPORTED; }

bool android_tts_engine::speak(const std::string &text, bool interrupt, bool blocking) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj || text.empty()) return false;
	LocalRef<jstring> jtext(env, to_jstring(env, text));
	bool result = env->CallBooleanMethod(TTSObj, midSpeak, jtext.get(), interrupt ? JNI_TRUE : JNI_FALSE);
	if (clear_jni_exception(env)) return false;
	if (blocking) while (is_speaking()) wait(10);
	return result;
}

bool android_tts_engine::is_speaking() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return false;
	return env->CallBooleanMethod(TTSObj, midIsSpeaking) == JNI_TRUE;
}

bool android_tts_engine::stop() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return false;
	return env->CallBooleanMethod(TTSObj, midSilence);
}

float android_tts_engine::get_rate() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return 1;
	return env->CallFloatMethod(TTSObj, midGetRate);
}

float android_tts_engine::get_pitch() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return 1;
	return env->CallFloatMethod(TTSObj, midGetPitch);
}

float android_tts_engine::get_volume() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return 0;
	return env->CallFloatMethod(TTSObj, midGetVolume);
}

void android_tts_engine::set_rate(float rate) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (env && TTSObj) env->CallBooleanMethod(TTSObj, midSetRate, rate);
}

void android_tts_engine::set_pitch(float pitch) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (env && TTSObj) env->CallBooleanMethod(TTSObj, midSetPitch, pitch);
}

void android_tts_engine::set_volume(float volume) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (env && TTSObj) env->CallVoidMethod(TTSObj, midSetVolume, volume);
}

bool android_tts_engine::get_rate_range(float& minimum, float& midpoint, float& maximum) { minimum = 0.25; midpoint = 1; maximum = 4; return true; }
bool android_tts_engine::get_pitch_range(float& minimum, float& midpoint, float& maximum) { minimum = 0.25; midpoint = 1; maximum = 4; return true; }
bool android_tts_engine::get_volume_range(float& minimum, float& midpoint, float& maximum) { minimum = 0; midpoint = 0.5; maximum = 1; return true; }

int android_tts_engine::get_voice_count() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return 0;
	return env->CallIntMethod(TTSObj, midGetVoiceCount);
}

std::string android_tts_engine::get_voice_name(int index) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return "";
	LocalRef<jstring> result(env, (jstring)env->CallObjectMethod(TTSObj, midGetVoiceName, index));
	return clear_jni_exception(env) ? "" : from_jstring(env, result);
}

std::string android_tts_engine::get_voice_language(int index) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return "";
	LocalRef<jstring> result(env, (jstring)env->CallObjectMethod(TTSObj, midGetVoiceLanguage, index));
	return clear_jni_exception(env) ? "" : from_jstring(env, result);
}

bool android_tts_engine::set_voice(int voice) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return false;
	bool result = env->CallBooleanMethod(TTSObj, midSetVoiceByIndex, voice);
	return !clear_jni_exception(env) && result;
}

int android_tts_engine::get_current_voice() {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj) return -1;
	return env->CallIntMethod(TTSObj, midGetCurrentVoiceIndex);
}

tts_audio_data* android_tts_engine::speak_to_pcm(const std::string &text) {
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env || !TTSObj || text.empty()) return nullptr;

	LocalRef<jstring> jtext(env, to_jstring(env, text));
	jbyteArray jpcmData = (jbyteArray)env->CallObjectMethod(TTSObj, midSpeakPcm, jtext.get());
	if (clear_jni_exception(env) || !jpcmData) return nullptr;

	// Get audio format information
	int pcmSampleRate = env->CallIntMethod(TTSObj, midGetPcmSampleRate);
	int pcmAudioFormat = env->CallIntMethod(TTSObj, midGetPcmAudioFormat);
	int pcmChannelCount = env->CallIntMethod(TTSObj, midGetPcmChannelCount);

	// Get PCM data
	jsize dataSize = env->GetArrayLength(jpcmData);
	jbyte* pcmBytes = env->GetByteArrayElements(jpcmData, NULL);

	if (!pcmBytes || dataSize <= 0) {
		if (pcmBytes) env->ReleaseByteArrayElements(jpcmData, pcmBytes, JNI_ABORT);
		env->DeleteLocalRef(jpcmData);
		return nullptr;
	}

	// Convert Android AudioFormat to bitsize
	// AudioFormat.ENCODING_PCM_8BIT = 3, AudioFormat.ENCODING_PCM_16BIT = 2, AudioFormat.ENCODING_PCM_FLOAT = 4
	unsigned int bitsize;
	switch (pcmAudioFormat) {
		case 3: bitsize = 8; break;
		case 2: bitsize = 16; break;
		case 4: bitsize = 32; break;
		default: bitsize = 16; break;
	}

	// Create audio data with context as global reference to JNI array
	jobject globalRef = env->NewGlobalRef(jpcmData);
	env->DeleteLocalRef(jpcmData);

	return new tts_audio_data(this, pcmBytes, dataSize, pcmSampleRate, pcmChannelCount, bitsize, globalRef);
}

void android_tts_engine::free_pcm(tts_audio_data* data) {
	if (!data || !data->context) return;
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	env->ReleaseByteArrayElements((jbyteArray)data->context, (jbyte*)data->data, 0);
	data->data = nullptr;
	env->DeleteGlobalRef((jbyteArray)data->context);
	data->context = nullptr;
	tts_engine_impl::free_pcm(data);
}

bool screen_reader_load() { return true; }
void screen_reader_unload() {}
std::string screen_reader_detect() { return android_screen_reader_detect(); }
bool screen_reader_has_speech() { return android_is_screen_reader_active(); }
bool screen_reader_has_braille() { return false; }
bool screen_reader_is_speaking() { return false; }
bool screen_reader_output(const std::string& text, bool interrupt) { return android_screen_reader_speak(text, interrupt); }
bool screen_reader_speak(const std::string& text, bool interrupt) { return android_screen_reader_speak(text, interrupt); }
bool screen_reader_braille(const std::string& text) { return false; }
bool screen_reader_silence() { return android_screen_reader_silence(); }

uint64_t system_running_milliseconds() {
	struct timespec ts;
	if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) return 0;
	return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

#endif // __ANDROID__

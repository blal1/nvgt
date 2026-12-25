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
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/Format.h>
#include <SDL3/SDL.h>
#include <stdexcept>
#include <memory>

// Define global error variable so linker can find it

static jclass g_tts_class = nullptr;
static jclass g_dialog_utils_class = nullptr;
static jmethodID g_mid_is_screen_reader_active = nullptr;
static jmethodID g_mid_screen_reader_detect = nullptr;
static jmethodID g_mid_screen_reader_speak = nullptr;
static jmethodID g_mid_screen_reader_silence = nullptr;
static jmethodID g_mid_tts_get_engine_packages = nullptr;
static jmethodID g_mid_get_exception_info = nullptr;

void android_setup_jni() {
	if (g_tts_class && g_dialog_utils_class) return;
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	if (!env) throw Poco::Exception("cannot retrieve JNI environment");
	
	g_tts_class = env->FindClass("com/samtupy/nvgt/TTS");
	if (!g_tts_class) throw Poco::Exception("cannot find TTS class");
	g_tts_class = (jclass)env->NewGlobalRef(g_tts_class);
	
	g_dialog_utils_class = env->FindClass("com/samtupy/nvgt/DialogUtils");
	if (!g_dialog_utils_class) throw Poco::Exception("cannot find DialogUtils class");
	g_dialog_utils_class = (jclass)env->NewGlobalRef(g_dialog_utils_class);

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
	jstring jdetails = (jstring)env->CallStaticObjectMethod(g_dialog_utils_class, g_mid_get_exception_info, ex);
	if (!jdetails) return "Unknown Java Exception (null details)";
	
	const char* utf = env->GetStringUTFChars(jdetails, nullptr);
	if (!utf) return "Unknown Java Exception (utf error)";
	std::string details(utf);
	env->ReleaseStringUTFChars(jdetails, utf);
	return details;
}

void check_jni_exception(JNIEnv* env, const std::string& context) {
	if (env->ExceptionCheck()) {
		LocalRef<jthrowable> ex(env, env->ExceptionOccurred());
		env->ExceptionClear();
		std::string details = get_java_exception_details(env, ex.get());
		throw JNIException(Poco::format("JNI exception:\nContext: %s\nException details: %s", context, details));
	}
}

// Utility function to convert jstring to std::string
// Removes duplicated code across many functions
inline std::string from_jstring(JNIEnv* env, jstring jstr) {
	if (!jstr) return "";
	const char* utf = env->GetStringUTFChars(jstr, nullptr);
	if (!utf) {
		// If we can't get chars, clear exception if any and return empty
		if (env->ExceptionCheck()) env->ExceptionClear();
		return "";
	}
	std::string result(utf);
	env->ReleaseStringUTFChars(jstr, utf);
	return result;
}

bool android_is_screen_reader_active() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	return env->CallStaticBooleanMethod(g_tts_class, g_mid_is_screen_reader_active);
}

std::string android_screen_reader_detect() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	jstring jreader = (jstring)env->CallStaticObjectMethod(g_tts_class, g_mid_screen_reader_detect);
	std::string result = from_jstring(env, jreader);
	if (jreader) env->DeleteLocalRef(jreader);
	return result;
}

bool android_screen_reader_speak(const std::string& text, bool interrupt) {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	jstring jtext = env->NewStringUTF(text.c_str());
	bool result = env->CallStaticBooleanMethod(g_tts_class, g_mid_screen_reader_speak, jtext, interrupt);
	env->DeleteLocalRef(jtext);
	return result;
}

bool android_screen_reader_silence() {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	return env->CallStaticBooleanMethod(g_tts_class, g_mid_screen_reader_silence);
}

std::string android_button_name(const std::string& name) {
	try {
		android_setup_jni();
		JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
		jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, "getButtonName", "(Landroid/app/Activity;Ljava/lang/String;)Ljava/lang/String;");
		check_jni_exception(env, "GetStaticMethodID getButtonName");
		LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
		LocalRef<jstring> jname(env, env->NewStringUTF(name.c_str()));
		LocalRef<jstring> jresult(env, static_cast<jstring>(env->CallStaticObjectMethod(g_dialog_utils_class, mid, activity.get(), jname.get())));
		check_jni_exception(env, "CallStaticObjectMethod getButtonName");
		return from_jstring(env, jresult.get());
	} catch (std::exception&) {
		return "";
	}
}

std::string android_input_box(const std::string& title, const std::string& text, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button) {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
	
	jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, "inputBoxSync", "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");
	if (!mid) {
		check_jni_exception(env, "GetStaticMethodID inputBoxSync");
		throw JNIException("Unable to find inputBoxSync method");
	}

	LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
	LocalRef<jstring> caption(env, env->NewStringUTF(title.c_str()));
	LocalRef<jstring> prompt(env, env->NewStringUTF(text.c_str()));
	LocalRef<jstring> default_text(env, env->NewStringUTF(default_value.c_str()));
	LocalRef<jstring> ok(env, env->NewStringUTF(ok_button.c_str()));
	LocalRef<jstring> cancel(env, env->NewStringUTF(cancel_button.c_str()));

	LocalRef<jstring> jresult(env, static_cast<jstring>(env->CallStaticObjectMethod(g_dialog_utils_class, mid, activity.get(), caption.get(), prompt.get(), default_text.get(), ok.get(), cancel.get())));
	check_jni_exception(env, "CallStaticObjectMethod inputBoxSync");
	
	std::string result = from_jstring(env, jresult.get());
	
	// FIX: Check for UTF-8 encoded 'ÿ' (\xC3\xBF) which is returned on cancel
	if (result == "\xC3\xBF") {
		set_last_error(LAST_ERROR_CANCELED, "the user canceled the dialog");
		return "";
	}
	return result;
}

bool android_info_box(const std::string& title, const std::string& text, const std::string& value, const std::string& close_button) {
	android_setup_jni();
	JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();

	jmethodID mid = env->GetStaticMethodID(g_dialog_utils_class, "infoBoxSync", "(Landroid/app/Activity;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
	if (!mid) {
		check_jni_exception(env, "GetStaticMethodID infoBoxSync");
		throw JNIException("Unable to find infoBoxSync method");
	}

	LocalRef<jobject> activity(env, (jobject)SDL_GetAndroidActivity());
	LocalRef<jstring> caption(env, env->NewStringUTF(title.c_str()));
	LocalRef<jstring> prompt(env, env->NewStringUTF(text.c_str()));
	LocalRef<jstring> info(env, env->NewStringUTF(value.c_str()));
	LocalRef<jstring> close(env, env->NewStringUTF(close_button.c_str()));

	env->CallStaticVoidMethod(g_dialog_utils_class, mid, activity.get(), caption.get(), prompt.get(), info.get(), close.get());
	check_jni_exception(env, "CallStaticVoidMethod infoBoxSync");
	return true;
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
	LocalRef<jstring> name(env, env->NewStringUTF("android_id"));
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
	env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	if (!env) throw std::runtime_error("Cannot retrieve JNI environment");
	TTSClass = env->FindClass("com/samtupy/nvgt/TTS");
	if (!TTSClass) throw std::runtime_error("Cannot find NVGT TTS class!");
	constructor = env->GetMethodID(TTSClass, "<init>", "(Ljava/lang/String;)V");
	if (!constructor) throw std::runtime_error("Cannot find NVGT TTS constructor!");
	jstring jengine = engine_package.empty()? nullptr : env->NewStringUTF(engine_package.c_str());
	TTSObj = env->NewObject(TTSClass, constructor, jengine);
	if (jengine) env->DeleteLocalRef(jengine);
	if (!TTSObj) throw std::runtime_error("Can't instantiate TTS object!");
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
	if (!midIsActive || !midIsSpeaking || !midSpeak || !midSilence || !midGetVoice || !midSetRate || !midSetPitch || !midSetPan || !midSetVolume || !midGetVoices || !midSetVoice || !midGetMaxSpeechInputLength || !midGetPitch || !midGetPan || !midGetRate || !midGetVolume || !midSpeakPcm || !midGetPcmSampleRate || !midGetPcmAudioFormat || !midGetPcmChannelCount || !midGetVoiceCount || !midGetVoiceName || !midGetVoiceLanguage || !midSetVoiceByIndex || !midGetCurrentVoiceIndex) throw std::runtime_error("One or more methods on the TTS class could not be retrieved from JNI!");
	if (!env->CallBooleanMethod(TTSObj, midIsActive)) throw std::runtime_error("TTS engine could not be initialized!");
}

android_tts_engine::~android_tts_engine() {
	if (env && TTSObj) {
		env->DeleteLocalRef(TTSObj);
		TTSObj = nullptr;
	}
}

bool android_tts_engine::is_available() { return env && TTSObj && env->CallBooleanMethod(TTSObj, midIsActive); }
tts_pcm_generation_state android_tts_engine::get_pcm_generation_state() { return PCM_SUPPORTED; }

bool android_tts_engine::speak(const std::string &text, bool interrupt, bool blocking) {
	if (!env || !TTSObj || text.empty()) return false;
	jstring jtext = env->NewStringUTF(text.c_str());
	bool result = env->CallBooleanMethod(TTSObj, midSpeak, jtext, interrupt ? JNI_TRUE : JNI_FALSE);
	env->DeleteLocalRef(jtext);
	if (blocking) while (is_speaking()) wait(10);
	return result;
}

bool android_tts_engine::is_speaking() {
	if (!env || !TTSObj) return false;
	return env->CallBooleanMethod(TTSObj, midIsSpeaking) == JNI_TRUE;
}

bool android_tts_engine::stop() {
	if (!env || !TTSObj) return false;
	return env->CallBooleanMethod(TTSObj, midSilence);
}

float android_tts_engine::get_rate() {
	if (!env || !TTSObj) return 1;
	return env->CallFloatMethod(TTSObj, midGetRate);
}

float android_tts_engine::get_pitch() {
	if (!env || !TTSObj) return 1;
	return env->CallFloatMethod(TTSObj, midGetPitch);
}

float android_tts_engine::get_volume() {
	if (!env || !TTSObj) return 0;
	return env->CallFloatMethod(TTSObj, midGetVolume);
}

void android_tts_engine::set_rate(float rate) {
	if (env && TTSObj) env->CallBooleanMethod(TTSObj, midSetRate, rate);
}

void android_tts_engine::set_pitch(float pitch) {
	if (env && TTSObj) env->CallBooleanMethod(TTSObj, midSetPitch, pitch);
}

void android_tts_engine::set_volume(float volume) {
	if (env && TTSObj) env->CallVoidMethod(TTSObj, midSetVolume, volume);
}

bool android_tts_engine::get_rate_range(float& minimum, float& midpoint, float& maximum) { minimum = 0.25; midpoint = 1; maximum = 4; return true; }
bool android_tts_engine::get_pitch_range(float& minimum, float& midpoint, float& maximum) { minimum = 0.25; midpoint = 1; maximum = 4; return true; }
bool android_tts_engine::get_volume_range(float& minimum, float& midpoint, float& maximum) { minimum = 0; midpoint = 0.5; maximum = 1; return true; }

int android_tts_engine::get_voice_count() {
	if (!env || !TTSObj) return 0;
	return env->CallIntMethod(TTSObj, midGetVoiceCount);
}

std::string android_tts_engine::get_voice_name(int index) {
	if (!env || !TTSObj) return "";
	jstring jvoiceName = (jstring)env->CallObjectMethod(TTSObj, midGetVoiceName, index);
	std::string result = from_jstring(env, jvoiceName);
	if (jvoiceName) env->DeleteLocalRef(jvoiceName);
	return result;
}

std::string android_tts_engine::get_voice_language(int index) {
	if (!env || !TTSObj) return "";
	jstring jlang = (jstring)env->CallObjectMethod(TTSObj, midGetVoiceLanguage, index);
	std::string result = from_jstring(env, jlang);
	if (jlang) env->DeleteLocalRef(jlang);
	return result;
}

bool android_tts_engine::set_voice(int voice) {
	if (!env || !TTSObj) return false;
	bool result = env->CallBooleanMethod(TTSObj, midSetVoiceByIndex, voice);
	return result;
}

int android_tts_engine::get_current_voice() {
	if (!env || !TTSObj) return -1;
	return env->CallIntMethod(TTSObj, midGetCurrentVoiceIndex);
}

tts_audio_data* android_tts_engine::speak_to_pcm(const std::string &text) {
	if (!env || !TTSObj || text.empty()) return nullptr;

	jstring jtext = env->NewStringUTF(text.c_str());
	jbyteArray jpcmData = (jbyteArray)env->CallObjectMethod(TTSObj, midSpeakPcm, jtext);
	env->DeleteLocalRef(jtext);

	if (!jpcmData) return nullptr;

	// Get audio format information
	int pcmSampleRate = env->CallIntMethod(TTSObj, midGetPcmSampleRate);
	int pcmAudioFormat = env->CallIntMethod(TTSObj, midGetPcmAudioFormat);
	int pcmChannelCount = env->CallIntMethod(TTSObj, midGetPcmChannelCount);

	// Get PCM data
	jsize dataSize = env->GetArrayLength(jpcmData);
	jbyte* pcmBytes = env->GetByteArrayElements(jpcmData, NULL);

	if (!pcmBytes || dataSize <= 0) {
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

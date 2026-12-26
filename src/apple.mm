/* apple.mm - code only compiled on all apple platforms
 * Thanks to Gruia Chiscop for the initial AVSpeechSynthesizer support!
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

#import <AVFoundation/AVFoundation.h>
#import <CoreText/CoreText.h>
#import <Foundation/Foundation.h>
#if TARGET_OS_IOS
#import <UIKit/UIKit.h>
#else
#import <AppKit/AppKit.h>
#endif
#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>
#include <string>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <angelscript.h>
#include <scriptarray.h>
#include <TargetConditionals.h>
#include <Poco/Event.h>
#include <Poco/File.h>
#include <Poco/Mutex.h>
#include <Poco/Thread.h>
#include "apple.h"
#include "UI.h"
#include "xplatform.h"
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_messagebox.h>

// This file is compiled without automatic reference counting.

// Never returns nil, which many methods answer with an exception. Text that isn't valid UTF-8 is taken for Latin 1.
static NSString* to_nsstring(const std::string& text) {
	NSString* result = [[[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding] autorelease];
	if (!result) result = [[[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSISOLatin1StringEncoding] autorelease];
	return result ? result : @"";
}
static std::string from_nsstring(NSString* text) {
	const char* result = [text UTF8String];
	return result ? result : "";
}

std::string platform_get_font() {
	for (const char* path : {"/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Supplemental/Verdana.ttf", "/System/Library/Fonts/Helvetica.ttc"}) if (Poco::File(path).exists()) return path;
	return "";
}
std::string apple_find_font(const std::string& name) {
	std::string path;
	@autoreleasepool {
		NSString* value = [NSString stringWithUTF8String:name.c_str()];
		if (!value) return path;
		for (CFStringRef attribute : {kCTFontFamilyNameAttribute, kCTFontDisplayNameAttribute}) {
			// Requiring the attribute stops CoreText from answering with a substitute.
			CTFontDescriptorRef query = CTFontDescriptorCreateWithAttributes((CFDictionaryRef)@{(NSString*)attribute: value});
			CTFontDescriptorRef match = CTFontDescriptorCreateMatchingFontDescriptor(query, (CFSetRef)[NSSet setWithObject:(NSString*)attribute]);
			CFRelease(query);
			if (!match) continue;
			CFURLRef url = (CFURLRef)CTFontDescriptorCopyAttribute(match, kCTFontURLAttribute);
			CFRelease(match);
			if (!url) continue;
			const char* file = [[(NSURL*)url path] UTF8String];
			if (file) path = file;
			CFRelease(url);
			if (!path.empty()) break;
		}
	}
	return path;
}
void register_native_tts() { tts_engine_register("avspeech", []() -> std::shared_ptr<tts_engine> { return std::make_shared<AVTTSVoice>(); }); }

// AVTTSVoice::impl class created by Gruia Chiscop on 6/6/24.
class AVTTSVoice::Impl {
public:
	float rate;
	float volume;
	float pitch;
	AVSpeechSynthesizer* synth;
	AVSpeechSynthesisVoice* currentVoice;
	NSArray<AVSpeechSynthesisVoice *> *voices;
	Impl() {
		voices = [[AVSpeechSynthesisVoice speechVoices] retain];
		currentVoice = [[AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"] retain];
		init();
	}
	Impl(const std::string& language) {
		voices = [[AVSpeechSynthesisVoice speechVoices] retain];
		AVSpeechSynthesisVoice *voice = [AVSpeechSynthesisVoice voiceWithLanguage:to_nsstring(language)];
		currentVoice = [voice? voice : [AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"] retain];
		init();
	}
	~Impl() {
		[voices release];
		[currentVoice release];
		if (!synth.isSpeaking) [synth release]; // Otherwise the end of the text would be cut off.
	}
	bool speak(const std::string& text, bool interrupt) {
		@autoreleasepool {
			if ((interrupt || text.empty()) && synth.isSpeaking)[synth stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
			if (text.empty()) return interrupt;
			[synth speakUtterance:makeUtterance(text)];
			return synth.isSpeaking;
		}
	}
	AVSpeechUtterance* makeUtterance(const std::string& text) const {
		AVSpeechUtterance *utterance = [[[AVSpeechUtterance alloc] initWithString:to_nsstring(text)] autorelease];
		utterance.rate = rate;
		utterance.volume = volume;
		utterance.pitchMultiplier = pitch;
		utterance.voice = currentVoice;
		return utterance;
	}
	bool speakWait(const std::string& text, bool interrupt) {
		bool result = speak(text, interrupt);
		if (!result) return result;
		while (synth.isSpeaking) wait(5);
		return result;
	}
	bool stopSpeech() { return [synth stopSpeakingAtBoundary:AVSpeechBoundaryImmediate]; }
	bool pauseSpeech() {
		if (!synth.isPaused && synth.isSpeaking) return [synth pauseSpeakingAtBoundary:AVSpeechBoundaryImmediate];
		return false;
	}
	bool isPaused() const { return synth.isPaused; }
	bool isSpeaking() const { return synth.isSpeaking; }
	std::string getCurrentVoice() const { return from_nsstring(currentVoice.name); }
	CScriptArray* getAllVoices() const {
		asITypeInfo* arrayTipe = asGetActiveContext()->GetEngine()->GetTypeInfoByDecl("array<string>");
		CScriptArray* voiceNames = CScriptArray::Create(arrayTipe, asUINT(0));
		for (AVSpeechSynthesisVoice *voice in voices) {
			std::string voiceName = from_nsstring(voice.name);
			voiceNames->Resize(voiceNames->GetSize() + 1);
			*(std::string*)voiceNames->At(voiceNames->GetSize() - 1) = voiceName;
		}
		return voiceNames;
	}
	CScriptArray* getVoicesByLanguage(const std::string& language) const {
		NSString *nslanguage = to_nsstring(language);
		asITypeInfo* arrayTipe = asGetActiveContext()->GetEngine()->GetTypeInfoByDecl("array<string>");
		CScriptArray* voiceNames = CScriptArray::Create(arrayTipe, asUINT(0));
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.language isEqualToString:nslanguage]) continue;
			std::string voiceName = from_nsstring(voice.name);
			voiceNames->Resize(voiceNames->GetSize() + 1);
			*(std::string*)voiceNames->At(voiceNames->GetSize() - 1) = voiceName;
		}
		return voiceNames;
	}
	void selectVoiceByName(const std::string& name) {
		NSString *nsname = to_nsstring(name);
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.name isEqualToString:nsname]) continue;
			selectVoice(voice);
			break;
		}
	}
	void selectVoiceByLanguage(const std::string& language) {
		NSString *nslanguage = to_nsstring(language);
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.language isEqualToString:nslanguage]) continue;
			selectVoice(voice);
			break;
		}
	}
	std::string getCurrentLanguage() const { return from_nsstring(currentVoice.language); }
	NSUInteger getVoicesCount() const { return voices.count; }
	int getVoiceIndex(const std::string& name) {
		AVSpeechSynthesisVoice *voice = getVoiceObject(to_nsstring(name));
		if (!voice) return -1;
		NSUInteger result = [voices indexOfObject:voice];
		return result == NSNotFound? -1 : result;
	}
	// Several voices can have the same name, for example Eddy, which exists in many languages.
	int getCurrentVoiceIndex() const {
		for (NSUInteger i = 0; i < voices.count; i++) {
			if ([[voices objectAtIndex:i].identifier isEqualToString:currentVoice.identifier]) return static_cast<int>(i);
		}
		return -1;
	}
	bool setVoiceByIndex(NSUInteger index) {
		if (index >= voices.count) return false;
		selectVoice([voices objectAtIndex:index]);
		return true;
	}
	std::string getVoiceName(NSUInteger index) {
		@try { return from_nsstring([voices objectAtIndex:index].name); }
		@catch (NSException *exception) { return ""; }
	}
	std::string getVoiceLanguage(NSUInteger index) {
		@try {
			AVSpeechSynthesisVoice *voice = [voices objectAtIndex:index];
			std::string lang = from_nsstring(voice.language);
			std::transform(lang.begin(), lang.end(), lang.begin(), ::tolower);
			return lang;
		} @catch (NSException *exception) { return ""; }
	}
private:
	void init() {
		AVSpeechUtterance* utterance = [[AVSpeechUtterance alloc] initWithString:@""];
		rate = utterance.rate;
		volume = utterance.volume;
		pitch = utterance.pitchMultiplier;
		[utterance release];
		synth = [[AVSpeechSynthesizer alloc] init];
	}
	void selectVoice(AVSpeechSynthesisVoice* voice) {
		[voice retain];
		[currentVoice release];
		currentVoice = voice;
	}
	AVSpeechSynthesisVoice *getVoiceObject(NSString *name) {
		for (AVSpeechSynthesisVoice *v in voices) {
			if ([v.name isEqualToString:name]) return v;
		}
		return nil;
	}
};

AVTTSVoice::AVTTSVoice() : tts_engine_impl("avspeech"), impl(new Impl()), RefCount(1) {}
AVTTSVoice::~AVTTSVoice() { delete impl; }

bool AVTTSVoice::speak(const std::string& text, bool interrupt, bool blocking) {
	if (blocking) return impl->speakWait(text, interrupt);
	return impl->speak(text, interrupt);
}

bool AVTTSVoice::speakWait(const std::string& text, bool interrupt) {
	return impl->speakWait(text, interrupt);
}

bool AVTTSVoice::pauseSpeech() {
	return impl->pauseSpeech();
}

bool AVTTSVoice::stopSpeech() {
	return impl->stopSpeech();
}

std::string AVTTSVoice::getCurrentVoice() const {
	return impl->getCurrentVoice();
}
CScriptArray* AVTTSVoice::getAllVoices() const {
	return impl->getAllVoices();
}
CScriptArray* AVTTSVoice::getVoicesByLanguage(const std::string& language) const {
	return impl->getVoicesByLanguage(language);
}

void AVTTSVoice::setVoiceByLanguage(const std::string& language) {
	impl->selectVoiceByLanguage(language);
}
void AVTTSVoice::setVoiceByName(const std::string& name) {
	impl->selectVoiceByName(name);
}
float AVTTSVoice::get_rate() { return impl->rate; }
float AVTTSVoice::get_pitch() { return impl->pitch; }
float AVTTSVoice::get_volume() { return impl->volume; }
bool AVTTSVoice::isPaused() const { return impl->isPaused(); }
bool AVTTSVoice::is_speaking() { return impl->isSpeaking(); }
void AVTTSVoice::set_rate(float rate) { impl->rate = rate; }
void AVTTSVoice::set_pitch(float pitch) { impl->pitch = pitch; }
void AVTTSVoice::set_volume(float volume) { impl->volume = volume; }
std::string AVTTSVoice::getCurrentLanguage() const {
	return impl->getCurrentLanguage();
}
uint64_t AVTTSVoice::getVoicesCount() const {
	return impl->getVoicesCount();
}

int AVTTSVoice::getVoiceIndex(const std::string& name) const {
	return impl->getVoiceIndex(name);
}

bool AVTTSVoice::setVoiceByIndex(uint64_t index) {
	return impl->setVoiceByIndex(index);
}
std::string AVTTSVoice::getVoiceName(uint64_t index) {
	return impl->getVoiceName(index);
}

bool AVTTSVoice::is_available() { return impl != nullptr; }
tts_pcm_generation_state AVTTSVoice::get_pcm_generation_state() { return !running_on_mobile()? PCM_PREFERRED : PCM_SUPPORTED; }
bool AVTTSVoice::stop() { return impl ? impl->stopSpeech() : false; }

bool AVTTSVoice::get_rate_range(float& minimum, float& midpoint, float& maximum) { minimum = AVSpeechUtteranceMinimumSpeechRate; midpoint = AVSpeechUtteranceDefaultSpeechRate; maximum = AVSpeechUtteranceMaximumSpeechRate; return true; }
bool AVTTSVoice::get_pitch_range(float& minimum, float& midpoint, float& maximum) { minimum = 0.2; midpoint = 1; maximum = 4; return true; }
bool AVTTSVoice::get_volume_range(float& minimum, float& midpoint, float& maximum) { minimum = 0; midpoint = 0.5; maximum = 1; return true; }

int AVTTSVoice::get_voice_count() { return impl ? static_cast<int>(impl->getVoicesCount()) : 0; }

std::string AVTTSVoice::get_voice_name(int index) {
	if (!impl || index < 0 || index >= get_voice_count()) return "";
	return impl->getVoiceName(static_cast<uint64_t>(index));
}
std::string AVTTSVoice::get_voice_language(int index) {
	if (!impl || index < 0 || index >= get_voice_count()) return "";
	return impl->getVoiceLanguage(static_cast<uint64_t>(index));
}

bool AVTTSVoice::set_voice(int voice_index) {
	if (!impl || voice_index < 0 || voice_index >= get_voice_count()) return false;
	return impl->setVoiceByIndex(static_cast<uint64_t>(voice_index));
}

int AVTTSVoice::get_current_voice() { return impl ? impl->getCurrentVoiceIndex() : -1; }

// What a synthesizer has produced so far. The synthesizer can call its block on another thread, and still does so after speak_to_pcm gave up waiting, so both sides share this.
struct pcm_capture {
	Poco::FastMutex mutex;
	NSMutableData* data = [[NSMutableData alloc] init];
	AVAudioFormat* format = nil;
	AVAudioConverter* converter = nil;
	bool done = false;
	~pcm_capture() {
		[converter release];
		[format release];
		[data release];
	}
	void add(AVAudioPCMBuffer* buffer) {
		Poco::FastMutex::ScopedLock l(mutex);
		if (done) return;
		if (buffer.frameLength == 0) {
			done = true;
			return;
		}
		if (!converter) {
			AVAudioFormat* source = buffer.format;
			if (!source) return;
			[format release];
			format = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatInt16 sampleRate:source.sampleRate channels:source.channelCount interleaved:YES];
			if (!format) return;
			converter = [[AVAudioConverter alloc] initFromFormat:source toFormat:format];
			if (!converter) return;
		}
		AVAudioPCMBuffer* converted = [[[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:buffer.frameLength] autorelease];
		if (!converted) return;
		__block BOOL provided = NO;
		NSError* error = nil;
		AVAudioConverterOutputStatus status = [converter convertToBuffer:converted error:&error withInputFromBlock:^AVAudioBuffer *(AVAudioPacketCount packets, AVAudioConverterInputStatus *input_status) {
			*input_status = provided ? AVAudioConverterInputStatus_NoDataNow : AVAudioConverterInputStatus_HaveData;
			if (provided) return nil;
			provided = YES;
			return buffer;
		}];
		if (status == AVAudioConverterOutputStatus_Error || converted.frameLength == 0) return;
		[data appendBytes:converted.int16ChannelData[0] length:converted.frameLength * format.channelCount * sizeof(int16_t)];
	}
	bool is_done() {
		Poco::FastMutex::ScopedLock l(mutex);
		return done;
	}
};

tts_audio_data* AVTTSVoice::speak_to_pcm(const std::string &text) {
	if (!impl || text.empty()) return nullptr;
	@autoreleasepool {
		auto capture = std::make_shared<pcm_capture>();
		[impl->synth writeUtterance:impl->makeUtterance(text) toBufferCallback:^(AVAudioBuffer * _Nonnull buffer) {
			@autoreleasepool {
				if ([buffer isKindOfClass:[AVAudioPCMBuffer class]]) capture->add((AVAudioPCMBuffer *)buffer);
			}
		}];
		NSDate *timeout = [NSDate dateWithTimeIntervalSinceNow:10.0];
		while (!capture->is_done() && [timeout timeIntervalSinceNow] > 0) {
			@autoreleasepool { [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]]; }
		}
		Poco::FastMutex::ScopedLock l(capture->mutex);
		const bool finished = capture->done;
		capture->done = true; // Whatever still arrives is ignored.
		if (!finished || !capture->format || capture->data.length == 0) return nullptr;
		NSMutableData* data = [capture->data retain]; // Until free_pcm.
		return new tts_audio_data(this, (void*)data.bytes, (unsigned int)data.length, (unsigned int)capture->format.sampleRate, (unsigned int)capture->format.channelCount, 16, (void*)data);
	}
}

void AVTTSVoice::free_pcm(tts_audio_data* data) {
	if (!data) return;
	[(NSMutableData*)data->context release];
	data->context = nullptr;
	data->data = nullptr; // It belonged to the object that was just released.
	tts_engine_impl::free_pcm(data);
}

AVTTSVoice* init() {
	return new AVTTSVoice;
}

static void voice_over_announce(const std::string& message) {
	@autoreleasepool {
		NSString* text = to_nsstring(message);
		// Only the main thread may do this.
		dispatch_async(dispatch_get_main_queue(), ^{
			#if TARGET_OS_IOS
			UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, text);
			#else
			if ([NSApp keyWindow]) NSAccessibilityPostNotificationWithUserInfo([NSApp keyWindow], NSAccessibilityAnnouncementRequestedNotification, @{NSAccessibilityAnnouncementKey: text, NSAccessibilityPriorityKey: @(NSAccessibilityPriorityHigh)});
			#endif
		});
	}
}

std::string g_speech_text = "";
Poco::FastMutex g_speech_text_mutex;
Poco::Event g_speech_new_event;
Poco::Thread g_speech_thread;
std::atomic<bool> g_speech_shutdown = false;
// So this really sucks, and if someone can come along and make this nonsense unneeded, it would be very very appreciated. So the apple documentation taunts us telling us that we can pass speech notification priorities to NSAccessibilityPostNotificationWithUserInfo to control speech interrupt, and quite simply it doesn't work. While this doesn't at all make non-interrupting speech events actually work, it does make it possible to queue multiple speak calls together with only the first being interrupting.
void vo_speech_thread(void* extra) {
	while (true) {
		g_speech_new_event.wait();
		while (!g_speech_shutdown && g_speech_new_event.tryWait(10)) continue;
		if (g_speech_shutdown) {
			g_speech_shutdown = false;
			return;
		}
		std::string text;
		{
			Poco::FastMutex::ScopedLock exclusive(g_speech_text_mutex);
			text.swap(g_speech_text);
		}
		voice_over_announce(text);
	}
}

void voice_over_window_created(game_window* window) {
	#if TARGET_OS_IOS
		UIWindow* win = (UIWindow*)window->get_native_window();
		win.rootViewController.view.isAccessibilityElement = YES;
		win.rootViewController.view.accessibilityTraits |= UIAccessibilityTraitAllowsDirectInteraction;
	#else
		NSWindow* win = (NSWindow*)window->get_native_window();
		NSAccessibilityPostNotification(win, NSAccessibilityApplicationActivatedNotification);
		NSAccessibilityPostNotification(win, NSAccessibilityApplicationShownNotification);
		NSAccessibilityPostNotification(win, NSAccessibilityWindowCreatedNotification);
		NSAccessibilityPostNotification(win, NSAccessibilityFocusedWindowChangedNotification);
	#endif
}

bool voice_over_is_running() {
	#if TARGET_OS_IOS
		return UIAccessibilityIsVoiceOverRunning();
	#else
		return [[NSWorkspace sharedWorkspace] isVoiceOverEnabled];
	#endif
}

bool voice_over_speak(const std::string& message, bool interrupt) {
	if (!voice_over_is_running()) return false;
	if (!g_speech_thread.isRunning()) g_speech_thread.start(vo_speech_thread);
	Poco::FastMutex::ScopedLock exclusive(g_speech_text_mutex);
	if (interrupt || g_speech_text == "") g_speech_text = message;
	else {
		g_speech_text += " . ";
		g_speech_text += message;
	}
	g_speech_new_event.set();
	#if TARGET_OS_IOS
		return UIAccessibilityIsVoiceOverRunning();
	#else
		NSWindow* win = g_window ? (NSWindow*)g_window->get_native_window() : nullptr;
		return [NSApp keyWindow] == win;
	#endif
}

void voice_over_speech_shutdown() {
	if (!g_speech_thread.isRunning()) return;
	g_speech_shutdown = true;
	g_speech_new_event.set();
}

#if TARGET_OS_IOS
bool screen_reader_load() { return true; }
void screen_reader_unload() { voice_over_speech_shutdown(); }
std::string screen_reader_detect() { return voice_over_is_running() ? "VoiceOver" : ""; }
bool screen_reader_has_speech() { return voice_over_is_running(); }
bool screen_reader_has_braille() { return false; }
bool screen_reader_is_speaking() { return false; }
bool screen_reader_output(const std::string& text, bool interrupt) { return voice_over_speak(text, interrupt); }
bool screen_reader_speak(const std::string& text, bool interrupt) { return voice_over_speak(text, interrupt); }
bool screen_reader_braille(const std::string& text) { return false; }
bool screen_reader_silence() { return voice_over_speak("", true); }
#endif
std::string apple_button_name(const std::string& name) {
	@autoreleasepool {
		#if TARGET_OS_IOS
		NSBundle* bundle = [NSBundle bundleForClass:[UIApplication class]];
		#else
		NSBundle* bundle = [NSBundle bundleForClass:[NSApplication class]];
		#endif
		const char* text = [[bundle localizedStringForKey:[NSString stringWithUTF8String:name.c_str()] value:nil table:nil] UTF8String];
		return text ? text : name;
	}
}
#if !TARGET_OS_IOS
// The same dialog as that of SDL, except that shortcuts work together with the command key, and that one button can have several keys: a NSButton only has one, so a monitor takes care of the others.
bool apple_message_box(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags, void* window, int& result) {
	if (![NSThread isMainThread]) {
		__block bool shown = false;
		__block int pressed = -1;
		dispatch_sync(dispatch_get_main_queue(), ^{ shown = apple_message_box(title, text, buttons, flags, window, pressed); });
		if (shown) result = pressed;
		return shown;
	}
	if (buttons.empty() || !NSApp) return false; // SDL has its own class for the application, which it can only use if it creates this object.
	@autoreleasepool {
		NSString* title_text = [NSString stringWithUTF8String:title.c_str()];
		NSString* message = [NSString stringWithUTF8String:text.c_str()];
		if (!title_text || !message) return false; // Not valid UTF-8.
		const bool reversed = flags & SDL_MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT;
		NSAlert* alert = [[[NSAlert alloc] init] autorelease];
		[alert setAlertStyle:flags & SDL_MESSAGEBOX_ERROR ? NSAlertStyleCritical : flags & SDL_MESSAGEBOX_WARNING ? NSAlertStyleWarning : NSAlertStyleInformational];
		[alert setMessageText:title_text];
		[alert setInformativeText:message];
		NSButton* cancel_button = nil;
		NSMutableDictionary<NSString*, NSButton*>* shortcuts = [NSMutableDictionary dictionary];
		for (size_t i = 0; i < buttons.size(); i++) {
			const message_box_button& info = buttons[reversed ? buttons.size() - 1 - i : i];
			NSString* name = [NSString stringWithUTF8String:message_box_button_text(info.text, 0).c_str()];
			if (!name) return false;
			NSButton* button = [alert addButtonWithTitle:name];
			[button setKeyEquivalent:info.is_default ? @"\r" : info.is_cancel ? @"\033" : @""]; // Without this, the first button would react to return and one with the English name Cancel to escape.
			if (info.is_cancel && !cancel_button) cancel_button = button;
			NSString* shortcut = [[NSString stringWithUTF8String:message_box_button_shortcut(info.text).c_str()] lowercaseString];
			if ([shortcut length] == 0 || shortcuts[shortcut]) continue;
			shortcuts[shortcut] = button;
			if (info.is_default || info.is_cancel) continue;
			[button setKeyEquivalent:shortcut];
			[button setKeyEquivalentModifierMask:NSEventModifierFlagCommand];
		}
		id monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
			const NSEventModifierFlags modifiers = [event modifierFlags] & (NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagShift);
			NSButton* button = nil;
			if (!modifiers && [event keyCode] == 53) button = cancel_button; // Escape
			else if (modifiers == NSEventModifierFlagCommand) button = shortcuts[[[event charactersIgnoringModifiers] lowercaseString]];
			if (!button) return event;
			[button performClick:nil];
			return nil;
		}];
		NSInteger clicked;
		if (NSWindow* parent = (NSWindow*)window; parent && [parent isVisible]) {
			[alert beginSheetModalForWindow:parent completionHandler:^(NSModalResponse response) { [NSApp stopModalWithCode:response]; }];
			clicked = [NSApp runModalForWindow:parent];
		} else clicked = [alert runModal];
		if (monitor) [NSEvent removeMonitor:monitor];
		NSInteger index = clicked - NSAlertFirstButtonReturn;
		if (index < 0 || index >= (NSInteger)buttons.size()) result = -1;
		else result = buttons[reversed ? buttons.size() - 1 - index : index].id;
	}
	return true;
}
#endif
static void run_on_main_thread(void (^block)()) {
	if ([NSThread isMainThread]) block();
	else SDL_RunOnMainThread([](void* data) { ((void (^)())data)(); }, (void*)block, true); // Unlike a block on the main queue, this doesn't prevent the queue from running while a dialog is open.
}
#if !TARGET_OS_IOS
// apple_input_box was originally taken from https://github.com/hammerspoon/hammerspoon under an MIT license, but has been heavily trimmed/modified for our simpler needs and basically consists of system API calls.
std::string apple_input_box(const std::string& title, const std::string& message, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button, bool secure) {
	__block std::string result = "\xff"; // nvgt value for cancel for the moment.
	run_on_main_thread(^{
		@autoreleasepool {
			[NSApplication sharedApplication]; // Exists already, unless SDL uses another video driver.
			NSAlert* alert = [[[NSAlert alloc] init] autorelease];
			[alert setMessageText:to_nsstring(title)];
			[alert setInformativeText:to_nsstring(message)];
			[[alert addButtonWithTitle:to_nsstring(ok_button)] setKeyEquivalent:@"\r"]; // Return
			[[alert addButtonWithTitle:to_nsstring(cancel_button)] setKeyEquivalent:@"\033"]; // Escape
			NSTextField* input = [[[(secure ? [NSSecureTextField class] : [NSTextField class]) alloc] initWithFrame:NSMakeRect(0, 0, 200, 24)] autorelease];
			[input setStringValue:to_nsstring(default_value)];
			[input setAccessibilityLabel:to_nsstring(message)];
			[alert setAccessoryView:input];
			[[alert window] setInitialFirstResponder:input]; // Focus on text input.
			if ([alert runModal] == NSAlertFirstButtonReturn) result = from_nsstring([input stringValue]);
		}
	});
	return result;
}
bool apple_info_box(const std::string& title, const std::string& message, const std::string& value, const std::string& close_button) {
	run_on_main_thread(^{
		@autoreleasepool {
			[NSApplication sharedApplication];
			NSAlert* alert = [[[NSAlert alloc] init] autorelease];
			[alert setMessageText:to_nsstring(title)];
			[alert setInformativeText:to_nsstring(message)];
			NSButton* close = [alert addButtonWithTitle:to_nsstring(close_button)];
			[close setKeyEquivalent:@"\r"];
			NSScrollView* scroll = [[[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, 460, 240)] autorelease];
			[scroll setHasVerticalScroller:YES];
			[scroll setBorderType:NSBezelBorder];
			const NSSize size = [scroll contentSize];
			NSTextView* text = [[[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, size.width, size.height)] autorelease];
			[text setMinSize:NSMakeSize(0, size.height)];
			[text setMaxSize:NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX)];
			[text setVerticallyResizable:YES];
			[text setHorizontallyResizable:NO];
			[text setAutoresizingMask:NSViewWidthSizable];
			[[text textContainer] setWidthTracksTextView:YES];
			[text setRichText:NO];
			[text setFont:[NSFont systemFontOfSize:[NSFont systemFontSize]]];
			[text setString:[to_nsstring(value) stringByReplacingOccurrencesOfString:@"\r\n" withString:@"\n"]];
			[text setEditable:NO];
			[text setSelectable:YES];
			[text setSelectedRange:NSMakeRange(0, 0)];
			[text setAccessibilityLabel:to_nsstring(message.empty() ? title : message)];
			[scroll setDocumentView:text];
			[alert setAccessoryView:scroll];
			NSWindow* window = [alert window];
			[window setInitialFirstResponder:text];
			// The text has the focus, and would keep these keys for itself.
			id monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
				const NSEventModifierFlags modifiers = [event modifierFlags] & (NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagShift);
				const unsigned short key = [event keyCode];
				if ([event window] != window) return event;
				if (!modifiers && (key == 53 || key == 36 || key == 76)) { // Escape, return and enter
					if (![event isARepeat]) [close performClick:nil]; // The key that opened the dialog may still be held.
				}
				else if (!modifiers && key == 48) [window selectNextKeyView:nil]; // Tab
				else if (modifiers == NSEventModifierFlagShift && key == 48) [window selectPreviousKeyView:nil];
				else return event;
				return nil;
			}];
			[alert runModal];
			if (monitor) [NSEvent removeMonitor:monitor];
		}
	});
	return true;
}
#else
// Dialogs get a window of their own, isolated from SDL's view hierarchy. SDL's window is hidden meanwhile to stop VoiceOver from forwarding touches to it.
struct dialog_window {
	UIWindow* window = nil;
	UIWindow* game = nil; // Only set if it was visible.
	dialog_window() {
		game = g_window ? (UIWindow*)g_window->get_native_window() : nil;
		if (game.hidden) game = nil;
		// Without a scene the window would never appear. No scene is active yet while the program starts, or while something of the system covers it.
		UIWindowScene* scene = game.windowScene;
		for (UIScene* candidate in [UIApplication sharedApplication].connectedScenes) {
			if (scene && scene.activationState == UISceneActivationStateForegroundActive) break;
			if (![candidate isKindOfClass:[UIWindowScene class]] || ![candidate.session.role isEqualToString:UIWindowSceneSessionRoleApplication]) continue;
			if (!scene || candidate.activationState == UISceneActivationStateForegroundActive) scene = (UIWindowScene*)candidate;
		}
		window = scene ? [[UIWindow alloc] initWithWindowScene:scene] : [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
		window.rootViewController = [[[UIViewController alloc] init] autorelease];
		window.windowLevel = UIWindowLevelAlert;
	}
	void show(UIViewController* dialog, bool take_keyboard, void (^completion)()) {
		game.hidden = YES;
		if (take_keyboard) [window makeKeyAndVisible];
		else window.hidden = NO; // Not key, so SDL retains key status, preventing orientation changes and touch disruption.
		[window.rootViewController presentViewController:dialog animated:YES completion:completion];
	}
	~dialog_window() {
		window.hidden = YES;
		[window release];
		if (!game) return;
		[game makeKeyAndVisible]; // SDL only knows that the game has the focus if its window is key.
		UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, game.rootViewController.view); // Otherwise VoiceOver may stay where the dialog was.
	}
};
static void run_loop_until(const bool& done) {
	while (!done) {
		@autoreleasepool { [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]]; }
	}
}
std::string apple_input_box(const std::string& title, const std::string& message, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button, bool secure) {
	std::string result = "\xff"; // nvgt value for cancel for the moment.
	std::string* result_pointer = &result;
	run_on_main_thread(^{
		@autoreleasepool {
			bool done = false;
			bool* done_pointer = &done;
			dialog_window window;
			UIAlertController* alert = [UIAlertController alertControllerWithTitle:to_nsstring(title) message:to_nsstring(message) preferredStyle:UIAlertControllerStyleAlert];
			[alert addTextFieldWithConfigurationHandler:^(UITextField* field) {
				field.text = to_nsstring(default_value);
				field.secureTextEntry = secure;
				field.accessibilityLabel = to_nsstring(message); // Attach caption so VoiceOver announces label+field as one element.
			}];
			__block UIAlertController* unretained_alert = alert; // The alert owns the actions, so they must not own it as well.
			[alert addAction:[UIAlertAction actionWithTitle:to_nsstring(ok_button) style:UIAlertActionStyleDefault handler:^(UIAlertAction* action) {
				*result_pointer = from_nsstring(unretained_alert.textFields.firstObject.text);
				*done_pointer = true;
			}]];
			[alert addAction:[UIAlertAction actionWithTitle:to_nsstring(cancel_button) style:UIAlertActionStyleCancel handler:^(UIAlertAction* action) { *done_pointer = true; }]];
			window.show(alert, false, nil);
			run_loop_until(done);
		}
	});
	return result;
}
@interface nvgt_info_box_controller : UIViewController {
	bool* closed;
	NSString* message;
	NSString* value;
	UITextView* text_view;
}
- (instancetype)initWithMessage:(NSString*)message value:(NSString*)value closed:(bool*)closed;
- (void)focusText;
- (void)close;
@end
@implementation nvgt_info_box_controller
- (instancetype)initWithMessage:(NSString*)message_text value:(NSString*)value_text closed:(bool*)closed_pointer {
	if (!(self = [super initWithNibName:nil bundle:nil])) return nil;
	closed = closed_pointer;
	message = [message_text copy];
	value = [value_text copy];
	return self;
}
- (void)dealloc {
	[message release];
	[value release];
	[text_view release];
	[super dealloc];
}
- (void)viewDidLoad {
	[super viewDidLoad];
	self.view.backgroundColor = [UIColor systemBackgroundColor];
	text_view = [[UITextView alloc] initWithFrame:CGRectZero];
	text_view.translatesAutoresizingMaskIntoConstraints = NO;
	text_view.editable = NO;
	text_view.selectable = YES;
	text_view.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
	text_view.adjustsFontForContentSizeCategory = YES;
	text_view.text = value;
	text_view.accessibilityLabel = message.length ? message : self.title;
	[self.view addSubview:text_view];
	UILayoutGuide* area = self.view.safeAreaLayoutGuide;
	NSLayoutYAxisAnchor* top = area.topAnchor;
	if (message.length) {
		UILabel* label = [[[UILabel alloc] initWithFrame:CGRectZero] autorelease];
		label.translatesAutoresizingMaskIntoConstraints = NO;
		label.numberOfLines = 0;
		label.font = [UIFont preferredFontForTextStyle:UIFontTextStyleHeadline];
		label.adjustsFontForContentSizeCategory = YES;
		label.text = message;
		[self.view addSubview:label];
		[NSLayoutConstraint activateConstraints:@[
			[label.topAnchor constraintEqualToAnchor:top constant:12],
			[label.leadingAnchor constraintEqualToAnchor:area.leadingAnchor constant:16],
			[label.trailingAnchor constraintEqualToAnchor:area.trailingAnchor constant:-16]
		]];
		top = label.bottomAnchor;
	}
	[NSLayoutConstraint activateConstraints:@[
		[text_view.topAnchor constraintEqualToAnchor:top constant:8],
		[text_view.leadingAnchor constraintEqualToAnchor:area.leadingAnchor constant:12],
		[text_view.trailingAnchor constraintEqualToAnchor:area.trailingAnchor constant:-12],
		[text_view.bottomAnchor constraintEqualToAnchor:area.bottomAnchor],
		[text_view.heightAnchor constraintGreaterThanOrEqualToConstant:100] // A very long label is cut off instead.
	]];
}
- (void)focusText {
	[self becomeFirstResponder];
	UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, text_view);
}
- (void)close {
	if (closed) *closed = true;
	closed = nullptr; // It doesn't exist for much longer.
}
// Closes the dialog with the two finger scrub of VoiceOver, and with a connected keyboard.
- (BOOL)accessibilityPerformEscape {
	[self close];
	return YES;
}
- (BOOL)canBecomeFirstResponder { return YES; }
- (NSArray<UIKeyCommand*>*)keyCommands {
	UIKeyCommand* escape = [UIKeyCommand keyCommandWithInput:UIKeyInputEscape modifierFlags:0 action:@selector(close)];
	UIKeyCommand* enter = [UIKeyCommand keyCommandWithInput:@"\r" modifierFlags:0 action:@selector(close)];
	return @[escape, enter];
}
@end
bool apple_info_box(const std::string& title, const std::string& message, const std::string& value, const std::string& close_button) {
	run_on_main_thread(^{
		@autoreleasepool {
			bool done = false;
			dialog_window window;
			nvgt_info_box_controller* content = [[[nvgt_info_box_controller alloc] initWithMessage:to_nsstring(message) value:[to_nsstring(value) stringByReplacingOccurrencesOfString:@"\r\n" withString:@"\n"] closed:&done] autorelease];
			content.title = to_nsstring(title);
			content.navigationItem.rightBarButtonItem = [[[UIBarButtonItem alloc] initWithTitle:to_nsstring(close_button) style:UIBarButtonItemStyleDone target:content action:@selector(close)] autorelease];
			UINavigationController* dialog = [[[UINavigationController alloc] initWithRootViewController:content] autorelease];
			dialog.modalPresentationStyle = UIModalPresentationFormSheet;
			dialog.modalInPresentation = YES; // Pulling the sheet down would remove it without telling us.
			window.show(dialog, true, ^{ [content focusText]; });
			run_loop_until(done);
			[dialog dismissViewControllerAnimated:NO completion:nil];
		}
	});
	return true;
}
// miniaudio stops all devices when a phone call, an alarm or Siri takes the audio session away, and leaves the rest to us. The end of an interruption isn't always announced, and nothing at all follows if the system had suspended the program in the background, so this also happens when the program becomes active.
void apple_watch_audio_session(void (*resume)()) {
	void (^handler)(NSNotification*) = ^(NSNotification* notification) {
		if ([notification.name isEqualToString:AVAudioSessionInterruptionNotification] && [notification.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue] == AVAudioSessionInterruptionTypeBegan) {
			NSNumber* reason = notification.userInfo[AVAudioSessionInterruptionReasonKey];
			if (!reason || [reason unsignedIntegerValue] != 1) return; // 1 means that the program was suspended. The name of this value is deprecated since iOS 16.
		}
		// miniaudio must have seen the notification first, and the order of observers isn't defined.
		dispatch_async(dispatch_get_main_queue(), ^{
			if ([UIApplication sharedApplication].applicationState == UIApplicationStateBackground) return;
			if ([[AVAudioSession sharedInstance] setActive:YES error:nil]) resume(); // Fails during a call, whose end is then announced.
		});
	};
	for (NSNotificationName name : {AVAudioSessionInterruptionNotification, UIApplicationDidBecomeActiveNotification, UISceneDidActivateNotification}) [[NSNotificationCenter defaultCenter] addObserverForName:name object:nil queue:nil usingBlock:handler]; // For as long as the program runs.
}
std::string apple_get_vendor_id() {
	@autoreleasepool {
		NSString* id = [[[UIDevice currentDevice] identifierForVendor] UUIDString];
		return id? [id UTF8String] : "";
	}
}
#endif

uint64_t system_running_milliseconds() {
	struct timeval boottime, now;
	int mib[2] = {CTL_KERN, KERN_BOOTTIME};
	size_t size = sizeof(boottime);
	if (sysctl(mib, 2, &boottime, &size, NULL, 0) != 0) return 0;
	gettimeofday(&now, NULL);
	int64_t ms = ((int64_t)(now.tv_sec - boottime.tv_sec)) * 1000LL + (now.tv_usec - boottime.tv_usec) / 1000;
	return ms > 0 ? (uint64_t)ms : 0;
}

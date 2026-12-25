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
#include <SDL3/SDL_messagebox.h>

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
		currentVoice = [AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"];
		AVSpeechUtterance* utterance = [[AVSpeechUtterance alloc] initWithString:@""];
		rate = utterance.rate;
		volume = utterance.volume;
		pitch = utterance.pitchMultiplier;
		synth = [[AVSpeechSynthesizer alloc] init];
	}
	Impl(const std::string& language) {
		voices = [[AVSpeechSynthesisVoice speechVoices] retain];
		NSString *nslanguage = [NSString stringWithUTF8String:language.c_str()];
		AVSpeechSynthesisVoice *voice = [AVSpeechSynthesisVoice voiceWithLanguage:nslanguage];
		currentVoice = voice? voice : [AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"];
		AVSpeechUtterance* utterance = [[AVSpeechUtterance alloc] init];
		rate = utterance.rate;
		volume = utterance.volume;
		pitch = utterance.pitchMultiplier;
		synth = [[AVSpeechSynthesizer alloc] init];
	}
	~Impl() {
		if (voices) [voices release];
	}
	bool speak(const std::string& text, bool interrupt) {
		if ((interrupt || text.empty()) && synth.isSpeaking)[synth stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
		if (text.empty()) return interrupt;
		NSString *nstext = [NSString stringWithUTF8String:text.c_str()];
		AVSpeechUtterance *utterance = [[AVSpeechUtterance alloc] initWithString:nstext];
		utterance.rate = rate;
		utterance.volume = volume;
		utterance.pitchMultiplier = pitch;
		utterance.voice = currentVoice;
		[synth speakUtterance:utterance];
		return synth.isSpeaking;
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
	std::string getCurrentVoice() const { return [currentVoice.name UTF8String]; }
	CScriptArray* getAllVoices() const {
		asITypeInfo* arrayTipe = asGetActiveContext()->GetEngine()->GetTypeInfoByDecl("array<string>");
		CScriptArray* voiceNames = CScriptArray::Create(arrayTipe, (int)0);
		for (AVSpeechSynthesisVoice *voice in voices) {
			std::string voiceName([voice.name UTF8String]);
			voiceNames->Resize(voiceNames->GetSize() + 1);
			*(std::string*)voiceNames->At(voiceNames->GetSize() - 1) = voiceName;
		}
		return voiceNames;
	}
	CScriptArray* getVoicesByLanguage(const std::string& language) const {
		NSString *nslanguage = [NSString stringWithUTF8String:language.c_str()];
		asITypeInfo* arrayTipe = asGetActiveContext()->GetEngine()->GetTypeInfoByDecl("array<string>");
		CScriptArray* voiceNames = CScriptArray::Create(arrayTipe, (int)0);
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.language isEqualToString:nslanguage]) continue;
			std::string voiceName([voice.name UTF8String]);
			voiceNames->Resize(voiceNames->GetSize() + 1);
			*(std::string*)voiceNames->At(voiceNames->GetSize() - 1) = voiceName;
		}
		return voiceNames;
	}
	void selectVoiceByName(const std::string& name) {
		NSString *nsname = [NSString stringWithUTF8String:name.c_str()];
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.name isEqualToString:nsname]) continue;
			currentVoice = voice;
			break;
		}
	}
	void selectVoiceByLanguage(const std::string& language) {
		NSString *nslanguage = [NSString stringWithUTF8String:language.c_str()];
		for (AVSpeechSynthesisVoice *voice in voices) {
			if (![voice.language isEqualToString:nslanguage]) continue;
			currentVoice = voice;
			break;
		}
	}
	std::string getCurrentLanguage() const { return [currentVoice.language UTF8String]; }
	NSUInteger getVoicesCount() const { return voices.count; }
	int getVoiceIndex(const std::string& name) {
		AVSpeechSynthesisVoice *voice = getVoiceObject([NSString stringWithUTF8String:name.c_str()]);
		if (!voice) return -1;
		NSUInteger result = [voices indexOfObject:voice];
		return result == NSNotFound? -1 : result;
	}
	bool setVoiceByIndex(NSUInteger index) {
		AVSpeechSynthesisVoice *oldVoice = currentVoice;
		@try {
			currentVoice = [voices objectAtIndex:index];
			return true;
		} @catch (NSException *exception) {
			currentVoice = oldVoice;
			return false;
		}
	}
	std::string getVoiceName(NSUInteger index) {
		@try { return [[voices objectAtIndex:index].name UTF8String]; }
		@catch (NSException *exception) { return ""; }
	}
	std::string getVoiceLanguage(NSUInteger index) {
		@try {
			AVSpeechSynthesisVoice *voice = [voices objectAtIndex:index];
			std::string lang([voice.language UTF8String]);
			std::transform(lang.begin(), lang.end(), lang.begin(), ::tolower);
			return lang;
		} @catch (NSException *exception) { return ""; }
	}
private:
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

int AVTTSVoice::get_current_voice() {
	if (!impl) return -1;
	std::string currentVoiceName = impl->getCurrentVoice();
	return impl->getVoiceIndex(currentVoiceName);
}

tts_audio_data* AVTTSVoice::speak_to_pcm(const std::string &text) {
	if (!impl || text.empty()) return nullptr;
	if (@available(iOS 13.0, macOS 10.15, *)) {} else return nullptr;
	__block NSMutableData *audioData = [[NSMutableData alloc] init];
	__block BOOL synthesisDone = NO;
	__block AVAudioFormat *targetFormat = nil;
	__block AVAudioConverter *converter = nil;
	NSString *nstext = [NSString stringWithUTF8String:text.c_str()];
	AVSpeechUtterance *utterance = [[AVSpeechUtterance alloc] initWithString:nstext];
	utterance.rate = impl->rate;
	utterance.volume = impl->volume;
	utterance.pitchMultiplier = impl->pitch;
	utterance.voice = impl->currentVoice;
	[impl->synth writeUtterance:utterance toBufferCallback:^(AVAudioBuffer * _Nonnull buffer) {
		@autoreleasepool {
			if (![buffer isKindOfClass:[AVAudioPCMBuffer class]]) return;
			AVAudioPCMBuffer *pcmBuffer = (AVAudioPCMBuffer *)buffer;
			if (pcmBuffer.frameLength == 0) { synthesisDone = YES; return; }
			if (!converter) {
				AVAudioFormat *sourceFormat = pcmBuffer.format;
				if (!sourceFormat) return;
				targetFormat = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatInt16 sampleRate:sourceFormat.sampleRate channels:sourceFormat.channelCount interleaved:YES];
				if (!targetFormat) return;
				converter = [[AVAudioConverter alloc] initFromFormat:sourceFormat toFormat:targetFormat];
				if (!converter) { [targetFormat release]; targetFormat = nil; return; }
			}
			AVAudioPCMBuffer *convertedBuffer = [[AVAudioPCMBuffer alloc] initWithPCMFormat:targetFormat frameCapacity:pcmBuffer.frameLength];
			if (!convertedBuffer) return;
			__block BOOL inputProvided = NO;
			AVAudioConverterInputBlock inputBlock = ^AVAudioBuffer *(AVAudioPacketCount inNumberOfPackets, AVAudioConverterInputStatus *outStatus) {
				if (inputProvided) { *outStatus = AVAudioConverterInputStatus_NoDataNow; return nil; }
				inputProvided = YES;
				*outStatus = AVAudioConverterInputStatus_HaveData;
				return pcmBuffer;
			};
			NSError *error = nil;
			AVAudioConverterOutputStatus status = [converter convertToBuffer:convertedBuffer error:&error withInputFromBlock:inputBlock];
			if (status == AVAudioConverterOutputStatus_HaveData && convertedBuffer.frameLength > 0) {
				NSUInteger bytesToAppend = convertedBuffer.frameLength * targetFormat.channelCount * sizeof(int16_t);
				[audioData appendBytes:convertedBuffer.int16ChannelData[0] length:bytesToAppend];
			}
		}
	}];
	NSDate *timeout = [NSDate dateWithTimeIntervalSinceNow:10.0];
	while (!synthesisDone && [[NSDate date] compare:timeout] == NSOrderedAscending) [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.01]];
	if (converter) [converter release];
	if (targetFormat) [targetFormat release];
	if (!synthesisDone || audioData.length == 0) return nullptr;
	unsigned int sampleRate = targetFormat ? (unsigned int)targetFormat.sampleRate : 22050;
	unsigned int channelCount = targetFormat ? (unsigned int)targetFormat.channelCount : 1;
	[audioData retain];
	return new tts_audio_data(this, (void*)audioData.bytes, (unsigned int)audioData.length, sampleRate, channelCount, 16, (void*)audioData);
}

void AVTTSVoice::free_pcm(tts_audio_data* data) {
	if (data && data->context) {
		NSMutableData* audioData = (NSMutableData*)data->context;
		[audioData release];
		data->context = nullptr;
	}
	tts_engine_impl::free_pcm(data);
}

AVTTSVoice* init() {
	return new AVTTSVoice;
}

bool voice_over_announce(const std::string& message) {
	NSString* nsmsg = [NSString stringWithUTF8String:message.c_str()];
#if TARGET_OS_IOS
	UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, nsmsg);
	return UIAccessibilityIsVoiceOverRunning();
#else
	NSWindow* win = g_window? (NSWindow*)g_window->get_native_window() : nullptr;
	NSAccessibilityPostNotificationWithUserInfo([NSApp keyWindow], NSAccessibilityAnnouncementRequestedNotification, @{NSAccessibilityAnnouncementKey: nsmsg, NSAccessibilityPriorityKey: @(NSAccessibilityPriorityHigh)});
	return [NSApp keyWindow] == win;
#endif
}

std::string g_speech_text = "";
Poco::FastMutex g_speech_text_mutex;
Poco::Event g_speech_new_event;
Poco::Thread g_speech_thread;
bool g_speech_shutdown = false;
// So this really sucks, and if someone can come along and make this nonsense unneeded, it would be very very appreciated. So the apple documentation taunts us telling us that we can pass speech notification priorities to NSAccessibilityPostNotificationWithUserInfo to control speech interrupt, and quite simply it doesn't work. While this doesn't at all make non-interrupting speech events actually work, it does make it possible to queue multiple speak calls together with only the first being interrupting.
void vo_speech_thread(void* extra) {
	g_speech_new_event.wait();
	if (g_speech_shutdown) {
		g_speech_shutdown = false;
		return;
	}
	while (g_speech_new_event.tryWait(10)) continue;
	Poco::FastMutex::ScopedLock exclusive(g_speech_text_mutex);
	voice_over_announce(g_speech_text);
	g_speech_text = "";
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
		if (NSWindow* parent = (NSWindow*)window) {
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
// The following code was originally taken from https://github.com/hammerspoon/hammerspoon under an MIT license, but has been heavily trimmed/modified for our simpler needs and basically consists of system API calls. It was then run through Claude to create the IOS version.
#if !TARGET_OS_IOS
std::string apple_input_box(const std::string& title, const std::string& message, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button, bool secure, bool readonly) {
	NSAlert* alert = [[NSAlert alloc] init];
	[alert setMessageText:[NSString stringWithUTF8String:title.c_str()]];
	[alert setInformativeText:[NSString stringWithUTF8String:message.c_str()]];
	[alert addButtonWithTitle:[NSString stringWithUTF8String:ok_button.c_str()]];
	[alert addButtonWithTitle:[NSString stringWithUTF8String:cancel_button.c_str()]];
	[[alert.buttons objectAtIndex:0] setKeyEquivalent:@"\r"]; // Return
	[[alert.buttons objectAtIndex:1] setKeyEquivalent:@"\033"]; // Escape
	NSTextField* input;
	if (secure) input = [[NSSecureTextField alloc] initWithFrame:NSMakeRect(0, 0, 200, 24)];
	else input = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 200, 24)];
	[input setStringValue:[NSString stringWithUTF8String:default_value.c_str()]];
	input.editable = !readonly;
	[alert setAccessoryView:input];
	[[alert window] setInitialFirstResponder:input]; // Focus on text input.
	NSInteger result = [alert runModal];
	if (result == NSAlertFirstButtonReturn) return [[input stringValue] UTF8String];
	else if (result == NSAlertSecondButtonReturn) return "\xff"; // nvgt value for cancel for the moment.
	return "\xff"; // Either an error or we can't determine what was pressed.
}
#else
std::string apple_input_box(const std::string& title, const std::string& message, const std::string& default_value, const std::string& ok_button, const std::string& cancel_button, bool secure, bool readonly) {
	__block std::string result = "\xff";
	__block bool done = false;
	__block UIWindow* alertWindow = nil;
	dispatch_async(dispatch_get_main_queue(), ^{
		UIWindow* sdlWindow = g_window ? (UIWindow*)g_window->get_native_window() : nil;
		UIAlertController* alert = [UIAlertController alertControllerWithTitle:[NSString stringWithUTF8String:title.c_str()] message:[NSString stringWithUTF8String:message.c_str()] preferredStyle:UIAlertControllerStyleAlert];
		[alert addTextFieldWithConfigurationHandler:^(UITextField* field) {
			field.text = [NSString stringWithUTF8String:default_value.c_str()];
			field.secureTextEntry = secure;
			field.enabled = !readonly;
			field.accessibilityLabel = [NSString stringWithUTF8String:message.c_str()]; // Attach caption so VoiceOver announces label+field as one element.
		}];
		void (^dismiss)(void) = ^{
			if (alertWindow) alertWindow.hidden = YES;
			alertWindow = nil;
			if (sdlWindow) sdlWindow.hidden = NO;
			done = true;
		};
		[alert addAction:[UIAlertAction actionWithTitle:[NSString stringWithUTF8String:ok_button.c_str()] style:UIAlertActionStyleDefault handler:^(UIAlertAction* action) {
			NSString* text = alert.textFields.firstObject.text;
			result = text ? [text UTF8String] : "";
			dismiss();
		}]];
		[alert addAction:[UIAlertAction actionWithTitle:[NSString stringWithUTF8String:cancel_button.c_str()] style:UIAlertActionStyleCancel handler:^(UIAlertAction* action) {
			dismiss();
		}]];
		// Create a dedicated window isolated from SDL's view hierarchy. Hidden (not key) so SDL retains key status,
		// preventing orientation changes and touch disruption. SDL's window is hidden to stop VoiceOver forwarding touches to it.
		if (@available(iOS 13.0, *)) {
			for (UIScene* scene in [UIApplication sharedApplication].connectedScenes) {
				if (scene.activationState == UISceneActivationStateForegroundActive && [scene isKindOfClass:[UIWindowScene class]]) {
					alertWindow = [[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];
					break;
				}
			}
		}
		if (!alertWindow) alertWindow = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
		alertWindow.rootViewController = [[UIViewController alloc] init];
		alertWindow.windowLevel = UIWindowLevelAlert;
		if (sdlWindow) sdlWindow.hidden = YES;
		alertWindow.hidden = NO;
		[alertWindow.rootViewController presentViewController:alert animated:YES completion:nil];
	});
	while (!done) [[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
	return result;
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

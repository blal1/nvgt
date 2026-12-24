# Voiceover (voiceover.nvgt)
This include provides the `voiceover` class, which lets a game speak with its own recordings instead of a screen reader. Phrases are queued and played one after the other. Numbers and spelled text are assembled from short recordings, and anything you have not recorded can be sent to synthesized speech.

1. `voiceover();`
2. `voiceover(const string&in directory, const string&in extension = ".wav", pack_file@ pack = null);`

## Recordings
A phrase is played from the file named `directory` + phrase + `extension`. If that file doesn't exist, the lowercase version of the name is tried. When there is no recording of a phrase, the following are attempted in order:

1. If the phrase is a whole or decimal number such as `156` or `-3.5`, it is read using number recordings. The longest recordings available are preferred, so 56 uses `fifty_six.wav` if you have it, or else `fifty.wav` and `six.wav`. The recordings needed for full coverage are `zero` to `nineteen`, `twenty` to `ninety`, `hundred`, `thousand`, `million`, `billion`, `trillion`, `quadrillion`, `point` and `minus` (or `negative`), as well as `and` if you set `include_and`. Decimals, numbers with leading zeros and numbers of more than 18 digits are read one digit at a time.
2. If `speech_fallback` is true, the phrase is synthesized.
3. Otherwise it is spelled using one recording per character, such as `a.wav`. Digits can use the number recordings.

## Properties
* `string directory`: where the recordings are, including the trailing slash.
* `string extension = ".wav"`: the extension of the recordings.
* `pack_file@ pack = null`: the pack containing the recordings. If null, `sound_default_pack` is used if it is set, or else the filesystem.
* `string delimiter = "|"`: splits text passed to `speak` into several phrases. Set it to an empty string to disable splitting.
* `uint overlap = 25`: how many milliseconds before the end of a recording the next one starts, which hides the silence between files. Two sound objects are used alternately to make this possible. Set it to 0 to disable overlapping.
* `bool include_and = false`: whether numbers contain the word and, as in one hundred and five.
* `bool speech_fallback = false`: synthesize phrases that have no recording instead of spelling them.
* `bool passthrough = false`: send everything to the `speak` function in speech.nvgt, ignoring the recordings.
* `tts_voice@ voice = null`: the voice for synthesized phrases. If null, the `speak` function in speech.nvgt is used, which prefers the screen reader.
* `uint screen_reader_character_time = 50`: many screen readers can't report when they finish speaking, so the queue is held for at least this many milliseconds per character after sending text to one. It has no effect on a `tts_voice`.
* `bool speaking` (read-only): true while something is being spoken or is queued.

## Methods
* `bool speak(const string&in text, bool interrupt = false);` Queues one or more phrases.
* `bool spell(const string&in text, bool interrupt = false);` Queues text one character at a time.
* `bool speak_synthesized(const string&in text, bool interrupt = false);` Queues text that is always synthesized, even if a recording of it exists.
* `bool speak_wait(const string&in text, voiceover_callback@ callback = null, bool interrupt = false);` Like `speak`, but blocks until the queue is empty. The callback is called about every 5 milliseconds in the meantime.
* `bool process();` Moves through the queue. Call it on every iteration of your main loop. It returns true while there is still something to speak.
* `void stop();` Stops speaking and clears the queue.

Setting `interrupt` to true calls `stop` first. The methods that queue text return false if part of it could not be voiced because recordings are missing, though the rest is still spoken.

The callback has the signature `bool voiceover_callback(voiceover@ v);`. If it returns false, speaking stops and `speak_wait` returns false.

## Remarks:
Many players prefer their screen reader to recorded speech because of its speed and features such as speech history. It is therefore strongly encouraged to offer a menu option that sets `passthrough`. Delimiters are replaced with spaces in this mode, so your calls to `speak` don't need to change.

## Example:

```NVGT
#include "voiceover.nvgt"

void main() {
	voiceover v("sounds/voice/", ".ogg");
	v.speech_fallback = true;
	show_window("Voiceover example");
	int score = 156;
	v.speak("welcome|press space to hear your score");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		v.process();
		if (key_pressed(KEY_SPACE)) v.speak("score|" + score, true);
		if (key_pressed(KEY_F2)) {
			v.stop();
			v.passthrough = !v.passthrough;
			v.speak(v.passthrough ? "screen reader" : "recorded voice");
		}
	}
	v.speak_wait("goodbye", null, true);
}
```

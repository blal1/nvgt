# sound
The sound class of the legacy_sound plugin. It replaces the built-in class of the same name while the plugin is active.

`sound();`

## Loading
* `bool load(const string&in filename, pack@ packfile = sound_default_pack, bool allow_preloads = !system_is_mobile);`: load a file from a pack, or from disk if the pack is null, is not open or does not contain the file. An address that starts with http:// or ftp:// is loaded from the internet. If allow_preloads is true, the file is kept in memory so that it loads faster the next time.
* `bool load(string& data, uint size, const string&in preload_filename = "", bool legacy_encrypt = false);`: load a sound file that is stored in a string. The string must continue to exist while the sound is loaded.
* `bool load(sound_close_callback@, sound_length_callback@, sound_read_callback@, sound_seek_callback@, const string&in data, const string&in preload_filename = "");`: load a sound through functions of your own. The signatures are `void sound_close_callback(string data)`, `uint sound_length_callback(string data)`, `int sound_read_callback(string&out buffer, uint size, string data)` and `bool sound_seek_callback(uint offset, string data)`. The data argument is passed to each of them.
* `bool stream(const string&in filename, pack@ containing_pack = sound_default_pack);`: load a file without keeping it in memory for later.
* `bool load_url(const string&in url);`: load a sound from the internet.
* `bool push_memory(const string&in data, bool end_stream = false, int pcm_rate = 0, int pcm_channels = 0);`: add data to a sound that arrives in parts. Without a rate, the data must be that of a sound file, and the first part must have at least 768 bytes. With a rate and a number of channels, it is 32 bit floating point audio.
* `bool close();`: unload the sound.

## Playback
* `bool play(bool reset_loop_state = true);`, `bool play_looped();`, `bool play_wait();`, `bool pause();` and `bool stop();` work like those of the built-in class.
* `bool seek(float position);`: move to a position in milliseconds.
* `const bool active;`, `const bool playing;` and `const bool paused;`: the state of the sound.
* `const float length;` and `const float position;`: in milliseconds, or -1 if not available. The position is also -1 at the very beginning of a sound.
* `void set_length(float length = 0.0);`: set what the `length` property returns, in milliseconds, for sounds whose length can't be found out, such as those that arrive in parts. This doesn't change how long the sound plays. 0 returns to the real length, and negative values are ignored.
* `const string loaded_filename;`: the file that is loaded.

## Volume, pan and pitch
* `float volume;`: from -100 (silent) to 0 (full volume). Unlike in the built-in class, this is a percentage and not a number of decibels, so -50 is half of the original amplitude.
* `float pan;`: from -100 (left) to 100 (right). Values outside of this range are ignored.
* `float pitch;`: in percent, from 5 to 500, where 100 is the original pitch. Values outside of this range are ignored.
* `bool slide_volume(float volume, uint time);`, `bool slide_pan(float pan, uint time);` and `bool slide_pitch(float pitch, uint time);`: change the value gradually over a number of milliseconds.
* `const bool sliding;`, `const bool volume_sliding;`, `const bool pan_sliding;` and `const bool pitch_sliding;`: whether such a change is in progress.
* `const double pitch_lower_limit;`: the lowest pitch that can be set, which is 5, or 0 if no sound is loaded.

## Position, mixers and effects
* `set_position()`: see its own page.
* `void set_hrtf(bool enable = true);`: whether this sound uses HRTF when it is positioned.
* `bool set_mixer(mixer@ mixer = null);`: the mixer to play through, or null for the main output.
* `set_fx()`: see its own page.

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	show_window("Legacy sound");
	sound s;
	if (!s.load("music.ogg")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	s.volume = -30;
	s.play_looped();
	while (!key_pressed(KEY_ESCAPE)) wait(5);
	s.slide_volume(-100, 1000);
	while (s.volume_sliding) wait(5);
}
```

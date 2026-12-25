# Adaptive Music (adaptive_music.nvgt)
This include provides the `adaptive_music` class, for music that follows what happens in the game. The music consists of sections, such as one for exploring and one for fighting, and each section of layers, such as the melody and the drums, which are separate recordings that play at the same time. Sections change and layers come and go on a beat or a bar, so that the music never stumbles. For music that is simply played and repeated, `music_manager` from music.nvgt is easier.

## Example
```NVGT
#include "adaptive_music.nvgt"

void main() {
	show_window("Adaptive music");
	adaptive_music music;
	music_section@ calm = music.add_section("calm", 100); // 100 beats per minute.
	calm.add_layer("melody", "calm_melody.ogg");
	calm.add_layer("drums", "calm_drums.ogg", 0.5); // Only heard when the intensity is at least 0.5.
	music_section@ fight = music.add_section("fight", 140);
	fight.add_layer("all", "fight.ogg");
	music.play("calm");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.update();
		if (key_pressed(KEY_UP)) music.intensity = 1; // Danger is near, so the drums join at the next bar.
		if (key_pressed(KEY_DOWN)) music.intensity = 0;
		if (key_pressed(KEY_F)) music.play("fight");
		if (key_pressed(KEY_C)) music.play("calm", MUSIC_SECTION_END, 2000);
	}
}
```

## Preparing the recordings
* All layers of a section must have the same length, and start at the same moment.
* A section that repeats should be exactly a whole number of bars long. Formats such as ogg, opus, flac and wav keep the length exact, while mp3 adds a short silence.
* The first beat must be at the very start of the file.

## Timing
Where a function takes a `music_timing`, it is one of these:
* MUSIC_NOW: right away, that is within about a twentieth of a second.
* MUSIC_NEXT_BEAT: on the next beat.
* MUSIC_NEXT_BAR: at the start of the next bar.
* MUSIC_SECTION_END: when the section would repeat.

Changes of sections are prepared a fifth of a second in advance and are then exact, even if the game is busy at that moment. Layers and `on_beat` depend on `update()`, and so are as exact as you call it.

## adaptive_music
* `adaptive_music(audio_engine@ engine = sound_default_engine)`: creates the music in an engine.
* `music_section@ add_section(const string&in name, double bpm, uint beats_per_bar = 4)`: adds a section with its speed in beats per minute. Returns null if there is already one with this name or an argument is invalid.
* `music_section@ get_section(const string&in name)`: returns a section, or null if there is none with this name.
* `bool play(const string&in section, music_timing timing = MUSIC_NEXT_BAR, uint fade = 100)`: starts the music, or changes to another section. The old one fades out during that many milliseconds after the new one has started. Returns false if the section doesn't exist or has no layers. If you change your mind before it happens, call it again. If the section is still being loaded, the change waits for it.
* `void stop(music_timing timing = MUSIC_NOW, uint fade = 500)`: ends the music.
* `bool pause()` and `bool resume()`: halt everything and continue at the same place. Changes that are due are delayed as well.
* `void update()`: must be called in the main loop, at least 10 times a second.
* `bool play_sound(sound@ s, music_timing timing = MUSIC_NEXT_BEAT)`: starts a sound of yours in time with the music, such as a short fanfare when the player finds something. Returns false if the sound isn't loaded or belongs to another engine, or if the music is paused.
* `float intensity`: decides which layers are heard, 0 at first.
* `music_timing layer_timing`: when layers come in and leave after a change, MUSIC_NEXT_BAR at first.
* `uint layer_fade`: how long they take to do so, 500 milliseconds at first.
* `mixer@ output`: the mixer that everything plays through. Use it for the volume and effects. Don't change its pitch, as the beats wouldn't fit any more.
* `music_beat_callback@ on_beat`: a function that is called on every beat. The signature is `funcdef void music_beat_callback(adaptive_music@ music, uint bar, uint beat);`. Both numbers start at 1, and the bar starts over when the section repeats.
* `string current`: the name of the section that plays, or an empty string.
* `double beat`: the number of beats since the section has started, which continues to grow when it repeats. The part behind the decimal point tells how far the current beat is, which rhythm games can use to judge a key press.
* `bool playing` and `bool paused`: the state of the music.

## music_section
Sections are created by `adaptive_music::add_section()`.

* `music_layer@ add_layer(const string&in name, const string&in filename, float intensity = 0, float volume = FLOAT_MAX)`: loads a file as a layer that is heard when the intensity of the music is at least the given one. Returns null if the file can't be loaded or the name is already used.
* `music_layer@ add_layer(const string&in name, sound@ source, float intensity = 0, float volume = FLOAT_MAX)`: the same with a sound that you have loaded in the same engine. The sound then belongs to the music.
* `music_layer@ get_layer(const string&in name)`: returns a layer, or null if there is none with this name.
* `string name`, `double bpm` and `uint beats_per_bar`: the values that were given to `add_section()`.
* `music_layer@[] layers`: all layers, in the order in which they were added.
* `uint bars`: the length of the section, or 0 to use that of the first layer, rounded to whole beats.
* `bool looping`: whether the section repeats, true at first.
* `string next`: if the section doesn't repeat, the name of the one that follows. If it is empty, the music ends. For an introduction whose last notes are heard on top of what follows, set `bars` to the length without them.
* `bool ready` (read-only): whether all layers are loaded.
* `double length_in_beats` (read-only): the length of the section in beats, as decided by `bars` or the first layer. A section without layers counts as one bar.
* `double frames_per_beat` (read-only): the length of a beat in audio frames of the engine, to schedule something of your own with functions such as `sound::set_state_time`.

## music_layer
* `string name`: the name that was given to `add_layer()`.
* `bool enabled`: set this to false to silence the layer whatever the intensity is.
* `float volume`: how loud the layer is, in the units of the engine, so in decibels from -100 to 0 in the default one. If you don't pass it to `add_layer()`, it is the full volume.
* `float intensity`: see `add_layer()`.
* `sound@ source` and `mixer@ output`: the sound, and a mixer to which effects for only this layer can be added.

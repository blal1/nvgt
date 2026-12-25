# Audio and 3D Spatialization Tutorial

## Introduction
In an audio game, sound is how the player sees. This tutorial starts with playing one sound and ends with positioned sounds, mixers, effects, recording and synthesized sounds, in the order you are likely to need them.

Every program here is complete. Copy it into a file ending in `.nvgt` and run it. The programs use sounds that come with Windows, such as `C:/Windows/media/ding.wav`, so that you can try them without having to find sounds first. In your own game, replace these with the paths of your own files. WAV, OGG Vorbis, Opus, MP3 and FLAC files can be played.

### Sounds for the examples on other systems
macOS, Linux and phones don't have these files. Save the following script in the directory in which you try the examples, and run it once. It creates simple sounds with the same names. Then remove `C:/Windows/media/` from the paths in an example, so that it loads "ding.wav", for example. This works for the examples in the references too.

```NVGT
// make_example_sounds.nvgt: creates replacements for the sounds of Windows that the examples use.
bool make(const string& in name, string[] notes, int ms, int waveform, bool melody) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -14;
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], ms);
		if (melody) synth.rest_ms(ms); // Otherwise the next note begins at the same time.
	}
	return synth.write_wave_file(name);
}
void main() {
	bool ok = make("ding.wav", {"E6"}, 700, 3, true)
		and make("chimes.wav", {"G5", "E5", "C5"}, 300, 3, true)
		and make("chord.wav", {"C5", "E5", "G5"}, 900, 1, false)
		and make("tada.wav", {"C5", "C5", "G5"}, 250, 1, true)
		and make("Ring05.wav", {"C4", "E4", "G4", "E4", "C4", "E4", "G4", "E4", "F4", "A4", "C5", "A4", "G4", "B4", "D5", "B4"}, 350, 1, true)
		and make("Ring10.wav", {"A3", "C4", "E4", "C4", "A3", "C4", "E4", "C4"}, 500, 3, true);
	alert("Example sounds", ok ? "The files were created next to this script." : "The files could not be written.");
}
```

### What you should know
You should know the basics of the language, such as functions, loops and classes, before you begin. The reference pages for `sound`, `mixer`, `audio_engine` and the other classes named here list everything they can do.

## Playing one sound
A `sound` is an object that holds one piece of audio and plays it. Create it, load a file into it, and play it.

```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/tada.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	s.play_wait();
}
```

`load()` returns false if the file is missing or can't be decoded. Always check it while developing, because a sound that failed to load is simply silent, and a missing sound is hard to notice in a game full of them.

`play_wait()` plays the sound and waits for it to end. Nothing else in your script happens in the meantime, so it suits a logo or an introduction but not a game in progress.

## Playing while the game goes on
`play()` starts the sound and returns at once, and the sound carries on in the background. This is what you will use nearly all of the time. It also means that something must keep the program running, which in a game is the main loop.

```NVGT
void main() {
	show_window("Press space to play, escape to quit");
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			s.stop();
			s.play();
		}
	}
}
```

The call to `stop()` matters. Calling `play()` on a sound that is already playing does nothing, so without it, pressing space quickly would seem to miss some of your key presses. `stop()` also moves the sound back to its start.

A sound object can only play one copy of itself at a time. For sounds that should overlap, such as rapid gunfire, use a separate object for each, or `sound_play()`.

### Sounds you don't need to keep
`sound_play()` loads and plays a sound in one call, and frees it once it has finished. It returns a handle to the sound, or null if the file could not be loaded, which you can ignore if you don't need to control the sound.

```NVGT
void main() {
	show_window("Press space quickly, escape to quit");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) sound_play("C:/Windows/media/ding.wav"); // Each one overlaps the last.
	}
}
```

## Where the sound's variable lives
A sound stops when nothing refers to it any more. If you declare a sound inside a function and return from the function right after calling `play()`, the sound is destroyed before you can hear it. This surprises nearly everybody once.

Keep sounds that should outlive a function in global variables or in the objects they belong to, or play them with `sound_play()`, which looks after them for you.

## Volume, pan and pitch
Three properties change how a sound is heard:

* `volume` is in decibels. 0 is the original volume and -100 is silence.
* `pan` goes from -100 for fully left to 100 for fully right, with 0 in the center.
* `pitch` is a percentage. 100 is normal, 200 is twice as fast and an octave higher, and 50 is half as fast and an octave lower.

Decibels are not a percentage. Every 6 decibels down halves the amplitude of the sound, so -6 is half, -12 a quarter and -20 a tenth. Set a volume to -50 expecting half and you will hear almost nothing. The same is true of pan, where 20 is already far to the right.

```NVGT
void main() {
	show_window("Up and down for volume, left and right for pan, page up and down for pitch");
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	s.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP) && s.volume < 0) s.volume += 2;
		if (key_pressed(KEY_DOWN)) s.volume -= 2;
		if (key_pressed(KEY_LEFT)) s.pan -= 2;
		if (key_pressed(KEY_RIGHT)) s.pan += 2;
		if (key_pressed(KEY_PAGEUP)) s.pitch += 5;
		if (key_pressed(KEY_PAGEDOWN) && s.pitch > 10) s.pitch -= 5;
		if (key_pressed(KEY_SPACE)) screen_reader_speak("Volume " + round(s.volume, 0) + ", pan " + round(s.pan, 0) + ", pitch " + round(s.pitch, 0), true);
	}
}
```

A small random change of pitch keeps a sound that is heard often, such as a footstep, from becoming tiresome. For example, `s.pitch = random(95, 105);` before each `play()`.

These units belong to the default audio engine, which everything in this tutorial uses unless it says otherwise. An engine you create yourself uses plain multipliers instead, as described near the end.

## Looping, pausing and streaming
`play_looped()` repeats a sound until you stop it. `pause()` stops it without losing its position. To continue a looping sound, call `play_looped()` again, because `play()` turns looping off.

Music and long ambiences should be opened with `stream()` rather than `load()`. `load()` decodes the whole file into memory, which is right for a short sound that is played often. `stream()` decodes the file a little at a time as it plays, so even an hour of music needs very little memory. Everything else about the sound works the same way.

```NVGT
void main() {
	show_window("Press space to pause or resume, F to fade out, escape to quit");
	sound music;
	if (!music.stream("C:/Windows/media/Ring05.wav")) {
		alert("Error", "The music could not be opened.");
		return;
	}
	music.volume = -6;
	music.play_looped();
	music.set_fade(-100, 0, 1500); // Fade in.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			if (music.paused) music.play_looped();
			else music.pause();
		}
		if (key_pressed(KEY_F)) music.pause_fade(1500);
	}
}
```

`set_fade()` takes a starting volume, an ending volume and a length in milliseconds. A fade is applied on top of `volume`, so this one ends at the sound's own volume of -6 rather than at 0. Don't set `volume` to silence before fading in, or the sound will stay silent. `pause_fade()` fades out and then pauses, and the sound comes back at full strength when it is played again.

## Loading from a pack
Games are usually shipped with their sounds in a pack, which is one file containing many. Assign an open pack to `sound_default_pack`, and `load()`, `stream()` and `sound_play()` read from it instead of from the disk. The rest of your code doesn't change.

```NVGT
void main() {
	// Build a small pack. You would normally do this once, before releasing your game.
	pack_file builder;
	if (!builder.create("sounds.dat")) return;
	builder.add_file("C:/Windows/media/ding.wav", "ding.wav");
	builder.close();
	// This is the part that belongs in the game.
	pack_file sounds;
	if (!sounds.open("sounds.dat")) {
		alert("Error", "The game's sounds are missing.");
		return;
	}
	@sound_default_pack = sounds;
	sound s;
	if (s.load("ding.wav")) s.play_wait();
}
```

See the Pack Files and Security Tutorial for how to build and protect packs.

## Placing sounds around the player
Panning by hand works in a game with a single line to walk along, but NVGT can work out the pan and volume for you from positions. Two things have positions: each sound, and the listener, which stands for the player's ears.

Coordinates have three parts. x goes from left to right, y from back to front and z from down to up. The listener starts at 0, 0, 0 and faces along y, so `vector(5, 0, 0)` is 5 units to the right and `vector(0, 5, 0)` is 5 units ahead. A game on one line only needs x, and a game seen from above needs x and y.

Call `set_position_3d()` on a sound to place it, and `sound_set_listener_position()` whenever the player moves.

```NVGT
void main() {
	show_window("Walk with the arrow keys, escape to quit");
	sound bell;
	if (!bell.load("C:/Windows/media/Ring05.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	bell.set_position_3d(10, 10, 0);
	bell.play_looped();
	vector player;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		bool moved = true;
		if (key_pressed(KEY_LEFT)) player.x -= 1;
		else if (key_pressed(KEY_RIGHT)) player.x += 1;
		else if (key_pressed(KEY_UP)) player.y += 1;
		else if (key_pressed(KEY_DOWN)) player.y -= 1;
		else moved = false;
		if (moved) sound_set_listener_position(player);
		if (key_pressed(KEY_C)) screen_reader_speak(round(player.x, 0) + ", " + round(player.y, 0), true);
	}
}
```

If the sound moves instead of the player, call `set_position_3d()` again each time it does.

### How far a sound carries
With the default settings a sound is at a little under half its amplitude 10 units away, a fifth at 20, and silent at 50. Change this for each sound to suit the size of your world and the loudness of the thing making the sound:

* `rolloff` is how quickly it gets quieter. The default is 0.375, and larger numbers make it fade faster.
* `max_distance` is where it becomes silent, 50 by default.
* `min_distance` is how close you must be to hear it at full volume, 1 by default.

A sound can be too far away to hear without anything being wrong. When a positioned sound seems to be missing, check its distance with `get_distance_to_listener()` before looking for other causes.

### Turning
In a first person game the player also turns. Give the listener a direction, which is a vector pointing the way the player faces. The engine then works out that something ahead of you is on your left once you have turned right.

```NVGT
#include "rotation.nvgt" // For pi.

void main() {
	show_window("Left and right to turn, up to walk, escape to quit");
	sound bell;
	if (!bell.load("C:/Windows/media/Ring05.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	bell.set_position_3d(0, 10, 0);
	bell.play_looped();
	vector player;
	float degrees = 0; // 0 is north, along y, and 90 is east, along x.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) degrees -= 15;
		if (key_pressed(KEY_RIGHT)) degrees += 15;
		float radians = degrees * pi / 180;
		vector facing(sin(radians), cos(radians), 0);
		if (key_pressed(KEY_UP)) player += facing;
		sound_default_engine.set_listener_position(0, player);
		sound_default_engine.set_listener_direction(0, facing);
	}
}
```

The 0 is the number of the listener. An engine always has exactly one, so this is always 0.

## Hearing in front and behind with HRTF
Basic positioning only changes how loud each speaker is, so a sound 5 units ahead and one 5 units behind are identical. HRTF processing imitates how your head and ears change a sound depending on where it comes from, which lets the player tell front from back and above from below. It only works properly on headphones, so offer it as an option.

```NVGT
void main() {
	show_window("HRTF");
	bool hrtf = question("HRTF", "Are you wearing headphones?") == 1;
	set_sound_global_hrtf(hrtf); // Before any sound is positioned.
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) {
		alert("Error", "The sound could not be loaded.");
		return;
	}
	s.play_looped();
	float angle = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		angle += 0.005; // Circle around the listener.
		s.set_position_3d(sin(angle) * 8, cos(angle) * 8, 0);
	}
}
```

`set_sound_global_hrtf()` decides what sounds use when they are positioned for the first time. Sounds that already have a position keep what they had, so if the player changes this option in the middle of a game, also set the `hrtf` property of the sounds and mixers that exist.

Sounds very close to the listener are deliberately less directional, so test with sounds at least 5 units away.

## Mixers
A `mixer` combines sounds, and what you do to it happens to all of them. The first use is to give categories of sound their own volume.

```NVGT
mixer music_mixer, effects_mixer;

void main() {
	show_window("Up and down for music volume, space for an effect, escape to quit");
	sound music;
	if (!music.stream("C:/Windows/media/Ring05.wav")) return;
	music.set_mixer(music_mixer);
	music.play_looped();
	sound effect;
	if (!effect.load("C:/Windows/media/ding.wav")) return;
	effect.set_mixer(effects_mixer);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP) && music_mixer.volume < 0) music_mixer.volume += 2;
		if (key_pressed(KEY_DOWN)) music_mixer.volume -= 2;
		if (key_pressed(KEY_SPACE)) {
			effect.stop();
			effect.play();
		}
	}
}
```

Volumes in decibels add up, so a sound at -6 in a mixer at -10 is heard at -16. A mixer can be put into another mixer with `set_mixer()` too. The volume of the whole game is `sound_master_volume`.

If you set `sound_default_mixer`, every sound you create afterwards goes into that mixer by itself. `sound_play()` doesn't use it, but takes a mixer as an argument.

### One mixer for each object
The second use matters even more in a 3d game. A mixer can have a position, and every sound in it is then heard from there. Give each enemy, vehicle or door one mixer, move the mixer, and play all of the object's sounds through it. You then have one thing to move however many sounds the object makes, and NVGT has one thing to position rather than many.

```NVGT
class robot {
	vector position;
	mixer output;
	sound engine;
	robot(const vector&in start) {
		position = start;
		output.set_position_3d(position);
		if (engine.load("C:/Windows/media/Ring05.wav")) {
			engine.set_mixer(output);
			engine.volume = -8;
			engine.play_looped();
		}
	}
	void move(const vector&in amount) {
		position += amount;
		output.set_position_3d(position); // Moves the engine and any other sound that is playing.
	}
	void beep() {
		sound_play("C:/Windows/media/ding.wav", mix: output);
	}
}

void main() {
	show_window("Arrow keys move the robot, space makes it beep");
	robot r(vector(0, 5, 0));
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) r.move(vector(-1, 0, 0));
		if (key_pressed(KEY_RIGHT)) r.move(vector(1, 0, 0));
		if (key_pressed(KEY_UP)) r.move(vector(0, 1, 0));
		if (key_pressed(KEY_DOWN)) r.move(vector(0, -1, 0));
		if (key_pressed(KEY_SPACE)) r.beep();
	}
}
```

Position the mixer or the sounds in it, but not both, or the distance is applied twice.

### Sounds that fill an area
A river is not a point. Give a sound or mixer a shape, and it is heard from the nearest part of that shape, or all around the player when they are inside it.

```NVGT
void main() {
	show_window("Up and down to walk along the river, left and right to approach or leave it");
	sound river;
	if (!river.load("C:/Windows/media/Ring05.wav")) return;
	// From the position given below, 0 to the left, 4 to the right, 0 back, 100 forward, and flat.
	river.set_shape(sound_aabb_shape(0, 4, 0, 100, 0, 0));
	river.set_position_3d(10, 0, 0);
	river.play_looped();
	vector player;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) player.x -= 1;
		if (key_pressed(KEY_RIGHT)) player.x += 1;
		if (key_pressed(KEY_UP)) player.y += 1;
		if (key_pressed(KEY_DOWN)) player.y -= 1;
		sound_set_listener_position(player);
	}
}
```

## Effects
Effects are nodes that audio passes through. Every sound and mixer has an `effects_chain`, a list of effects applied in order. Add an effect to a sound to change only that sound, or to a mixer to change everything in it. A single filter on the mixer that holds the world's sounds is enough to put the player under water.

```NVGT
void main() {
	show_window("Space to dive or surface, escape to quit");
	mixer world;
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) return;
	s.set_mixer(world);
	s.play_looped();
	audio_low_pass_filter water(500, 4); // Removes what is above 500 hertz.
	bool under_water = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			under_water = !under_water;
			if (under_water) world.effects_chain.add_node(water);
			else world.effects_chain.remove_node(water);
		}
	}
}
```

These effects are available:

* `audio_low_pass_filter` and `audio_high_pass_filter` remove what is above or below a frequency.
* `audio_band_pass_filter` keeps only what is around a frequency, like a radio.
* `audio_notch_filter` removes a narrow band, and `audio_peak_filter` boosts or cuts one.
* `audio_low_shelf_filter` and `audio_high_shelf_filter` are bass and treble controls.
* `audio_delay_node` makes echoes.
* `audio_freeverb_node` and `audio_fdn_reverb_node` add reverb.
* `audio_stereo_width_node` narrows or widens stereo sound.
* `audio_pitch_shift_node` changes the pitch without the speed.
* `audio_compressor_node` makes loud parts quieter, keeps a mix from distorting, or lowers music while somebody speaks.

An effect can only be in one place at a time. To use the same settings on two mixers, create two effects.

### Reverb that follows distance
In a real room, something close is heard mostly directly and something far away mostly through the room's reverb. A `reverb3d` does this for any number of sounds with a single reverb effect.

```NVGT
void main() {
	audio_freeverb_node hall;
	hall.room_size = 0.8;
	reverb3d reverb(hall);
	mixer object;
	object.set_position_3d(0, 2, 0);
	@object.reverb3d = reverb;
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return;
	s.set_mixer(object);
	for (int distance = 2; distance <= 26; distance += 8) {
		object.set_position_3d(0, distance, 0);
		s.play_wait();
		wait(1500); // Let the reverb ring out.
	}
}
```

If you use an `audio_fdn_reverb_node` here, set its `dry` property to 0, because the sounds are already heard directly.

### Walls and rooms
NVGT can also work out from the walls of a `physics_world` how much of a sound is blocked and how the room responds. This is done by the `sound_environment` class of the nvgt_phonon plugin. The Physics Tutorial explains how to build the world.

```NVGT
#pragma plugin nvgt_phonon

void main() {
	show_window("Left and right to walk past the end of the wall, escape to quit");
	physics_world world;
	// A brick wall across the y axis. Box sizes are measured from the center, so this one is 10 wide.
	world.create_and_add_body(physics_box_shape_create(vector(5, 0.2, 2), 0.05, physics_material_get("brick")), vector(0, 3, 0), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	sound_environment environment;
	environment.set_raycaster(world);
	mixer@ source = environment.new_mixer();
	source.set_position_3d(0, 6, 0); // Behind the wall.
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) return;
	s.set_mixer(source);
	s.play_looped();
	vector player;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) player.x -= 1;
		if (key_pressed(KEY_RIGHT)) player.x += 1;
		sound_set_listener_position(player);
		environment.update(); // Needed every time around the loop.
	}
}
```

The reference pages of the plugin cover reflections, materials and baking reverb ahead of time.

## Playing from the internet
`stream_url()` plays a file or radio station from an HTTP or HTTPS address. The address must lead to the audio itself, not to a page about it.

```NVGT
void main() {
	show_window("Internet radio");
	string url = input_box("Internet radio", "Enter the address of a stream or sound file.");
	if (url.empty()) return;
	sound_netstream_timeout = 5000; // Give up after five seconds.
	sound radio;
	if (!radio.stream_url(url)) {
		alert("Error", "The stream could not be opened.");
		return;
	}
	radio.play();
	alert("Playing", "Press OK to stop.");
}
```

The script waits inside `stream_url()` until the server answers or the timeout passes, so don't call it in the middle of the action. A live station has no length and can't be seeked.

## Recording
A `microphone` records from an input device from the moment it is created. An encoder writes audio to a file, either as WAV with `audio_wav_encoder` or as the much smaller Opus with `audio_opus_encoder`. The easiest way to join them is to read from one and write to the other.

```NVGT
void main() {
	show_window("Recording for five seconds");
	if (sound_input_devices.length() == 0) {
		alert("Error", "There is no microphone.");
		return;
	}
	audio_wav_encoder recording;
	if (!recording.open("recording.wav", sound_default_engine.sample_rate, sound_default_engine.channels)) return;
	microphone mic;
	timer t;
	while (t.elapsed < 5000) {
		wait(20); // The microphone only holds a fraction of a second, so read often.
		recording.write(mic.read());
	}
	recording.close(); // The file is not complete until this is done.
	sound s;
	if (s.load("recording.wav")) s.play_wait();
}
```

The constructor of `microphone` throws an exception if the device can't be opened, for example when the user hasn't given permission. On Android you must ask for permission first, see the microphone page.

You can also record the game itself. An encoder passes on whatever goes through it, so it can sit between a mixer and the speakers.

```NVGT
void main() {
	mixer game;
	audio_opus_encoder recorder;
	if (!recorder.open("game.opus", sound_default_engine.sample_rate, sound_default_engine.channels)) return;
	recorder.attach_output_bus(0, sound_default_engine.endpoint, 0); // From the recorder to the speakers.
	game.internal_node_chain.set_endpoint(recorder); // From the mixer to the recorder.
	sound s;
	if (!s.load("C:/Windows/media/tada.wav")) return;
	s.set_mixer(game);
	s.play_wait();
	game.internal_node_chain.set_endpoint(sound_default_engine.endpoint);
	recorder.close();
	alert("Done", "The sound was recorded to game.opus.");
}
```

Everything that carries audio is a node, and nodes are joined by connecting the output of one to the input of another. For a sound or mixer, always do this through `internal_node_chain.set_endpoint()` as above. Calling `attach_output_bus()` on the sound or mixer itself bypasses its effects and its position.

## Making sounds from nothing
A `tone_synth` writes notes and tones, which is enough for menu beeps, alarms and simple tunes. Writing a note doesn't move forward in time, so notes written together form a chord. `rest()` moves forward.

```NVGT
void main() {
	tone_synth synth;
	synth.waveform_type = 3; // 1 is sawtooth, 2 square, 3 sine and 4 triangle.
	string[] melody = {"C5", "E5", "G5", "C6"};
	for (uint i = 0; i < melody.length(); i++) {
		synth.note_ms(melody[i], 150);
		synth.rest_ms(150);
	}
	synth.seek(0); // Back to the start, to add a low note under the melody.
	synth.waveform_type = 4;
	synth.volume = -6;
	synth.note_ms("C3", 600);
	sound@ fanfare = synth.write_wave_sound();
	if (fanfare !is null) fanfare.play_wait();
}
```

For complete control, calculate the samples yourself. A sample is a number from -1 to 1, and a sound is a list of them, such as 44100 for each second. This program makes a hit out of noise that dies away.

```NVGT
void main() {
	int rate = 44100;
	float[] samples(rate / 4); // A quarter of a second in mono.
	for (uint i = 0; i < samples.length(); i++) {
		float remaining = 1.0 - float(i) / samples.length();
		samples[i] = random(-1000, 1000) / 1000.0 * remaining * remaining * 0.5;
	}
	sound hit;
	if (!hit.load_pcm(samples, rate, 1)) return;
	hit.play_wait();
}
```

## Choosing the output device
`sound_output_devices` lists the names of the devices, and assigning an index in that list to `sound_output_device` switches to it. -1 is the system's default. Remember the device by its name in your settings, because its index can change when devices are plugged in.

```NVGT
void main() {
	string wanted = "Headphones"; // As saved in the game's settings.
	const string[]@ devices = sound_output_devices;
	for (uint i = 0; i < devices.length(); i++) {
		if (devices[i].find(wanted) > -1) {
			sound_output_device = i;
			break;
		}
	}
	int current = sound_output_device;
	if (current > -1) alert("Output device", "Sound is playing through " + devices[current] + ".");
}
```

## Rendering without speakers
An `audio_engine` is what mixes everything. You have used the default one all along. Create another one with the `AUDIO_ENGINE_NO_DEVICE` flag to produce audio faster than it plays, for example to apply an effect to a file and save the result.

```NVGT
void main() {
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 48000, 2);
	sound@ s = engine.sound(); // Not sound(), which always belongs to the default engine.
	if (!s.load("C:/Windows/media/tada.wav")) return;
	while (!s.load_complete) wait(1); // Otherwise the start would be silent.
	audio_low_pass_filter filter(800, 4, engine);
	s.effects_chain.add_node(filter);
	s.volume = 0.5; // Here this is a multiplier, so half.
	audio_wav_encoder encoder(engine);
	if (!encoder.open("muffled.wav", 48000, 2)) return;
	s.play();
	while (s.playing) encoder.write(engine.read(4800)); // A tenth of a second at a time.
	encoder.close();
	alert("Done", "muffled.wav was written.");
}
```

An engine you create measures volume as a multiplier from 0 to 1, pan from -1 to 1, and pitch as a multiplier where 1 is normal. Pass `AUDIO_ENGINE_PERCENTAGE_ATTRIBUTES` along with the other flags to use the default engine's units instead.

## When something can't be heard
Go through these in order:

1. Did `load()` or `stream()` return false? Check the path, and whether `sound_default_pack` is set when the file is on disk or the other way around.
2. Has the sound been destroyed because its variable went out of scope, or has the script ended?
3. Is the volume of the sound, its mixer or `sound_master_volume` too low? Remember that -50 is nearly silent.
4. Is the sound further from the listener than its `max_distance`? Has the listener been moved along with the player?
5. Was the sound already playing when you called `play()`?
6. Is its mixer stopped?

## Where to go next
The Audio Cookbook has complete solutions for common needs, such as footsteps, crossfades, muffling doors, reverb in different places and volume options. If you have no sound files yet, Making Sounds Without Files shows how to calculate your own.

The Pathfinder and Physics tutorials show how to move things through a world, and the User Interface and Accessibility Tutorial covers menus and speech. For the details of anything used here, read its reference page.

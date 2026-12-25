# Audio Cookbook
This page is a collection of answers to the question "how do I do this with sound?". Each recipe names a problem that audio games really have, gives a complete program that solves it, and explains why it works. The recipes don't depend on each other, so jump straight to the one you need.

If you have never played a sound with NVGT, read the Audio and 3D Spatialization Tutorial first. It explains the basics that are taken for granted here, such as decibels, mixers and positions.

## Before you start
Every program makes its own sounds from tones and noise, so all of them work without a single sound file. The function that does this, usually called `make_tone()` or `make_noise()`, is not part of the recipe. In your game, load files in its place:

```
sound s;
s.load("sounds/door.ogg");
```

The page called Making Sounds Without Files explains how such sounds are made, in case you want to keep some of them.

Three facts are used again and again:

* In the default audio engine, volume is in decibels. 0 is the original volume, every 6 decibels less halve the amplitude, and -100 is silence.
* A `sound` is also a `mixer`. Whatever is done to a mixer here, such as fading or positioning it, can be done to a single sound in the same way. Only a function or a variable that asks for a `mixer@` doesn't accept a `sound@`, so change its type if you want to use it with a sound.
* A sound stops when the last variable that refers to it is gone. That is why the recipes keep sounds in classes or arrays.

The programs show a window and wait for keys, and end with escape. In your own game the marked parts go into your main loop.

## Playing sounds reliably

### Notice missing sound files
**Problem:** a sound that can't be loaded is silent. In a game full of sounds, you may only find out when a player asks why the lava makes no noise.

```nvgt
bool load_or_buzz(sound@ s, const string&in filename) {
	if (s.load(filename)) return true;
	file_put_contents("missing_sounds.txt", filename + "\r\n", true); // True means append.
	tone_synth buzz;
	buzz.volume = -12;
	buzz.freq_ms(110, 400);
	s.load_pcm(buzz.write_samples(), buzz.sample_rate, buzz.channels);
	return false;
}

void main() {
	show_window("Press space to play a sound that is missing, escape to quit");
	sound lava;
	load_or_buzz(lava, "sounds/lava.ogg");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			lava.stop();
			lava.play();
		}
	}
}
```

**Why it works:** the missing sound is replaced by an ugly buzz, which you can't overlook while testing, and its name is added to a text file, which you can read after a test session. The game itself carries on, because the sound object holds real audio and can be played, positioned and looped like any other.

A message box would stop the game at every missing file, and would be a poor thing to show to a player. Before you release the game, remove the line that writes the file, since the folder that a game is installed in is often write protected.

### Use loose files while developing and a pack when released
**Problem:** a released game keeps its sounds in a pack, but building the pack again each time you change one sound is a nuisance.

```nvgt
bool load_game_sound(sound@ s, const string&in name) {
	if (file_exists("sounds/" + name)) return s.load("sounds/" + name, null); // Null means from disk.
	if (sound_default_pack is null) return false;
	return s.load(name);
}

void main() {
	// Create a pack with one sound in it. You would do this with a separate script before a release.
	tone_synth synth;
	synth.freq_ms(880, 300);
	synth.write_wave_file("bell_temporary.wav");
	pack_file builder;
	if (!builder.create("cookbook_sounds.dat")) return;
	builder.add_file("bell_temporary.wav", "bell.wav");
	builder.close();
	file_delete("bell_temporary.wav");

	// The game starts here.
	pack_file sounds;
	if (sounds.open("cookbook_sounds.dat")) @sound_default_pack = sounds;
	sound bell;
	if (!load_game_sound(bell, "bell.wav")) {
		alert("Error", "bell.wav is missing.");
		return;
	}
	bell.play_wait();
}
```

**Why it works:** all of the game's sounds go through one function, and only that function knows where they are. If a file exists in the `sounds` folder it wins, so you can try a new version of a sound by copying it there. When you release the game, leave the folder out and everything comes from the pack.

This also lets players replace sounds, which some games want and others don't. If yours doesn't, remove the first line of the function in the released version.

### Let a sound overlap itself
**Problem:** a machine gun fires faster than its sound ends. One sound object can only play once at a time, so each shot cuts off the last.

```nvgt
class overlapping_sound {
	sound@[] voices;
	uint next = 0;
	overlapping_sound(const int16[]@ samples, int rate, int channels, uint count) {
		for (uint i = 0; i < count; i++) {
			sound s;
			s.load_pcm(samples, rate, channels); // With a file, this would be s.load(filename).
			voices.insert_last(s);
		}
	}
	void play() {
		sound@ s = voices[next];
		s.stop(); // If all voices are busy, the oldest one is reused.
		s.pitch = random(96, 104);
		s.play();
		next = (next + 1) % voices.length();
	}
}

void main() {
	show_window("Hold space to fire, escape to quit");
	tone_synth synth;
	synth.set_edge_fades(1, 200);
	synth.volume = -12;
	synth.freq_bend_ms(600, -500, 250, 0, 100);
	overlapping_sound shot(synth.write_samples(), synth.sample_rate, synth.channels, 6);
	timer since_shot;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_down(KEY_SPACE) && since_shot.elapsed >= 90) {
			since_shot.restart();
			shot.play();
		}
	}
}
```

**Why it works:** there are six copies of the sound, used in turn. By the time the first copy is needed again, its shot is almost over, and cutting off a nearly silent tail isn't noticed. Six voices at one shot every 90 milliseconds are enough for a sound of about half a second.

Copies are cheap. Sounds that are loaded from the same file with `load()` share the decoded audio, so ten of them need hardly more memory than one.

For sounds that are only heard now and then, `sound_play()` is simpler, as it makes a new sound each time. A fixed number of voices has the advantage that a hundred monsters shooting at once can't make a hundred sounds.

### Play sounds one after another without stopping the game
**Problem:** a message is made of several recordings, such as "you have", "seven" and "coins". `play_wait()` would join them, but the game would freeze in the meantime.

```nvgt
class sound_queue {
	sound@[] waiting;
	sound@ current;
	uint overlap = 20; // Milliseconds.
	void add(sound@ s) {
		waiting.insert_last(s);
	}
	void clear() {
		waiting.resize(0);
		if (current !is null) current.stop();
	}
	bool get_busy() property {
		return waiting.length() > 0 || (current !is null && current.playing);
	}
	void update() { // Call this in the main loop.
		if (waiting.length() == 0) return;
		if (current !is null && current.playing && current.position + overlap < current.length) return;
		@current = waiting[0];
		waiting.remove_at(0);
		current.stop();
		current.play();
	}
}

sound@ make_tone(double frequency, int length) {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -8;
	synth.freq_ms(frequency, length);
	return synth.write_wave_sound();
}

void main() {
	show_window("Press space for a message, C to cancel it, escape to quit");
	sound@ first = make_tone(400, 300), second = make_tone(500, 300), third = make_tone(600, 500);
	sound_queue messages;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		messages.update();
		if (key_pressed(KEY_SPACE)) {
			messages.add(first);
			messages.add(second);
			messages.add(third);
		}
		if (key_pressed(KEY_C)) messages.clear();
	}
}
```

**Why it works:** `update()` only ever asks one short question, whether the current sound is about to end, and returns at once if it isn't. The next sound starts 20 milliseconds before the end of the one before it, which hides the bit of silence that most recordings have at their ends.

If the parts are spoken words and numbers, look at the `voiceover` include, which is a finished version of this with number reading and spelling.

### Let the player skip an introduction
**Problem:** a logo or a story is good to hear once and annoying the tenth time.

```nvgt
// Returns true if the sound was heard to its end.
bool play_skippable(sound@ s) {
	s.play();
	while (s.playing) {
		wait(5);
		if (key_pressed(KEY_RETURN) || key_pressed(KEY_ESCAPE) || key_pressed(KEY_SPACE)) {
			s.pause_fade(150);
			while (s.playing) wait(5);
			return false;
		}
	}
	return true;
}

void main() {
	show_window("Introduction");
	tone_synth synth;
	synth.waveform_type = 4;
	string[] melody = {"C4", "E4", "G4", "C5", "G4", "E4", "C4"};
	for (uint i = 0; i < melody.length(); i++) {
		synth.note_ms(melody[i], 500);
		synth.rest_ms(500);
	}
	sound@ story = synth.write_wave_sound();
	if (story is null) return;
	bool heard_all = play_skippable(story);
	screen_reader_speak(heard_all ? "The end" : "Skipped", false);
	wait(1000);
}
```

**Why it works:** the loop does what `play_wait()` does, but looks at the keyboard as well. The short fade before the pause avoids the click that is heard when a loud sound is cut off.

Accept several keys, because a player who doesn't know that skipping is possible tries the obvious ones. Say in the window title or in your manual that it can be done.

## Variation

### Footsteps that depend on the surface and never repeat
**Problem:** the player should hear what they are walking on, and the same recording over and over sounds like a machine.

```nvgt
class surface {
	string name;
	sound@[] steps;
	int last = -1;
	surface(const string&in name) { this.name = name; }
	void step() {
		int choice = steps.length() > 1 && last > -1 ? random(0, steps.length() - 2) : random(0, steps.length() - 1);
		if (steps.length() > 1 && last > -1 && choice >= last) choice++; // Skip the one that was played last.
		last = choice;
		sound@ s = steps[choice];
		s.stop();
		s.pitch = random(94, 106);
		s.volume = random(-4, 0);
		s.play();
	}
}

// A short burst of noise. The higher the brightness, from 0 to 1, the harder the ground.
sound@ make_step(double brightness, int length) {
	int rate = 44100;
	float[] samples(rate * length / 1000);
	double value = 0;
	for (uint i = 0; i < samples.length(); i++) {
		value += (random(-1000, 1000) / 1000.0 - value) * brightness;
		double remaining = 1.0 - double(i) / samples.length();
		samples[i] = value * remaining * remaining * remaining * 0.7;
	}
	sound s;
	s.load_pcm(samples, rate, 1);
	return s;
}

void main() {
	show_window("Hold the right arrow to walk, escape to quit");
	surface@[] ground = {surface("grass"), surface("wood"), surface("gravel")};
	for (int i = 0; i < 4; i++) { // Four recordings of each.
		ground[0].steps.insert_last(make_step(0.1, 160));
		ground[1].steps.insert_last(make_step(0.3, 90));
		ground[2].steps.insert_last(make_step(0.9, 220));
	}
	double x = 0, walked = 0;
	timer frame;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		double seconds = frame.elapsed / 1000.0;
		frame.restart();
		if (!key_down(KEY_RIGHT)) continue;
		double distance = 1.8 * seconds; // Units per second.
		x += distance;
		walked += distance;
		if (walked < 0.75) continue; // The length of one step.
		walked = 0;
		int tile = int(x / 6) % 3; // A new surface every 6 units.
		ground[tile].step();
	}
}
```

**Why it works:** three things together hide the repetition. There are several recordings, the same one is never chosen twice in a row, and each step has a slightly different pitch and volume. Choosing from one recording fewer and moving up by one if the last one or a later one was hit gives all of the others the same chance.

The steps are triggered by the distance walked, not by a timer. If the player later runs, crawls or wades through mud, only the speed changes and the footsteps follow by themselves.

Keep the pitch within a few percent. Beyond about 10 percent it no longer sounds like the same shoes.

### An ambience that doesn't sound like a loop
**Problem:** a recording of a forest that repeats every minute gives itself away with the same bird at the same moment.

```nvgt
class random_ambience {
	sound@[] sounds;
	int shortest = 1500, longest = 6000; // Milliseconds between two sounds.
	timer since_last;
	int next = 1000;
	void update() { // Call this in the main loop.
		if (since_last.elapsed < next) return;
		since_last.restart();
		next = random(shortest, longest);
		sound@ s = sounds[random(0, sounds.length() - 1)];
		if (s.playing) return;
		double angle = random(0, 359) * 3.14159265 / 180;
		double distance = random(5, 25);
		s.positioning = AUDIO_POSITIONING_RELATIVE; // Around the player, wherever they are.
		s.set_position_3d(sin(angle) * distance, cos(angle) * distance, 0);
		s.pitch = random(90, 110);
		s.play();
	}
}

sound@ make_chirp(double frequency, int bend) {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -6;
	for (int i = 0; i < 3; i++) {
		synth.freq_bend_ms(frequency, bend, 80, 10, 60);
		synth.rest_ms(130);
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Listen to the birds, escape to quit");
	random_ambience birds;
	birds.sounds.insert_last(make_chirp(3000, 700));
	birds.sounds.insert_last(make_chirp(2400, -500));
	birds.sounds.insert_last(make_chirp(3600, 300));
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		birds.update();
	}
}
```

**Why it works:** the time, the place, the pitch and the choice of the sound are all random, so the pattern never comes back. In a real game, play a quiet loop without anything striking in it underneath, such as wind, and use this for everything that stands out.

`AUDIO_POSITIONING_RELATIVE` makes the position count from the listener, so the birds are always around the player and you don't have to know where on the map that is.

## Volume

### Volume options for each kind of sound
**Problem:** players want to turn the music down without losing the footsteps, and they expect the game to remember it.

```nvgt
#include "settings.nvgt"

// 100 is full volume, and each time the percentage is halved, it sounds about half as loud.
float percent_to_volume(double percent) {
	if (percent <= 0) return -100;
	return 33.2 * log10(percent / 100);
}

class volume_option {
	string name;
	mixer output;
	int percent;
	volume_option(const string&in name) { this.name = name; }
	void set(int value) {
		percent = value < 0 ? 0 : value > 100 ? 100 : value;
		output.volume = percent_to_volume(percent);
	}
}

void main() {
	settings config;
	config.setup("nvgt_cookbook", "volume_example", false);
	volume_option@[] options = {volume_option("music"), volume_option("effects"), volume_option("speech")};
	sound@[] samples;
	for (uint i = 0; i < options.length(); i++) {
		options[i].set(int(config.read_number(options[i].name, 80))); // 80 if nothing was saved yet.
		tone_synth synth;
		synth.waveform_type = 3;
		synth.freq_ms(300 * (i + 1), 200);
		sound@ s = synth.write_wave_sound();
		s.set_mixer(options[i].output);
		samples.insert_last(s);
	}
	show_window("Up and down to choose, left and right to change, escape to quit");
	int index = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int change = 0;
		if (key_pressed(KEY_UP) && index > 0) index--;
		else if (key_pressed(KEY_DOWN) && index < int(options.length()) - 1) index++;
		else if (key_pressed(KEY_LEFT)) change = -10;
		else if (key_pressed(KEY_RIGHT)) change = 10;
		else continue;
		volume_option@ option = options[index];
		if (change != 0) {
			option.set(option.percent + change);
			config.write_number(option.name, option.percent);
		}
		screen_reader_speak(option.name + " " + option.percent + " percent", true);
		samples[index].stop();
		samples[index].play(); // Let the player hear the new volume.
	}
	config.close();
}
```

**Why it works:** each category has a mixer, and every sound is put into one of them with `set_mixer()`. The option only changes the volume of the mixer, so the volumes that you have chosen for single sounds stay in proportion.

Percentages are easier to understand than decibels, but they must be converted. Ears hear a sound as half as loud when it is about 10 decibels quieter, and the formula does just that: 50 percent is -10 decibels and 25 percent is -20. If you used the percentage as the volume directly, by subtracting 100 from it, 50 percent would be -50 decibels, which is nearly silent.

Give a sound example when the volume changes, in the category that is changed.

### Lower the music while somebody speaks
**Problem:** important speech is drowned by the music, but music that is always quiet is dull.

```nvgt
class ducker {
	mixer@ target;
	float amount = -14; // Decibels.
	uint hold = 400; // How long to wait after the last word.
	private bool ducked = false;
	private timer since_speech;
	ducker(mixer@ target) { @this.target = target; }
	void update(bool speaking) { // Call this in the main loop.
		if (speaking) {
			since_speech.restart();
			if (!ducked) target.set_fade(FLOAT_MAX, amount, 150);
			ducked = true;
		} else if (ducked && since_speech.elapsed >= hold) {
			target.set_fade(FLOAT_MAX, 0, 800);
			ducked = false;
		}
	}
}

sound@ make_melody(string[]@ notes, int length, int waveform) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Press space to speak, escape to quit");
	mixer music_mixer;
	sound@ music = make_melody({"C3", "G3", "E3", "G3"}, 400, 4);
	music.set_mixer(music_mixer);
	sound@ voice = make_melody({"A4", "B4", "A4", "F4", "A4"}, 250, 3); // Stands for a recording of speech.
	ducker music_ducker(music_mixer);
	music.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music_ducker.update(voice.playing);
		if (key_pressed(KEY_SPACE)) {
			voice.stop();
			voice.play();
		}
	}
}
```

**Why it works:** `set_fade()` works on top of the `volume` property. The volume that the player has chosen for the music is therefore never touched, and a fade to 0 always means "back to that volume". `FLOAT_MAX` as the starting volume means "from wherever the fade is now", so nothing jumps if somebody starts to speak while the music is still coming back.

The music goes down fast and comes back slowly, and only after a pause. Without the pause it would rise between two sentences, which draws attention to exactly what the player shouldn't notice.

With a `tts_voice`, pass its `speaking` property to `update()`. Many screen readers can't tell when they have finished, so for text sent to one, estimate the time from the length of the text instead, for example 60 milliseconds for each character.

### Let the engine lower the music by itself
**Problem:** many different things may speak, and you don't want to tell the music about each of them.

```nvgt
sound@ make_melody(string[]@ notes, int length, int waveform) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

mixer music, speech;
audio_compressor_node ducking(-40, 4, 30, 600); // Threshold, ratio, attack and release.
audio_splitter_node both;

void set_up_ducking() {
	ducking.use_sidechain = true;
	music.effects_chain.add_node(ducking);
	both.attach_output_bus(0, sound_default_engine.endpoint, 0); // The speech is heard,
	both.attach_output_bus(1, ducking, 1); // and measured by the compressor.
	speech.internal_node_chain.set_endpoint(both);
}

void main() {
	show_window("Press space to speak, escape to quit");
	set_up_ducking();
	sound@ song = make_melody({"C3", "G3", "E3", "G3"}, 400, 4);
	song.set_mixer(music);
	song.play_looped();
	sound@ voice = make_melody({"A4", "B4", "A4", "F4", "A4"}, 250, 3);
	voice.set_mixer(speech);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			voice.stop();
			voice.play();
		}
	}
}
```

**Why it works:** a compressor lowers audio when something is loud. Normally it listens to the audio that it lowers. With `use_sidechain`, it listens to its second input instead, and here that is the mixer for speech. Everything that plays through that mixer now lowers the music, and louder speech lowers it more.

The splitter is needed because an output can only be connected to one place, and the speech must go to two. The route of a mixer is changed with `internal_node_chain.set_endpoint()`, which keeps its effects and position working.

Compared with the recipe before this one, there is nothing to update in the main loop. On the other hand, it only works for audio that plays through NVGT, so it can't hear a screen reader.

### Keep many loud sounds from distorting
**Problem:** a single explosion sounds fine, but ten at once crackle.

```nvgt
mixer everything;
audio_compressor_node limiter(-1, 1000, 0, 100);

sound@ make_boom() {
	tone_synth synth;
	synth.waveform_type = 2;
	synth.set_edge_fades(1, 700);
	synth.freq_bend_ms(200, -150, 800, 0, 600);
	return synth.write_wave_sound();
}

void main() {
	show_window("Press space for ten explosions, L to switch the limiter, escape to quit");
	everything.effects_chain.add_node(limiter);
	@sound_default_mixer = everything; // New sounds go there by themselves.
	sound@[] booms;
	for (int i = 0; i < 10; i++) {
		booms.insert_last(make_boom());
		booms[i].set_mixer(everything); // Sounds made by a tone_synth don't use the default mixer.
	}
	bool limiting = true;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			for (uint i = 0; i < booms.length(); i++) {
				booms[i].stop();
				booms[i].pitch = random(80, 120);
				booms[i].play();
			}
		}
		if (key_pressed(KEY_L)) {
			limiting = !limiting;
			if (limiting) everything.effects_chain.add_node(limiter);
			else everything.effects_chain.remove_node(limiter);
			screen_reader_speak(limiting ? "limiter on" : "limiter off", true);
		}
	}
	@sound_default_mixer = null;
}
```

**Why it works:** the speakers can't play anything beyond a certain level, and whatever goes over it is cut off, which is the crackling. A compressor with a huge ratio and no attack time is a limiter: it turns everything down for the moment in which the sum would be louder than the threshold, here 1 decibel below the maximum.

The limiter must be the last thing that all sounds pass through. If you have mixers for music, effects and speech, put those three into `everything` with `set_mixer()`.

A limiter is a safety net. If it works all the time, the game sounds flat, so lower your sounds until it only acts in extreme moments. You can watch it with its `gain_reduction` property.

### Give recordings from different sources the same loudness
**Problem:** sounds collected from many places have very different levels, and setting each by ear takes forever.

```nvgt
// How many decibels to add to a file so that its average level becomes the wanted one.
float suggest_volume(const string&in filename, float wanted = -20) {
	audio_decoder decoder;
	if (!decoder.open(filename)) return 0;
	double sum = 0, loudest = 0;
	uint64 count = 0;
	while (true) {
		float[]@ samples = decoder.read(4096);
		if (samples.length() == 0) break;
		for (uint i = 0; i < samples.length(); i++) {
			double level = abs(samples[i]);
			sum += level * level;
			if (level > loudest) loudest = level;
		}
		count += samples.length();
	}
	if (loudest == 0) return 0; // Nothing but silence.
	double average = 10 * log10(sum / count);
	double change = wanted - average, room = -20 * log10(loudest);
	return change > room ? room : change; // Never so loud that it distorts.
}

void main() {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -30;
	synth.freq_ms(440, 500);
	synth.write_wave_file("quiet.wav");
	synth.reset();
	synth.waveform_type = 3;
	synth.freq_ms(550, 500);
	synth.write_wave_file("loud.wav");
	string[] files = {"quiet.wav", "loud.wav"};
	string report;
	for (uint i = 0; i < files.length(); i++) {
		float change = suggest_volume(files[i]);
		report += files[i] + ": " + round(change, 1) + " decibels\r\n";
		sound s;
		if (!s.load(files[i])) continue;
		s.volume = change;
		s.play_wait();
		s.close();
		file_delete(files[i]);
	}
	alert("Suggested volumes", report);
}
```

**Why it works:** the decoder hands the samples of the file to the script without playing them. The root of the average of their squares is a much better measure of loudness than the loudest single sample, because a click can be high but isn't loud. Working with the average of the squares and 10 times the logarithm gives the same decibels without taking the root.

Run this once during development and write the results into a table, rather than each time the game starts. Measure sounds of the same kind against each other. A footstep should not be as loud as an explosion, so give each kind its own wanted level.

## Music

### Fade from one piece of music to another
**Problem:** the music should change without a cut, even if the player changes their mind in the middle of the fade.

```nvgt
class crossfader {
	mixer output;
	uint length = 1500; // Milliseconds.
	private sound@ current;
	private sound@[] leaving;
	void change_to(sound@ s) {
		if (s is current) return;
		if (current !is null) {
			current.pause_fade(length);
			leaving.insert_last(current); // It must be kept until it is silent.
		}
		@current = s;
		if (s is null) return;
		int index = leaving.find_by_ref(s);
		if (index > -1) leaving.remove_at(index); // It was on its way out, so it comes back from there.
		s.set_mixer(output);
		if (s.playing) s.set_fade(FLOAT_MAX, 0, length);
		else s.set_fade(-100, 0, length);
		s.play_looped();
	}
	void update() { // Call this in the main loop.
		for (int i = int(leaving.length()) - 1; i >= 0; i--) {
			if (!leaving[i].playing) leaving.remove_at(i);
		}
	}
}

sound@ make_drone(string[]@ notes) {
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -14;
	for (uint i = 0; i < notes.length(); i++) synth.note_ms(notes[i], 4000);
	return synth.write_wave_sound();
}

void main() {
	show_window("1 and 2 for music, 0 for silence, escape to quit");
	sound@ calm = make_drone({"C3", "E3", "G3"}), danger = make_drone({"C3", "D#3", "F#3"});
	crossfader music;
	music.change_to(calm);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.update();
		if (key_pressed(KEY_1)) music.change_to(calm);
		if (key_pressed(KEY_2)) music.change_to(danger);
		if (key_pressed(KEY_0)) music.change_to(null);
	}
}
```

**Why it works:** `pause_fade()` fades out and pauses at the end, so the old music continues from the same place when it returns. The `leaving` list keeps the old sound alive while it fades. Without it, the sound would be destroyed at once if nothing else in the game referred to it, and the music would stop with a cut.

If you use files, open them with `stream()`. The include `music.nvgt` offers a ready made `music_manager` with introductions, loops and fades. Use the class here if you want full control or both pieces at the same time.

### Play an introduction once and then loop
**Problem:** a piece begins with two bars that should not be heard again when it repeats, and all of it is in one file.

```nvgt
sound@ make_song() {
	tone_synth synth;
	synth.waveform_type = 4;
	string[] notes = {"C5", "G4", "C5", "D5", /* Now the part that repeats. */ "C4", "E4", "G4", "E4", "F4", "A4", "G4", "D4"};
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], 250);
		synth.rest_ms(250);
	}
	return synth.write_wave_sound();
}

void play_with_introduction(sound@ s, uint introduction_ms) {
	while (!s.load_complete) wait(1); // The exact length must be known.
	uint64 start = uint64(introduction_ms) * s.datasource.sample_rate / 1000;
	s.datasource.set_loop_point(start, s.length_in_frames);
	s.play_looped();
}

void main() {
	show_window("Escape to quit");
	sound@ song = make_song();
	play_with_introduction(song, 1000); // The first 4 notes of a quarter second each.
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```

**Why it works:** the loop point belongs to the data source of the sound, which is the thing that delivers the samples. When the end is reached, the source goes back to the loop point rather than to the start, in the middle of a block of audio if need be, so there is no gap.

Use the sample rate of the data source and not a fixed number, since a sound that was loaded may have been converted to the rate of the engine. Find the exact moment of the loop in an audio editor, and use wav, ogg, opus or flac files, because mp3 adds a short silence.

If the introduction is a file of its own, `music_manager` does the job with its `intro` option.

### Change the music with the area
**Problem:** each area has its music, but walking between two areas with the same music must not restart it, and running back and forth must not confuse it.

```nvgt
#include "music.nvgt"

class area_music {
	music_manager manager;
	private string wanted;
	void set(const string&in track) {
		if (track == wanted) return;
		wanted = track;
		if (track == "") manager.stop(1000);
		else manager.play(track);
	}
	void update() { manager.loop(); } // Call this in the main loop.
}

// Makes a chord for each name so that the example needs no files. Leave this function out if you have some.
sound@ load_music(sound@ s, string filename) {
	string[] notes = {"C3", "G3"};
	notes.insert_last(filename == "cave.ogg" ? "D#4" : "E4");
	tone_synth synth;
	synth.volume = -14;
	for (uint i = 0; i < notes.length(); i++) synth.note_ms(notes[i], 3000);
	return s.load_pcm(synth.write_samples(), synth.sample_rate, synth.channels) ? s : null;
}

void main() {
	show_window("Left and right to walk, escape to quit");
	string[] areas = {"meadow", "forest", "cave", "abyss"};
	string[] tracks = {"forest.ogg", "forest.ogg", "cave.ogg", ""};
	area_music music;
	music.manager.set_load_callback(load_music);
	int x = 0;
	music.set(tracks[x]);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		music.update();
		if (key_pressed(KEY_LEFT) && x > 0) x--;
		else if (key_pressed(KEY_RIGHT) && x < 3) x++;
		else continue;
		music.set(tracks[x]);
		screen_reader_speak(areas[x], true);
	}
	music.manager.stop(500, true);
}
```

**Why it works:** the class remembers which track was asked for last. It is tempting to compare with `playing_filename` instead, but that is still the old track while a change is on its way. A player who steps into the cave and out again at once would then be left in the forest with the music of the cave.

By default the manager streams files from `sound_default_pack` or from disk, so with real music you only need the class and `set()`.

### Play sounds exactly on the beat
**Problem:** a rhythm made with `wait()` or a timer stumbles, because a script is never exactly on time.

```nvgt
sound@ make_click(double frequency) {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.set_edge_fades(1, 40);
	synth.freq_ms(frequency, 50);
	return synth.write_wave_sound();
}

class metronome {
	double beats_per_minute;
	sound@[] clicks;
	private uint64 start;
	private uint64 scheduled = 0; // How many beats have been given to the engine.
	metronome(double beats_per_minute) {
		this.beats_per_minute = beats_per_minute;
		for (int i = 0; i < 4; i++) clicks.insert_last(make_click(i == 0 ? 1500 : 1000));
		start = sound_default_engine.time_in_milliseconds + 200;
	}
	void update() { // Call this in the main loop.
		uint64 due = start + uint64(scheduled * 60000 / beats_per_minute);
		if (sound_default_engine.time_in_milliseconds + 150 < due) return;
		sound@ click = clicks[scheduled % clicks.length()];
		click.stop();
		click.start_time = due;
		click.play();
		scheduled++;
	}
}

void main() {
	show_window("Metronome, escape to quit");
	metronome m(110);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		m.update();
	}
}
```

**Why it works:** the script decides early and the engine acts exactly. About 150 milliseconds before a beat, the sound is told at which time on the engine's own clock it must start. If the game is busy for 50 milliseconds, nobody hears it.

Each beat is calculated from the start, not from the beat before it. Adding up rounded lengths would slowly drift away from the music.

For music that changes on the beat, see the Adaptive Music include, which works in this way.

## Pausing and time

### Pause the game's sounds but not the menu
**Problem:** in the pause menu, the monsters should be quiet and continue later from exactly where they were, but the menu needs sounds too.

```nvgt
mixer game_sounds, menu_sounds;

sound@ make_melody(string[]@ notes, int length, int waveform) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("P to pause or continue, space for a menu sound, escape to quit");
	sound@ monster = make_melody({"C3", "C#3", "D3", "D#3", "E3", "D#3", "D3", "C#3"}, 300, 1);
	monster.set_mixer(game_sounds);
	monster.play_looped();
	sound@ click = make_melody({"C6"}, 60, 3);
	click.set_mixer(menu_sounds);
	bool paused = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_P)) {
			paused = !paused;
			if (paused) game_sounds.stop();
			else game_sounds.play();
		}
		if (key_pressed(KEY_SPACE)) {
			click.stop();
			click.play();
		}
	}
}
```

**Why it works:** a stopped mixer no longer asks its sounds for audio, so they stand still, whether they are loops, single sounds or fades in progress. When the mixer plays again, all of them continue from where they were. You don't need to know which sounds were playing.

There are two things to remember. `playing` stays true for a sound in a stopped mixer, so don't wait for such a sound to end while the game is paused. And the mixer only holds what you put into it, so give it to `sound_play()` as its `mix` argument for everything that belongs to the game world.

The timers of your game don't stop by themselves. Pause those as well, or a bomb goes off as soon as the menu is closed.

### Slow motion
**Problem:** for a special ability, the world slows down, and its sounds should too.

```nvgt
class time_warp {
	mixer world;
	double speed = 1, wanted = 1;
	private timer frame;
	void update() { // Call this in the main loop.
		double step = frame.elapsed / 500.0; // From normal to stopped in half a second.
		frame.restart();
		if (speed == wanted) return;
		if (speed < wanted) speed = speed + step > wanted ? wanted : speed + step;
		else speed = speed - step < wanted ? wanted : speed - step;
		world.pitch = speed * 100;
	}
}

void main() {
	show_window("Hold space for slow motion, escape to quit");
	time_warp warp;
	tone_synth synth;
	synth.waveform_type = 2;
	synth.volume = -14;
	for (int i = 0; i < 8; i++) {
		synth.freq_ms(300 + i * 60, 60);
		synth.rest_ms(125);
	}
	sound@ machine = synth.write_wave_sound();
	machine.set_mixer(warp.world);
	machine.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		warp.wanted = key_down(KEY_SPACE) ? 0.4 : 1.0;
		warp.update();
	}
}
```

**Why it works:** the pitch of a mixer multiplies the pitch of everything in it, and changes the speed along with it, just like a tape that runs slower. The change takes a moment instead of jumping, which is what makes the effect recognizable.

Multiply the movement of your objects by the same `speed`, so that sight and sound of the world stay together. The speed must never become 0, since a pitch of 0 is ignored. To stop time completely, stop the mixer.

## Sounds in the world

### A sound that follows a moving object
**Problem:** a car drives past. Its engine and its horn should move with it, and the pitch should fall as it passes.

```nvgt
class car {
	vector position, velocity;
	mixer output;
	sound@ motor, horn;
	timer frame;
	car(const vector&in position, const vector&in velocity) {
		this.position = position;
		this.velocity = velocity;
		output.set_position_3d(position);
		output.max_distance = 80;
		output.doppler_factor = 3; // Exaggerated, as real cars in games are slow.
		output.set_velocity(velocity);
		@motor = make_tone(90, 1000, 1);
		motor.set_mixer(output);
		motor.play_looped();
		@horn = make_tone(420, 500, 2);
		horn.set_mixer(output);
	}
	void update() { // Call this in the main loop.
		position += velocity * (frame.elapsed / 1000.0);
		frame.restart();
		output.set_position_3d(position); // Moves both sounds.
	}
}

sound@ make_tone(double frequency, int length, int waveform) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	synth.set_edge_fades(0, 0); // So that the motor can be looped without a dip.
	synth.freq_ms(frequency, length);
	return synth.write_wave_sound();
}

void main() {
	show_window("Space for the horn, escape to quit");
	car c(vector(-60, 4, 0), vector(20, 0, 0));
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		c.update();
		if (key_pressed(KEY_SPACE)) {
			c.horn.stop();
			c.horn.play();
		}
		if (c.position.x > 60) c.position.x = -60;
	}
}
```

**Why it works:** the object owns a mixer, and only the mixer has a position. One call moves every sound of the object, also those that start later, and the engine positions one thing instead of many.

The falling pitch is the doppler effect. The engine can't guess it from the positions, so you tell it the velocity, in units per second, whenever it changes. If the player moves fast as well, also call `set_listener_velocity()` on `sound_default_engine`.

### Tell what is in front and what is behind
**Problem:** without headphones, or in a game without HRTF, a sound in front and one behind are exactly the same.

```nvgt
// Call this whenever the sound or the player moves. The facing is a vector of any length.
void place_sound(sound@ s, const vector&in position, const vector&in player, const vector&in facing) {
	s.set_position_3d(position);
	vector offset = position - player;
	double distance = sqrt(offset.x * offset.x + offset.y * offset.y);
	double length = sqrt(facing.x * facing.x + facing.y * facing.y);
	if (distance < 0.01 || length == 0) {
		s.pitch = 100;
		return;
	}
	double ahead = (offset.x * facing.x + offset.y * facing.y) / (distance * length); // 1 is straight ahead, -1 straight behind.
	s.pitch = ahead >= 0 ? 100 : 100 + 15 * ahead;
}

void main() {
	show_window("Up and down to walk past the bell, escape to quit");
	tone_synth synth;
	synth.waveform_type = 3;
	synth.set_edge_fades(2, 400);
	synth.freq_ms(700, 500);
	sound@ bell = synth.write_wave_sound();
	bell.play_looped();
	vector player, bell_position(2, 6, 0), facing(0, 1, 0);
	place_sound(bell, bell_position, player, facing);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP)) player.y += 1;
		else if (key_pressed(KEY_DOWN)) player.y -= 1;
		else continue;
		sound_set_listener_position(player);
		place_sound(bell, bell_position, player, facing);
		screen_reader_speak(round(player.y, 0), true);
	}
}
```

**Why it works:** things behind the player are up to 15 percent lower. This is a convention that many audio games use, and players learn it within a minute. The number `ahead` comes from the dot product of the two directions, which is large if they agree, 0 if they are at right angles and negative if they are opposed.

The change grows slowly with the angle, so a sound that is just a little behind the shoulder is only a little lower. Explain the convention in the manual of your game, and switch it off when the player turns on HRTF, which gives the same information in a natural way.

### Guide the player to a target
**Problem:** the player must find the exit or aim at something, and needs to know both the direction and the distance.

```nvgt
class beacon {
	vector position;
	sound@ near_beep, aligned_beep;
	private timer since_beep;
	beacon(const vector&in position) {
		this.position = position;
		@near_beep = make_beep(600);
		@aligned_beep = make_beep(900);
	}
	void update(const vector&in player) { // Call this in the main loop.
		double dx = position.x - player.x, dy = position.y - player.y;
		double distance = sqrt(dx * dx + dy * dy);
		if (distance < 1) return; // Arrived.
		uint interval = uint(clamp(distance * 40, 120, 1200)); // Milliseconds.
		if (since_beep.elapsed < interval) return;
		since_beep.restart();
		sound@ s = abs(dx) < 1 ? aligned_beep : near_beep;
		s.stop();
		s.pan = clamp(dx * 2, -30, 30);
		s.play();
	}
}

sound@ make_beep(double frequency) {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -6;
	synth.freq_ms(frequency, 70);
	return synth.write_wave_sound();
}

void main() {
	show_window("Find the beacon with the arrow keys, escape to quit");
	vector player;
	beacon b(vector(random(-15, 15), random(5, 20), 0));
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) player.x -= 1;
		if (key_pressed(KEY_RIGHT)) player.x += 1;
		if (key_pressed(KEY_UP)) player.y += 1;
		if (key_pressed(KEY_DOWN)) player.y -= 1;
		b.update(player);
		if (player == b.position) {
			screen_reader_speak("You found it!", true);
			wait(1500);
			break;
		}
	}
}
```

**Why it works:** each question has its own answer. The pan says left or right, the higher tone says that the target is exactly in line, and the speed of the beeps says how far it is. A volume that falls with distance would be a poor guide here, because it is hard to judge and makes a distant target inaudible, just when the help is needed most.

The pan is limited to 30, where the other side is already almost silent, as pan works like decibels in the default engine.

### Hundreds of looping sounds on a large map
**Problem:** a map with hundreds of torches and machines wastes processing power on sounds that nobody can hear.

```nvgt
class map_loop {
	vector position;
	sound@ source;
	float range = 30;
	map_loop(sound@ source, const vector&in position) {
		@this.source = source;
		this.position = position;
		source.set_position_3d(position);
		source.max_distance = range;
	}
	void update(const vector&in player) { // Call this when the player has moved.
		double dx = position.x - player.x, dy = position.y - player.y, dz = position.z - player.z;
		double distance = sqrt(dx * dx + dy * dy + dz * dz);
		if (!source.playing && distance < range) {
			if (source.length > 0) source.seek(random(0, int(source.length) - 1)); // So that equal sounds aren't in step.
			source.play_looped();
		} else if (source.playing && distance > range + 3) source.pause();
	}
}

void main() {
	show_window("Left and right to walk, escape to quit");
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -8;
	synth.set_edge_fades(100, 100);
	synth.freq_ms(220, 400);
	synth.rest_ms(700);
	int16[]@ samples = synth.write_samples();
	map_loop@[] loops;
	for (int i = 0; i < 100; i++) {
		sound s;
		s.load_pcm(samples, synth.sample_rate, synth.channels);
		loops.insert_last(map_loop(s, vector(i * 20, 3, 0)));
	}
	vector player;
	for (uint i = 0; i < loops.length(); i++) loops[i].update(player);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_RIGHT)) player.x += 1;
		else if (key_pressed(KEY_LEFT)) player.x -= 1;
		else continue;
		sound_set_listener_position(player);
		int playing = 0;
		for (uint i = 0; i < loops.length(); i++) {
			loops[i].update(player);
			if (loops[i].source.playing) playing++;
		}
		screen_reader_speak(round(player.x, 0) + ", " + playing + " playing", true);
	}
}
```

**Why it works:** beyond `max_distance` a sound is silent but still processed. Pausing it there saves the work, and since it is silent at that moment, nobody hears it happen.

It starts within 30 units but only pauses beyond 33. With the same number for both, a player standing right at the edge would make it start and stop all the time. The `seek()` to a random place keeps equal loops from playing in unison, which would sound like one strange loud sound.

## Places and materials

### A door that muffles what is behind it
**Problem:** the music of a tavern should be dull and quiet through the closed door and open up when somebody opens it.

```nvgt
class muffling_door {
	mixer room; // Put everything that is behind the door into this.
	bool open = false;
	private double openness = 0; // 0 is closed, 1 is open.
	private audio_low_pass_filter filter(500, 2);
	private timer frame;
	muffling_door() {
		room.effects_chain.add_node(filter);
		apply();
	}
	void update() { // Call this in the main loop.
		double step = frame.elapsed / 400.0; // It takes 0.4 seconds to open.
		frame.restart();
		double wanted = open ? 1 : 0;
		if (openness == wanted) return;
		openness = open ? openness + step : openness - step;
		openness = clamp(openness, 0, 1);
		apply();
	}
	private void apply() {
		filter.cutoff_frequency = 500 * pow(40, openness); // From 500 to 20000 hertz.
		room.volume = -10 * (1 - openness);
	}
}

sound@ make_melody(string[]@ notes, int length, int waveform) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Space to open or close the door, escape to quit");
	muffling_door door;
	sound@ song = make_melody({"C4", "E4", "G4", "E4", "D4", "F4", "A4", "F4"}, 200, 1);
	song.set_mixer(door.room);
	song.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		door.update();
		if (key_pressed(KEY_SPACE)) door.open = !door.open;
	}
}
```

**Why it works:** walls and doors stop high frequencies much more than low ones, so a low pass filter is more convincing than turning down the volume alone. The filter sits on the mixer of the room, so it doesn't matter how many sounds there are.

The cutoff frequency is multiplied rather than added to as the door moves. Pitch works that way too, each octave being twice the one below, so this makes the change sound even. In steps of equal hertz, nearly everything would happen in the first moment.

For a whole building, let the game find out how many walls are between the player and each room and choose the cutoff from that. The nvgt_phonon plugin can also calculate it from real walls.

### A different reverb in each place
**Problem:** a cave should ring for seconds, a small room hardly at all, and the change must not click.

```nvgt
class acoustics {
	audio_fdn_reverb_node room;
	reverb3d@ reverb;
	acoustics() {
		room.dry = 0; // The sounds are heard directly already.
		@reverb = reverb3d(room);
	}
	// Size is the time between reflections and ring how long the reverb lasts, both in seconds. Brightness is from 0 to 1 and the volume in decibels.
	void set(float size, float ring, float brightness, float volume) {
		room.mean_free_path = size;
		room.t60 = ring;
		room.hf_rolloff = brightness;
		room.input_lowpass = 1000 + brightness * 7000;
		reverb.mixer.set_fade(FLOAT_MAX, volume, 300);
	}
}

void main() {
	show_window("1 for outdoors, 2 for a small room, 3 for a cave, space for a sound, escape to quit");
	acoustics place;
	tone_synth synth;
	synth.set_edge_fades(1, 60);
	synth.freq_ms(300, 80);
	sound@ knock = synth.write_wave_sound();
	mixer object;
	object.set_position_3d(1, 4, 0);
	@object.reverb3d = place.reverb;
	knock.set_mixer(object);
	place.set(0.05, 0.5, 0.5, -100);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) place.set(0.05, 0.5, 0.5, -100); // Open air sends nothing back.
		if (key_pressed(KEY_2)) place.set(0.015, 0.5, 0.4, 3);
		if (key_pressed(KEY_3)) place.set(0.08, 4, 0.7, 0);
		if (key_pressed(KEY_SPACE)) {
			knock.stop();
			knock.play();
		}
	}
}
```

**Why it works:** there is one reverb for the whole world, and each object is sent to it through its `reverb3d` property. The listener is always in one place, so changing the properties of that one reverb is enough, and hundreds of sounds cost no more than one.

The properties of `audio_fdn_reverb_node` move to new values smoothly, and the volume is faded with the mixer that the `reverb3d` has made. When the player walks out of the cave, its last echo fades within a third of a second instead of being cut off.

Don't send the sounds of menus and speech to the reverb. They aren't part of the world and must stay clear.

### A voice over the radio
**Problem:** a message should sound as if it came from a small radio.

```nvgt
class radio {
	mixer output;
	private sound@ hiss;
	private audio_band_pass_filter speaker(1500, 4);
	radio() {
		output.effects_chain.add_node(speaker);
		float[] samples(44100);
		for (uint i = 0; i < samples.length(); i++) samples[i] = random(-1000, 1000) / 1000.0;
		@hiss = sound();
		hiss.load_pcm(samples, 44100, 1);
		hiss.volume = -22;
		hiss.set_mixer(output);
	}
	void update(bool transmitting) { // Call this in the main loop.
		if (transmitting == hiss.playing) return;
		if (transmitting) hiss.play_looped();
		else hiss.stop();
	}
}

void main() {
	show_window("Space for a message, escape to quit");
	radio r;
	tone_synth synth;
	string[] notes = {"A3", "B3", "A3", "F3", "A3", "G3"}; // Stands for a voice.
	for (uint i = 0; i < notes.length(); i++) {
		synth.note_ms(notes[i], 180);
		synth.rest_ms(200);
	}
	sound@ message = synth.write_wave_sound();
	message.set_mixer(r.output);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		r.update(message.playing);
		if (key_pressed(KEY_SPACE)) {
			message.stop();
			message.play();
		}
	}
}
```

**Why it works:** a small speaker reproduces neither bass nor treble, and the band pass filter removes both. The hiss that comes and goes with the voice does the rest. When it ends, the player also knows that the message is over.

The hiss is in the same mixer as the voice, so it passes through the same speaker. To put the radio on a table in the world, give the mixer a position.

### Echoes in a canyon
**Problem:** a shout should come back from the rocks several times.

```nvgt
class canyon {
	mixer near; // Sounds in here have an echo.
	private audio_delay_node@ echo;
	canyon(double seconds, float decay) {
		@echo = audio_delay_node(uint(seconds * sound_default_engine.sample_rate), decay);
		echo.wet = 0.4;
		near.effects_chain.add_node(echo);
	}
}

void main() {
	show_window("Space to shout, escape to quit");
	canyon c(0.6, 0.5);
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -8;
	synth.freq_bend_ms(500, -150, 250, 50, 200);
	sound@ shout = synth.write_wave_sound();
	shout.set_mixer(c.near);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			shout.stop();
			shout.play();
		}
	}
}
```

**Why it works:** the delay node keeps what it hears and plays it again 0.6 seconds later, and `decay` decides how much of each echo goes into the next. The first echo has the volume given by `wet`, and each following one is half as loud as the one before.

Sound travels about 343 meters in a second and has to go to the rock and back, so 0.6 seconds are a cliff about 100 meters away. The delay is counted in frames, which is why the time is multiplied by the sample rate of the engine.

The effect is on the mixer and not on the sound, so the echoes carry on when the sound is stopped or played again.

## Sounds that tell a value

### An engine whose pitch follows the speed
**Problem:** a vehicle needs one continuous sound that reacts to the throttle without jumping.

```nvgt
class motor_sound {
	sound@ source;
	private double shown = 0; // The speed that is heard, from 0 to 1.
	private timer frame;
	motor_sound() {
		tone_synth synth;
		synth.set_edge_fades(0, 0);
		synth.volume = -14;
		synth.waveform_type = 1;
		synth.freq_ms(60, 1000); // Whole numbers of cycles in a second loop without a click.
		synth.waveform_type = 2;
		synth.freq_ms(30, 1000);
		@source = synth.write_wave_sound();
		source.play_looped();
	}
	void update(double speed) { // Call this in the main loop, with the speed from 0 to 1.
		double part = frame.elapsed / 250.0;
		frame.restart();
		if (part > 1) part = 1;
		shown += (speed - shown) * part;
		source.pitch = 70 + 180 * shown;
		source.volume = -12 + 10 * shown;
	}
}

void main() {
	show_window("Hold up to accelerate, escape to quit");
	motor_sound motor;
	double speed = 0;
	timer frame;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		double seconds = frame.elapsed / 1000.0;
		frame.restart();
		speed += (key_down(KEY_UP) ? 0.3 : -0.4) * seconds;
		speed = clamp(speed, 0, 1);
		motor.update(speed);
	}
}
```

**Why it works:** one short loop is enough, since the pitch does the work. The motor doesn't jump to a new speed but covers a part of the remaining way in every pass of the loop, which gives it weight. That part depends on the time that has passed, so it feels the same on a slow computer.

At a pitch of 0 nothing would change at all, because it is ignored, so the lowest speed is a slow idle at 70 percent. For a more convincing vehicle, use two recordings, one for idling and one for full speed, and fade between them with the same number.

### A heartbeat that follows the health
**Problem:** the player should feel that they are in danger without asking for their health all the time.

```nvgt
class heartbeat {
	sound@ beat;
	private timer since_beat;
	heartbeat() {
		tone_synth synth;
		synth.waveform_type = 3;
		synth.set_edge_fades(5, 90);
		synth.freq_bend_ms(70, -25, 110, 0, 100);
		synth.rest_ms(170);
		synth.volume = -4;
		synth.freq_bend_ms(60, -20, 110, 0, 100);
		@beat = synth.write_wave_sound();
	}
	void update(int health) { // Call this in the main loop, with the health in percent.
		if (health > 40 || health <= 0) return;
		uint interval = 450 + health * 15; // From about 465 milliseconds near death to 1050.
		if (since_beat.elapsed < interval) return;
		since_beat.restart();
		beat.volume = -health / 4.0;
		beat.stop();
		beat.play();
	}
}

void main() {
	show_window("Up and down to change your health, escape to quit");
	heartbeat heart;
	int health = 100;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		heart.update(health);
		if (key_pressed(KEY_UP) && health < 100) health += 10;
		else if (key_pressed(KEY_DOWN) && health > 10) health -= 10;
		else continue;
		screen_reader_speak(health + " percent", true);
	}
}
```

**Why it works:** the value is in the time between two sounds, not in the sound itself. Because the interval is looked at anew in every pass, the heart reacts at once when the health changes, even between two beats.

Above 40 percent there is nothing to hear. A warning that never stops is no longer noticed. The same class can be used for an oxygen tank or the ticking of a bomb.

Tones this low are hardly audible on small speakers. If the information matters, add a quieter tone around 200 hertz on top of it.

## Recording and saving

### Record the microphone, with a level check
**Problem:** the player records something, and only finds out afterwards that the microphone was muted.

```nvgt
float loudest_sample(const float[]@ samples) {
	float loudest = 0;
	for (uint i = 0; i < samples.length(); i++) {
		if (abs(samples[i]) > loudest) loudest = abs(samples[i]);
	}
	return loudest;
}

// Records for as long as space is held. Returns the loudest sample, or -1 if recording failed.
float record_while_held(const string&in filename) {
	microphone@ mic;
	try {
		@mic = microphone();
	} catch {
		return -1;
	}
	audio_opus_encoder recording;
	if (!recording.open(filename, sound_default_engine.sample_rate, sound_default_engine.channels)) return -1;
	float loudest = 0;
	while (key_down(KEY_SPACE)) {
		wait(20);
		float[]@ samples = mic.read();
		float level = loudest_sample(samples);
		if (level > loudest) loudest = level;
		recording.write(samples);
	}
	recording.close();
	return loudest;
}

void main() {
	show_window("Hold space to record, escape to quit");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_SPACE)) continue;
		float loudest = record_while_held("message.opus");
		if (loudest < 0) screen_reader_speak("There is no microphone, or it can't be used.", true);
		else if (loudest < 0.01) screen_reader_speak("Nothing was heard. Is your microphone muted?", true);
		else {
			sound s;
			if (s.load("message.opus")) s.play_wait();
		}
	}
}
```

**Why it works:** the microphone fills a buffer that holds less than a fifth of a second, so the loop empties it every 20 milliseconds. The samples pass through the script on their way to the file, which is the chance to look at them. A loudest sample below one hundredth of the maximum means that there was hardly more than noise.

Creating a `microphone` throws an exception if there is none or if the system refuses, so this is one of the few places in a game where `try` is needed. The file is complete only after `close()`. On Android, ask for the permission first, as the page about the microphone class describes.

### Record the game itself
**Problem:** a player wants to share a great round, or you want an exact recording of a bug.

```nvgt
class game_recorder {
	mixer@ source;
	private audio_opus_encoder encoder;
	game_recorder(mixer@ source) { @this.source = source; }
	bool get_recording() property { return encoder.active; }
	bool start(const string&in filename) {
		if (!encoder.open(filename, 48000, 2)) return false;
		encoder.attach_output_bus(0, sound_default_engine.endpoint, 0); // What is recorded is still heard.
		source.internal_node_chain.set_endpoint(encoder);
		return true;
	}
	void stop() {
		source.internal_node_chain.set_endpoint(sound_default_engine.endpoint);
		encoder.close();
	}
}

void main() {
	mixer everything;
	game_recorder recorder(everything);
	tone_synth synth;
	synth.waveform_type = 3;
	synth.freq_ms(500, 200);
	sound@ beep = synth.write_wave_sound();
	beep.set_mixer(everything);
	show_window("Space to beep, R to start or stop recording, escape to quit");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			beep.stop();
			beep.play();
		}
		if (key_pressed(KEY_R)) {
			if (recorder.recording) recorder.stop();
			else if (!recorder.start("round.opus")) screen_reader_speak("The file can't be written.", true);
			screen_reader_speak(recorder.recording ? "Recording" : "Stopped", true);
		}
	}
	if (recorder.recording) recorder.stop();
}
```

**Why it works:** the encoder is placed between the mixer and the speakers. It writes what passes through it and hands it on unchanged. Everything the player hears from that mixer is in the file, with all effects and positions, and nothing else on the computer is.

Only what plays through `everything` is recorded. Put the mixers of your categories into it. A screen reader isn't recorded, since its voice never passes through NVGT.

### Save a sound with an effect applied to it
**Problem:** a hundred recordings of footsteps should also exist in a muffled version, for walking next door.

```nvgt
bool save_muffled(const string&in input, const string&in output) {
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 48000, 2);
	sound@ s = engine.sound();
	if (!s.load(input)) return false;
	while (!s.load_complete) wait(1);
	audio_low_pass_filter filter(600, 4, engine);
	s.effects_chain.add_node(filter);
	audio_wav_encoder encoder(engine);
	if (!encoder.open(output, 48000, 2)) return false;
	s.play();
	while (s.playing) encoder.write(engine.read(4800));
	encoder.write(engine.read(4800)); // A little more, for the end of the effect.
	return encoder.close();
}

void main() {
	tone_synth synth;
	synth.volume = -6;
	synth.freq_ms(300, 400);
	if (!synth.write_wave_file("step.wav")) return;
	if (!save_muffled("step.wav", "step_muffled.wav")) {
		alert("Error", "The file could not be converted.");
		return;
	}
	string[] files = {"step.wav", "step_muffled.wav"};
	for (uint i = 0; i < files.length(); i++) {
		sound s;
		if (s.load(files[i])) s.play_wait();
		wait(300);
	}
}
```

**Why it works:** an engine without a device doesn't play. It produces audio whenever `read()` is called, as fast as the processor can, so a hundred files take a moment instead of minutes.

Two things are different from the rest of this page. The nodes must be created in the same engine as the sound, so the engine is passed to each of them. And an engine that you create yourself measures volume from 0 to 1, not in decibels.

For a long reverb or echo, read a few seconds more at the end instead of a tenth of one.

## Common mistakes
* Setting the volume, pitch or position before loading. These settings are lost when something is loaded into the sound, so set them afterwards. Its mixer and effects are kept.
* Using `volume = 50` for half volume. In the default engine this is 50 decibels louder than the original.
* Calling `play()` on a sound that still plays and expecting it to start again. Call `stop()` first.
* Positioning both a mixer and the sounds in it, so that the distance counts twice.
* Generating sounds in the main loop. Make them once at the start and keep them.
* Putting one effect into two chains. An effect can only be in one place, so create one for each.

The reference pages of the classes used here list everything that they can do.

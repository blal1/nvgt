# Making Sounds Without Files
You have an idea for a game, but no sounds. You could search the internet for days, or you could let NVGT calculate them. A beep, a laser, an explosion, wind, an engine and a little melody each take a few lines, need no license and add nothing to the size of your game.

This tutorial starts with a single beep and ends with a program that makes a whole set of sounds and saves it to files. Each part builds on the one before, so read it in order the first time. You should know the basics of the language, such as functions, loops and arrays. You don't need to know anything about music or physics.

## The two ways
NVGT has two ways of making a sound from nothing:

* A `tone_synth` writes tones and notes. You say which note, how long and in which of four waveforms. This is enough for menus, alarms, lasers and melodies.
* You calculate the samples, which are the numbers that a sound consists of, in an array and give it to `sound::load_pcm()`. This takes more work, but there is no sound that can't be made in this way, and it is the only way to get noise, which explosions, wind and footsteps are made of.

Effects such as filters, echoes and reverb are ready made, and can be applied to both. There is no ready made noise generator or oscillator that you could connect to them, but you will see that noise takes only one line.

## The first beep
```nvgt
void main() {
	show_window("Beep");
	tone_synth synth;
	synth.waveform_type = 3; // Sine.
	synth.volume = -10;
	synth.freq_ms(600, 150);
	sound@ beep = synth.write_wave_sound();
	if (beep is null) return;
	beep.play_wait();
}
```

Think of the synth as a sheet of paper. `freq_ms()` writes a tone on it, here 600 hertz for 150 milliseconds. Nothing is heard yet. `write_wave_sound()` then turns everything on the paper into a normal `sound`, which you can play as often as you like, position in the world, loop or send through effects.

Two numbers describe the tone. The frequency in hertz says how high it is. People hear from about 20 to 20000 hertz, speech is mostly between 100 and 4000, and small speakers have trouble below 150. For signals that should be easy to hear, stay between 300 and 2000.

The volume is in decibels, where 0 is as loud as the synth goes and every 6 less halve the amplitude. Always turn it down a little. Pure tones are more tiring than recordings of the same level.

## Several tones: sounds for a menu
Writing a tone doesn't move forward on the paper. The place where the next one goes, called the cursor, only moves when you call `rest_ms()`. So for two tones one after the other, write a tone, rest for as long as it lasts, and write the next. If you leave out the rest, they are heard together.

```nvgt
sound@ make_tones(double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = volume;
	for (uint i = 0; i < frequencies.length(); i++) {
		synth.freq_ms(frequencies[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

void play(sound@ s) {
	s.stop();
	s.play();
}

void main() {
	sound@ move = make_tones({500}, 40, 3, -12);
	sound@ choose = make_tones({500, 750, 1000}, 60, 3, -10);
	sound@ back = make_tones({700, 450}, 60, 3, -10);
	sound@ edge = make_tones({150}, 70, 4, -6);
	sound@ refused = make_tones({180, 140}, 130, 2, -18);
	show_window("Up and down to move, enter to choose, backspace to go back, escape to quit");
	string[] items = {"New game", "Load game", "Locked item"};
	int position = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_BACK)) play(back);
		if (key_pressed(KEY_RETURN)) play(position == 2 ? refused : choose);
		int wanted = position;
		if (key_pressed(KEY_DOWN)) wanted++;
		else if (key_pressed(KEY_UP)) wanted--;
		else continue;
		if (wanted < 0 || wanted >= int(items.length())) {
			play(edge);
			continue;
		}
		position = wanted;
		play(move);
		screen_reader_speak(items[position], true);
	}
}
```

The five sounds follow rules that players understand without being told. Rising tones mean yes or forward, falling ones mean no or back, and low buzzing ones mean that something isn't possible. The sound that is heard most often is the shortest and the quietest, because it plays under the speech at every key press.

## Waveform and fades
Two things decide the character of a tone: the shape of its wave and how it begins and ends.

`waveform_type` has four values:

1. Sawtooth is bright and sharp, good for lasers and engines.
2. Square is hollow and loud, the sound of old game consoles.
3. Sine is the purest and softest, good for signals that are heard often.
4. Triangle is close to a sine with a little more life, good for bass and flutes.

At the same volume setting they aren't equally loud. A square wave stands out most, so give it around 6 decibels less than a sine.

`set_edge_fades()` takes the length of the fade at the beginning and at the end in milliseconds. A long fade out makes a tone ring out like a bell or a plucked string. A long fade in makes it swell. If you set both to 0, the tone starts and ends with a click.

```nvgt
void main() {
	show_window("Escape to quit");
	string[] names = {"sawtooth", "square", "sine", "triangle"};
	int[] volumes = {-12, -16, -10, -10};
	for (int i = 0; i < 4 && !key_down(KEY_ESCAPE); i++) {
		tone_synth synth;
		synth.waveform_type = i + 1;
		synth.volume = volumes[i];
		synth.set_edge_fades(8, 12); // The normal fades: an organ.
		synth.note_ms("A3", 500);
		synth.rest_ms(700);
		synth.set_edge_fades(2, 598); // Dies away: a string.
		synth.note_ms("A3", 600);
		synth.rest_ms(800);
		synth.set_edge_fades(500, 100); // Swells.
		synth.note_ms("A3", 600);
		synth.rest_ms(600);
		sound@ s = synth.write_wave_sound();
		screen_reader_speak(names[i], true);
		wait(800);
		s.play_wait();
	}
}
```

Settings are used for what is written after them, so they can be changed between any two tones, as is done here with the fades.

## Sliding tones: lasers, jumps and coins
Many classic game sounds are a single tone that slides. `freq_bend_ms()` takes the frequency, how far it slides in hertz, the length of the tone, when the slide begins and how long it takes.

```nvgt
sound@ make_laser() {
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -12;
	synth.set_edge_fades(1, 100);
	synth.freq_bend_ms(2000, -1800, 250, 0, 200); // From 2000 down to 200.
	return synth.write_wave_sound();
}

sound@ make_jump() {
	tone_synth synth;
	synth.waveform_type = 2;
	synth.volume = -18;
	synth.set_edge_fades(5, 80);
	synth.freq_bend_ms(200, 400, 220, 0, 220); // Up.
	return synth.write_wave_sound();
}

sound@ make_coin() {
	tone_synth synth;
	synth.waveform_type = 2;
	synth.volume = -18;
	synth.set_edge_fades(1, 10);
	synth.note_ms("B5", 70);
	synth.rest_ms(70);
	synth.set_edge_fades(1, 350); // The second note rings out.
	synth.note_ms("E6", 400);
	return synth.write_wave_sound();
}

sound@ make_falling_bomb() {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -10;
	synth.freq_bend_ms(1800, -1400, 1800, 200, 1600); // Waits a little, then falls slowly.
	return synth.write_wave_sound();
}

void main() {
	sound@[] sounds = {make_laser(), make_jump(), make_coin(), make_falling_bomb()};
	show_window("1 to 4 for sounds, escape to quit");
	int[] keys = {KEY_1, KEY_2, KEY_3, KEY_4};
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		for (uint i = 0; i < keys.length(); i++) {
			if (!key_pressed(keys[i])) continue;
			sounds[i].stop();
			sounds[i].pitch = random(95, 105); // No two shots are the same.
			sounds[i].play();
		}
	}
}
```

Try other numbers, since this is how all such sounds are found. A slower fall turns the laser into a falling whistle, and a rising slide of 60 milliseconds into a drop of water.

The end of a slide must stay between 20 and 20000 hertz. Otherwise `freq_bend_ms()` returns false and writes nothing, and if that was the only tone, `write_wave_sound()` returns null. If a sound is missing, check the return values of these calls.

`note_bend_ms()` does the same with notes and semitones, which is what you want within a melody.

## An alarm that loops
A siren is a slide up and a slide down, repeated for as long as the danger lasts.

```nvgt
sound@ make_siren() {
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -8;
	synth.freq_bend_ms(500, 400, 600, 0, 600); // Up from 500 to 900.
	synth.rest_ms(600);
	synth.freq_bend_ms(900, -400, 600, 0, 600); // And back down.
	synth.rest_ms(600);
	return synth.write_wave_sound();
}

sound@ make_warning() {
	tone_synth synth;
	synth.waveform_type = 2;
	synth.volume = -20;
	for (int i = 0; i < 3; i++) {
		synth.freq_ms(1000, 80);
		synth.rest_ms(140);
	}
	synth.rest_ms(500); // Silence at the end, so that there is a pause between the repetitions.
	return synth.write_wave_sound();
}

void main() {
	sound@ siren = make_siren(), warning = make_warning();
	show_window("1 for the siren, 2 for the warning, escape to quit");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) {
			if (siren.playing) siren.pause_fade(300);
			else siren.play_looped();
		}
		if (key_pressed(KEY_2)) {
			if (warning.playing) warning.pause_fade(100);
			else warning.play_looped();
		}
	}
}
```

`play_looped()` starts again without any gap at the end of the sound. The rests at the end belong to the sound, so the length of the last rest is the length of the pause.

An alarm must be heard, but not for minutes at the same strength. Lower its volume after a few seconds, or make it stop when the player has reacted. In a game that is played by ear, a loud alarm covers everything else that the player needs to hear.

## Melodies
Notes have names: a capital letter from A to G, `#` for a sharp or `b` for a flat, and the number of the octave. `C4` is the C in the middle of a piano. For tunes it is easier to count in beats than in milliseconds, so use `note()` and `rest()` without `_ms`, and set the speed with `tempo`, in beats per minute.

The function in this program takes a tune as text, with the length after each note. An `r` stands for silence.

```nvgt
// Writes notes such as "C4:1 E4:0.5 r:0.5" from the current position. Returns false if there is a mistake.
bool write_tune(tone_synth@ synth, const string&in tune) {
	string[]@ parts = tune.split(" ");
	for (uint i = 0; i < parts.length(); i++) {
		string[]@ note = parts[i].split(":");
		if (note.length() != 2) return false;
		double beats = parse_float(note[1]);
		if (note[0] != "r" && !synth.note(note[0], beats * 0.9)) return false; // A little shorter, to separate the notes.
		if (!synth.rest(beats)) return false;
	}
	return true;
}

sound@ make_victory_tune() {
	tone_synth synth;
	synth.tempo = 140;
	synth.waveform_type = 2;
	synth.volume = -20;
	if (!write_tune(synth, "G4:0.5 C5:0.5 E5:0.5 G5:1 E5:0.5 G5:2")) return null;
	synth.seek(0); // Back to the start, for a second voice.
	synth.waveform_type = 4;
	synth.volume = -10;
	if (!write_tune(synth, "C3:1 G3:1 C3:1 r:0.5 C3:1.5")) return null;
	return synth.write_wave_sound();
}

void main() {
	show_window("Victory");
	sound@ tune = make_victory_tune();
	if (tune is null) {
		alert("Error", "There is a mistake in the tune.");
		return;
	}
	tune.play_wait();
}
```

`seek(0)` goes back to the start of the paper, and what is written there is mixed with what is already there. This is how a bass, a second voice or chords are added.

You don't need to be a composer. These recipes work well enough for a game:

* For a victory, take notes from one major chord, such as C, E and G, and go up.
* For a defeat, use C, D# and G and go down slowly.
* For something mysterious, use whole steps only, such as C, D, E, F#, G# and A#.
* For background music, a bass of four long notes is often better than a busy melody, because it leaves room for the sounds of the game.

If you like writing music as text, look at the Soundtrack Manager include. It has a complete language for it, with repetitions, chords and several voices.

## What a sample is
From here on, you calculate the sound yourself.

A speaker moves forward and backward, and a sound is a long list of its positions, called samples. Each one is a number from -1 to 1, where 0 is the middle. With a sample rate of 44100, there are 44100 of them for each second. So a sound of half a second in one channel is an array of 22050 numbers.

A tone is a movement that repeats. This program makes one with the sine function:

```nvgt
const int RATE = 44100;

sound@ make_bell(double frequency, double seconds) {
	float[] samples(int(RATE * seconds));
	for (uint i = 0; i < samples.length(); i++) {
		double time = double(i) / RATE; // In seconds.
		double value = sin(2 * 3.14159265 * frequency * time);
		value += 0.5 * sin(2 * 3.14159265 * frequency * 2.76 * time); // A second tone that doesn't fit, like metal.
		double loudness = exp(-4 * time); // 1 at first, and then smaller and smaller.
		samples[i] = value * loudness * 0.4;
	}
	sound s;
	if (!s.load_pcm(samples, RATE, 1)) return null;
	return s;
}

void main() {
	show_window("Bell");
	sound@ bell = make_bell(600, 2);
	if (bell !is null) bell.play_wait();
}
```

Almost every program that calculates sound has these three parts:

* The source, here two sine waves added together. Adding sounds simply means adding their samples.
* The envelope, which is how the loudness changes over time. Things that are hit, plucked or that explode start at full strength and die away. `exp(-4 * time)` does that, and a larger number than 4 makes it faster.
* The scaling, here `* 0.4`. The two waves together can reach 1.5, and everything beyond 1 is cut off and distorts. Multiply by a number that keeps the sum below 1.

The 1 in `load_pcm()` is the number of channels. One is right for sounds in the world, since NVGT pans them itself.

## Noise: explosions and shots
Noise is a list of random numbers. By itself it is the sound of a radio without a station. All the difference between an explosion, a wave and a footstep comes from the envelope and from how much treble is taken away.

Treble means fast movement, so to remove it, don't let the value jump. In each step, move only a part of the way toward the new random number. If that part is 1, the noise stays as it is. The smaller it is, the duller the noise becomes. This is a low pass filter in one line.

```nvgt
const int RATE = 44100;

double noise() {
	return random(-10000, 10000) / 10000.0;
}

sound@ to_sound(float[]@ samples) {
	// Bring the loudest sample to 0.9, however loud the result has become.
	double loudest = 0;
	for (uint i = 0; i < samples.length(); i++) {
		if (abs(samples[i]) > loudest) loudest = abs(samples[i]);
	}
	if (loudest == 0) return null;
	for (uint i = 0; i < samples.length(); i++) samples[i] = samples[i] * 0.9 / loudest;
	sound s;
	if (!s.load_pcm(samples, RATE, 1)) return null;
	return s;
}

sound@ make_explosion(double seconds) {
	float[] samples(int(RATE * seconds));
	double value = 0;
	for (uint i = 0; i < samples.length(); i++) {
		double progress = double(i) / samples.length(); // From 0 to 1.
		double part = 0.3 * exp(-5 * progress) + 0.01; // Bright at first, then only a rumble.
		value += (noise() - value) * part;
		samples[i] = value * (1 - progress) * (1 - progress);
	}
	return to_sound(samples);
}

sound@ make_shot() {
	float[] samples(RATE / 4);
	double value = 0;
	for (uint i = 0; i < samples.length(); i++) {
		double time = double(i) / RATE;
		value += (noise() - value) * 0.6;
		double crack = value * exp(-35 * time);
		double thump = sin(2 * 3.14159265 * 90 * time) * exp(-20 * time); // Gives it weight.
		samples[i] = crack + thump * 0.7;
	}
	return to_sound(samples);
}

sound@ make_footstep() {
	float[] samples(RATE / 12);
	double value = 0;
	for (uint i = 0; i < samples.length(); i++) {
		double progress = double(i) / samples.length();
		value += (noise() - value) * 0.15;
		samples[i] = value * pow(1 - progress, 3);
	}
	return to_sound(samples);
}

void main() {
	sound@[] sounds = {make_explosion(1.5), make_shot(), make_footstep()};
	show_window("1 for an explosion, 2 for a shot, 3 for a footstep, escape to quit");
	int[] keys = {KEY_1, KEY_2, KEY_3};
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		for (uint i = 0; i < keys.length(); i++) {
			if (!key_pressed(keys[i])) continue;
			sounds[i].stop();
			sounds[i].pitch = random(90, 110);
			sounds[i].play();
		}
	}
}
```

The explosion becomes duller while it dies away, just as real ones do, because `part` shrinks. The shot has two layers: noise for the crack and a low sine for the thump that you would feel. Leave out the thump and it sounds like a toy.

Filtering noise makes it much quieter, and by how much is hard to predict. `to_sound()` therefore looks for the loudest sample and scales everything to fit. With it you never need to worry about the level.

Because noise is random, each call of `make_footstep()` gives a slightly different step. Make four of them, and your character no longer walks like a machine.

## Wind: noise that never ends
For a sound that goes on forever, calculate a few seconds and loop them. With plain noise nobody can hear the seam, as every sample is random anyway. The movement comes from a filter that you change while the noise plays.

```nvgt
class wind {
	mixer output;
	double strength = 0.4; // From 0 to 1.
	private sound source;
	private audio_low_pass_filter filter(300, 2);
	private double gust = 0, wanted = 0;
	private timer frame, since_change;
	private int next_change = 0;
	wind() {
		float[] samples(44100 * 3);
		for (uint i = 0; i < samples.length(); i++) samples[i] = random(-10000, 10000) / 10000.0;
		source.load_pcm(samples, 44100, 1);
		source.set_mixer(output);
		output.effects_chain.add_node(filter);
		source.play_looped();
		update();
	}
	void update() { // Call this in the main loop.
		if (since_change.elapsed >= next_change) {
			since_change.restart();
			next_change = random(800, 3000);
			wanted = random(-100, 100) / 100.0;
		}
		double part = frame.elapsed / 1200.0;
		frame.restart();
		gust += (wanted - gust) * (part > 1 ? 1.0 : part);
		double level = clamp(strength + gust * 0.25, 0, 1);
		filter.cutoff_frequency = 200 * pow(8, level); // From 200 to 1600 hertz.
		output.volume = -18 + 16 * level;
	}
}

void main() {
	show_window("Up and down for the strength of the wind, escape to quit");
	wind w;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		w.update();
		if (key_pressed(KEY_UP) && w.strength < 1) w.strength += 0.1;
		if (key_pressed(KEY_DOWN) && w.strength > 0) w.strength -= 0.1;
	}
}
```

Every one to three seconds, a new random target is chosen, and the wind drifts toward it. Stronger wind is louder and also brighter, and the brightness is what makes the ear believe it.

Here the filtering isn't done in the samples but by an `audio_low_pass_filter`, for two reasons. It can be changed while the sound plays, and the loop stays without a seam. If you filtered the samples first, the end would no longer fit the start, and there would be a click every three seconds.

The same class makes other things. With the cutoff between 400 and 3000 hertz and a slow, regular rise and fall it becomes the sea, and fixed at around 5000 hertz it is steady rain.

## An engine
An engine is a quick series of equal bangs, which makes a low tone with many overtones. This program adds up eight sine waves, whose frequencies are multiples of the first one, and changes the pitch of the finished loop with the speed.

```nvgt
sound@ make_engine_loop() {
	const int rate = 44100;
	float[] samples(rate); // Exactly one second.
	double[] strengths = {1, 0.8, 0.5, 0.6, 0.3, 0.25, 0.15, 0.1};
	for (uint i = 0; i < samples.length(); i++) {
		double time = double(i) / rate, value = 0;
		for (uint k = 0; k < strengths.length(); k++) value += strengths[k] * sin(2 * 3.14159265 * 40 * (k + 1) * time);
		value *= 1 + 0.3 * sin(2 * 3.14159265 * 20 * time); // Every second bang is stronger.
		samples[i] = value * 0.18;
	}
	sound s;
	if (!s.load_pcm(samples, rate, 1)) return null;
	return s;
}

void main() {
	sound@ motor = make_engine_loop();
	if (motor is null) return;
	show_window("Hold up to accelerate, escape to quit");
	double speed = 0; // From 0 to 1.
	timer frame;
	motor.pitch = 60;
	motor.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		double seconds = frame.elapsed / 1000.0;
		frame.restart();
		speed = clamp(speed + (key_down(KEY_UP) ? 0.4 : -0.3) * seconds, 0, 1);
		motor.pitch = 60 + 200 * speed;
		motor.volume = -14 + 8 * speed;
	}
}
```

The loop is exactly one second long, and all frequencies are whole numbers. Each wave therefore completes a whole number of cycles, so the end fits the start without a click. This is the rule for every loop made of tones. If you want another length, multiply the frequency by the length in seconds, and make sure that the result is a whole number.

Play with the list of strengths. More weight on the high numbers makes a small angry motorcycle, and more on the first two a truck. With 110 hertz in place of 40 and small strengths, it is the hum of a machine.

## Effects
Everything that you have made is an ordinary sound, so the effects of NVGT work on it. A dry, artificial tone gains a lot from a little space around it.

```nvgt
void main() {
	show_window("Escape to quit");
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -14;
	synth.set_edge_fades(1, 100);
	synth.freq_bend_ms(2000, -1800, 250, 0, 200);
	sound@ laser = synth.write_wave_sound();
	audio_freeverb_node hall;
	hall.room_size = 0.8;
	hall.dry = 0.7; // Otherwise only the reverb is heard.
	audio_low_pass_filter soft(4000, 2); // Takes away the sharpness.
	timer since_shot;
	bool effects = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (since_shot.elapsed < 1500) continue;
		since_shot.restart();
		effects = !effects; // Every second shot has the effects, for comparison.
		if (effects) laser.effects_chain.add_nodes({soft, hall});
		else laser.effects_chain.clear();
		laser.stop();
		laser.play();
	}
}
```

In a game, don't give each sound its own reverb. Put the sounds into a mixer and add the effect to that, or use a `reverb3d`. The Audio Cookbook has recipes for reverb, echoes, muffling doors and radio voices.

## Checking a sound without hearing it
Sometimes you can't or don't want to listen, such as late at night or while looking for a mistake in a formula. An audio engine without a device gives you the audio as numbers.

```nvgt
#pragma console

void describe(audio_engine@ engine, const string&in name, float[]@ samples, int rate) {
	sound@ s = engine.sound();
	if (!s.load_pcm(samples, rate, 1)) {
		println(name + ": could not be loaded");
		return;
	}
	while (!s.load_complete) wait(1); // Reading is faster than loading.
	s.play();
	float[]@ heard = engine.read(engine.sample_rate / 2); // Half a second in stereo.
	double loudest = 0, sum = 0;
	int cycles = 0;
	for (uint i = 2; i < heard.length(); i += 2) { // Every second number, so only the left channel.
		if (abs(heard[i]) > loudest) loudest = abs(heard[i]);
		sum += heard[i] * heard[i];
		if (heard[i - 2] < 0 && heard[i] >= 0) cycles++; // The wave passed the middle on its way up.
	}
	println(name + ": peak " + round(loudest, 2) + ", average " + round(sqrt(sum / (heard.length() / 2)), 2) + ", about " + cycles * 2 + " hertz");
	s.stop();
	engine.read(4800); // Throw away what is still on its way.
}

void main() {
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 48000, 2);
	const int rate = 44100;
	float[] tone(rate), noise(rate), silence(rate);
	for (int i = 0; i < rate; i++) {
		tone[i] = sin(2 * 3.14159265 * 440 * i / rate) * 0.5;
		noise[i] = random(-1000, 1000) / 4000.0;
	}
	describe(engine, "Tone", tone, rate);
	describe(engine, "Noise", noise, rate);
	describe(engine, "Silence", silence, rate);
}
```

For the tone, this prints a peak of 0.5 and about 440 hertz. Look for these signs of trouble: a peak of 0 means silence, a peak above 1 means distortion, and an average that is far below the peak means that the sound is mostly quiet with one loud moment. The count of cycles is only the pitch if the sound is a single tone. For noise it just tells how bright it is.

## Saving to files
Calculating sounds takes time, between a thirtieth and a fifth of the length of the sound for the programs on this page, depending on the computer. For a few short sounds at the start of a game this doesn't matter. For many long ones, or if you want to edit them in an audio editor, save them once and load the files.

A `tone_synth` has `write_wave_file()` for this. For samples of your own, use an encoder:

```nvgt
bool save_samples(const string&in filename, float[]@ samples, int rate) {
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, rate, 1); // In the format of the samples.
	audio_wav_encoder encoder(engine);
	if (!encoder.open(filename, rate, 1)) return false;
	encoder.write(samples);
	return encoder.close();
}

void main() {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.freq_ms(880, 100);
	bool beep_saved = synth.write_wave_file("beep.wav");

	const int rate = 44100;
	float[] crash(rate);
	double value = 0;
	for (uint i = 0; i < crash.length(); i++) {
		value += (random(-1000, 1000) / 1000.0 - value) * 0.5;
		crash[i] = value * exp(-5.0 * i / rate) * 0.9;
	}
	bool crash_saved = save_samples("crash.wav", crash, rate);
	alert("Saving", beep_saved && crash_saved ? "beep.wav and crash.wav were written." : "The files could not be written.");
}
```

The encoder expects samples in the format of the engine it belongs to. That is why the program creates an engine with the sample rate and the single channel of the array. With the default engine, which is usually stereo and at 48000 hertz, the sound would come out at the wrong speed.

Use an `audio_opus_encoder` in the same way for much smaller files. For long sounds it is worth it, while a beep is tiny in any format. The Audio Cookbook also shows how to save a sound together with its effects.

## A complete sound set
To finish, here is a small game that uses only calculated sounds. A meteor falls somewhere between the left and the right. Move until it is in the center, and shoot it before it hits the ground. The closer it comes, the higher it whistles.

```nvgt
const int RATE = 44100;

sound@ make_noise_hit(double seconds, double brightness, double decay) {
	float[] samples(int(RATE * seconds));
	double value = 0, loudest = 0;
	for (uint i = 0; i < samples.length(); i++) {
		double progress = double(i) / samples.length();
		value += (random(-10000, 10000) / 10000.0 - value) * (brightness * exp(-4 * progress) + 0.01);
		samples[i] = value * exp(-decay * progress) * (1 - progress);
		if (abs(samples[i]) > loudest) loudest = abs(samples[i]);
	}
	for (uint i = 0; i < samples.length(); i++) samples[i] = samples[i] * 0.8 / loudest;
	sound s;
	s.load_pcm(samples, RATE, 1);
	return s;
}

sound@ make_slide(double from, int amount, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = volume;
	synth.set_edge_fades(2, length / 3);
	synth.freq_bend_ms(from, amount, length, 0, length);
	return synth.write_wave_sound();
}

sound@ make_whistle() {
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -14;
	synth.set_edge_fades(0, 0);
	synth.freq_ms(500, 1000); // 500 whole cycles, so it loops without a click.
	return synth.write_wave_sound();
}

class meteor_game {
	int player = 0, meteor = 0; // From -5 to 5.
	double height = 0; // 1 is the top, 0 is the ground.
	double fall_time = 6; // Seconds from the top to the ground.
	int score = 0, lives = 3;
	sound@ whistle, laser, explosion, impact, step;
	timer frame;
	meteor_game() {
		@whistle = make_whistle();
		@laser = make_slide(2000, -1700, 250, 1, -14);
		@explosion = make_noise_hit(0.8, 0.5, 3);
		@impact = make_noise_hit(1.8, 0.1, 2);
		@step = make_noise_hit(0.06, 0.3, 3);
		step.volume = -8;
	}
	void start_meteor() {
		meteor = random(-5, 5);
		height = 1;
		frame.restart();
		place_whistle();
		whistle.play_looped();
	}
	void place_whistle() {
		whistle.pan = clamp((meteor - player) * 4, -40, 40);
		whistle.pitch = 200 - 100 * height; // Higher as it comes closer.
	}
	void restart_sound(sound@ s) {
		s.stop();
		s.play();
	}
	void move(int direction) {
		int wanted = player + direction;
		if (wanted < -5 || wanted > 5) return;
		player = wanted;
		restart_sound(step);
	}
	// Returns true if the meteor was hit.
	bool shoot() {
		restart_sound(laser);
		if (player != meteor) return false;
		score++;
		if (fall_time > 2) fall_time -= 0.25; // It gets harder.
		explosion.pitch = random(85, 115);
		restart_sound(explosion);
		start_meteor();
		return true;
	}
	void update(double seconds) {
		height -= seconds / fall_time;
		if (height <= 0) {
			lives--;
			restart_sound(impact);
			if (lives > 0) start_meteor();
			else whistle.stop();
			return;
		}
		place_whistle();
	}
}

void main() {
	meteor_game game;
	show_window("Meteors");
	screen_reader_speak("Left and right to move, space to shoot.", true);
	wait(1500);
	game.start_meteor();
	while (game.lives > 0 && !key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) game.move(-1);
		if (key_pressed(KEY_RIGHT)) game.move(1);
		if (key_pressed(KEY_SPACE)) game.shoot();
		double seconds = game.frame.elapsed / 1000.0;
		game.frame.restart();
		game.update(seconds);
	}
	game.whistle.stop();
	alert("Meteors", "You have hit " + game.score + " meteors.");
}
```

All sounds are made once, in the constructor, before the first meteor falls. During the game they are only played, which costs next to nothing. One function makes three different hits, from the step to the impact, just with other numbers.

The whistle carries the information of the game. Its pan says where the meteor is, and its pitch says how much time is left. This is the real strength of calculated sounds: a loop that you control says exactly what you want it to say.

You can make the game your own. Add a siren for the last life, a melody for every tenth hit, or wind that grows with the score. Everything you need for that is on this page.

## Common mistakes
* No sound at all: `write_wave_sound()` returned null because every tone was refused, such as for a frequency out of range or a note in lowercase letters.
* All notes at once: a `rest()` is missing after each note.
* A click at the start or the end: the samples don't begin or end near 0. Use an envelope, or fades of a few milliseconds.
* A click in each round of a loop: the end doesn't fit the start. Use whole cycles.
* Crackling: the samples go beyond 1. Scale them down.
* The wrong pitch and length: the sample rate given to `load_pcm()` isn't the one you calculated with, or the number of channels is wrong.
* A game that hesitates: sounds are calculated during the game. Make them at the start.

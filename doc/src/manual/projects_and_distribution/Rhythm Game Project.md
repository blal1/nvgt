# Rhythm Game Project: Follow the Drum

In this tutorial you build a rhythm game. The band plays a short rhythm on three drums, and you play it back in the next bar. The music comes from text files, so you and your players can write new songs without touching the program. No sound file is needed, because the program generates the whole music itself.

The difficult part of a rhythm game is time. Fifty milliseconds decide between a perfect beat and a mediocre one, and the sound, the keyboard and the headphones all have delays of their own. This page shows how to measure time exactly and how to deal with these delays. Before you start, you should know the page Time and Timers in Games.

The finished program is also in the folder `extra/samples` of the NVGT source repository, as `rhythm_game.nvgt`.

## 1. The Game

Each song begins with a bar of clicks that counts in. Then two bars belong together: in the first, the band plays a rhythm, and in the second, you hear clicks again and repeat what you have heard.

* Left arrow: left drum
* Down arrow: middle drum
* Right arrow: right drum
* Escape: stop the song

The three drums differ in two ways. Each has its own pitch, and each has its own place: left, center and right. A player who can't use both ears can still tell them apart by pitch.

There are no announcements during a song. Speech would cover the music, and nobody can listen to a sentence and a rhythm at the same time. The clicks tell you that it's your turn, and your own drum tells you that you have hit something. Everything else can wait until the song is over.

## 2. Songs as Text

A song looks like this:

```
# The first song only uses the simplest rhythms.
title = Harbor March
tempo = 90
drums = C4 E4 G4
bass = C2 G2 C2 G2
bar = L . C . R . . .
bar = L . L . R . . .
bass = F2 C3 F2 C3
bar = R . C . L . . .
```

* `tempo` is the number of beats per minute. A bar always has four beats.
* `drums` gives the notes of the left, middle and right drum.
* `bass` gives one note for each beat of the accompaniment, or a period for none. It is valid for all following bars, until the next line with `bass`.
* `bar` is one rhythm. L, C and R are the drums and a period is a rest. With eight steps, each lasts half a beat. With sixteen, you can write faster rhythms, and with twelve you get triplets.
* Lines that begin with # are comments.

This format was designed for people. A screen reader reads each line without trouble, and a bar can be tapped on the table while you read it. In a format with times in milliseconds, the program would have less work, but nobody could write a song.

The program turns the text into these objects:

```NVGT
// One rhythm that the band plays and the player repeats.
class song_bar {
	int[] steps; // A drum from 0 to 2 for each step, or -1 for a rest.
	string[] bass; // One note for each beat, "." for a rest.
}

class song {
	string title = "Untitled";
	double tempo = 100; // Beats per minute.
	string[] drums = {"C4", "E4", "G4"};
	song_bar@[] bars;
}
```

### Reading the file

```NVGT
// Reads a song from text. Returns null if there is a mistake, and explains it in error.
song@ parse_song(string text, string&out error) {
	song result;
	string[] bass = {".", ".", ".", "."};
	string[]@ lines = text.replace("\r", "").split("\n");
	for (uint i = 0; i < lines.length(); i++) {
		string line = lines[i];
		line.trim_whitespace_this();
		if (line == "" or line[0] == "#") {
			continue;
		}
		string place = "Line " + (i + 1) + ": ";
		int equals = line.find("=");
		if (equals < 0) {
			error = place + "there is no equals sign.";
			return null;
		}
		string key = line.substr(0, equals).trim_whitespace().lower();
		string value = line.substr(equals + 1).trim_whitespace();
		string[]@ words = split_words(value);
		if (key == "title") {
			result.title = value;
		} else if (key == "tempo") {
			result.tempo = parse_float(value);
			if (result.tempo < 40 or result.tempo > 240) {
				error = place + "the tempo must be a number from 40 to 240.";
				return null;
			}
		} else if (key == "drums" or key == "bass") {
			uint needed = key == "drums" ? 3 : beats_per_bar;
			if (words.length() != needed) {
				error = place + key + " needs " + needed + " notes.";
				return null;
			}
			for (uint j = 0; j < words.length(); j++) {
				if (!is_note(words[j]) and !(key == "bass" and words[j] == ".")) {
					error = place + words[j] + " is not a note.";
					return null;
				}
			}
			if (key == "drums") {
				result.drums = words;
			} else {
				bass = words; // For all bars from here on.
			}
		} else if (key == "bar") {
			if (words.length() == 0 or words.length() % beats_per_bar != 0) {
				error = place + "the number of steps in a bar must be a multiple of 4.";
				return null;
			}
			song_bar b;
			b.bass = bass;
			for (uint j = 0; j < words.length(); j++) {
				string step = words[j].upper();
				if (step != "L" and step != "C" and step != "R" and step != ".") {
					error = place + "a step is L, C, R or a period, not " + words[j] + ".";
					return null;
				}
				b.steps.insert_last(step == "L" ? 0 : step == "C" ? 1 : step == "R" ? 2 : -1);
			}
			result.bars.insert_last(b);
		} else {
			error = place + key + " is unknown.";
			return null;
		}
	}
	if (result.bars.length() == 0) {
		error = "The song has no bars.";
		return null;
	}
	return result;
}
```

Files written by people contain mistakes, so each line is checked, and the message says in which line the mistake is. "Line 7: H4 is not a note" helps, while a song that sounds wrong or a crash doesn't. The function returns null in this case, and the program goes on without this song.

Is a text a note? `is_note` lets the engine decide. It asks a `tone_synth` to add the note, which returns false if it doesn't know it:

```NVGT
bool is_note(string name) {
	if (name.length() < 2 or name[0] < "A" or name[0] > "G") {
		return false;
	}
	tone_synth test;
	return test.note(name, 1);
}
```

The songs that come with the game are strings in the program, in the same format. They go through the same function, so there is only one way to read a song.

## 3. When Is a Beat Due?

```NVGT
// A moment at which the player should hit a drum.
class target {
	double time; // In milliseconds from the start of the music.
	int drum;
	bool finished = false; // Hit or missed.
}

double beat_length(song@ s, double speed) {
	return 60000 / (s.tempo * speed);
}

// The song starts with a bar that counts in. After it, two bars of time belong to each bar
// of the song: in the first the band plays, in the second the player repeats.
target@[]@ create_targets(song@ s, double speed) {
	target@[] result;
	double bar_length = beat_length(s, speed) * beats_per_bar;
	for (uint i = 0; i < s.bars.length(); i++) {
		int[]@ steps = s.bars[i].steps;
		for (uint j = 0; j < steps.length(); j++) {
			if (steps[j] >= 0) {
				target t;
				t.time = bar_length * (2 + i * 2) + bar_length * j / steps.length();
				t.drum = steps[j];
				result.insert_last(t);
			}
		}
	}
	return result;
}
```

From the tempo follows the time of each beat: at 90 beats per minute, one lasts 60000 / 90 = 666.7 milliseconds. A target is a moment at which a drum should be hit.

Look at how `t.time` is calculated: always from the start of the song. You could also add the length of a step to a variable each time, but then small rounding errors would add up. After a hundred bars, the targets would no longer fit the music.

## 4. Judging

```NVGT
// Compares what the player does with the targets, and counts.
class performance {
	target@[] targets;
	difficulty_level@ level;
	double offset; // How late the player's keys arrive, from the calibration.
	int perfect = 0;
	int good = 0;
	int missed = 0; // Includes the wrong drums.
	int stray = 0; // Keys pressed when nothing was due.
	int combo = 0;
	int best_combo = 0;
	double error_sum = 0; // For the average error, negative is early.

	performance(target@[]@ targets, difficulty_level@ level, double offset) {
		this.targets = targets;
		@this.level = level;
		this.offset = offset;
	}

	judgment press(double time, int drum) {
		time -= offset;
		target@ best = find_target(time, drum);
		if (@best == null) {
			@best = find_target(time, -1);
			combo = 0;
			if (@best == null) {
				stray++;
				return STRAY;
			}
			best.finished = true;
			missed++;
			return WRONG_DRUM;
		}
		best.finished = true;
		double error = time - best.time;
		error_sum += error;
		combo++;
		if (combo > best_combo) {
			best_combo = combo;
		}
		if (abs(error) <= level.perfect) {
			perfect++;
			return PERFECT;
		}
		good++;
		return GOOD;
	}

	// Gives up the targets that can't be hit any more. Returns how many there were.
	int update(double time) {
		int count = 0;
		for (uint i = 0; i < targets.length(); i++) {
			if (!targets[i].finished and time - offset > targets[i].time + level.good) {
				targets[i].finished = true;
				count++;
			}
		}
		if (count > 0) {
			missed += count;
			combo = 0;
		}
		return count;
	}

	// The result in percent. A good hit is worth 60 percent of a perfect one, and a stray key costs 40.
	int accuracy() {
		if (targets.length() == 0) {
			return 0;
		}
		double points = perfect * 100 + good * 60 - stray * 40;
		return points > 0 ? int(points / targets.length()) : 0;
	}

	double average_error() {
		int hits = perfect + good;
		return hits > 0 ? error_sum / hits : 0;
	}

	// The closest target in reach, for one drum or for any if drum is -1.
	private target@ find_target(double time, int drum) {
		target@ best;
		double best_distance = level.good;
		for (uint i = 0; i < targets.length(); i++) {
			target@ t = targets[i];
			double distance = abs(time - t.time);
			if (!t.finished and distance <= best_distance and (drum < 0 or t.drum == drum)) {
				@best = t;
				best_distance = distance;
			}
		}
		return best;
	}
}
```

### The window

The time around a target in which a key counts is called the window. At normal difficulty, a key within 50 milliseconds is perfect, one within 110 is good, and everything else is a miss. Such numbers can only be found by trying them with several people. If you are the only tester, you will make the game too strict, because you know your songs by heart.

The window must not be larger than half the distance between two targets, or it isn't clear which one is meant. `find_target` takes the closest one that is still open, which also solves the problem when windows overlap a little.

### The wrong drum

`press` first looks for a target of the drum that was pressed. Only if there is none does it look for any drum. If it finds one then, the player had the right moment but the wrong drum, and the target is used up. If it finds nothing at all, the key was a stray one.

Why do stray keys cost something? Try it without: a player who hammers on all three keys as fast as possible hits everything. One of the tests makes sure that this doesn't pay.

### Difficulty

```NVGT
difficulty_level@[] levels = {
	difficulty_level("Relaxed", 0.8, 70, 150),
	difficulty_level("Normal", 1, 50, 110),
	difficulty_level("Strict", 1.2, 35, 80)
};
```

The first number changes the speed of the music, the other two the windows. Both make the game harder in different ways: speed is hard on memory and fingers, small windows are hard on precision. A player who has trouble with one but not with the other would be glad to set them separately, see the ideas at the end.

## 5. Music That Is Exactly in Time

You could start each drum with a timer. But the game loop runs only every few milliseconds, and sometimes the system takes a break, so each drum would be a little late, and always by a different amount. You would hear it.

Therefore the program writes the whole song into one sound. The position of each drum in it is calculated before the song starts, and nothing can delay it afterward:

```NVGT
tone_synth@ write_song(song@ s, double speed) {
	tone_synth synth;
	synth.tempo = s.tempo * speed;
	for (int i = 0; i < beats_per_bar; i++) {
		write_click(synth, i == 0);
		synth.rest(1);
	}
	for (uint i = 0; i < s.bars.length(); i++) {
		song_bar@ b = s.bars[i];
		for (int part = 0; part < 2; part++) {
			write_bass(synth, b);
			synth.rewind(beats_per_bar);
			if (part == 0) {
				write_drums(synth, s, b);
			} else {
				for (int j = 0; j < beats_per_bar; j++) {
					write_click(synth, j == 0);
					synth.rest(1);
				}
			}
		}
	}
	synth.note(s.drums[0], 2); // A last note, so that the song doesn't break off.
	synth.rest(2);
	return synth;
}

void write_drums(tone_synth@ synth, song@ s, song_bar@ b) {
	double step = double(beats_per_bar) / b.steps.length();
	for (uint i = 0; i < b.steps.length(); i++) {
		if (b.steps[i] >= 0) {
			prepare_drum(synth, b.steps[i]);
			synth.note(s.drums[b.steps[i]], 0.3);
		}
		synth.rest(step);
	}
}
```

The `tone_synth` has a cursor. `note` writes at the cursor without moving it, `rest` moves it forward and `rewind` back. So the bass of a bar is written first, then the cursor goes back four beats, and the drums are written over it. All lengths are in beats, because `tempo` was set.

A last note at the end makes sure that the song isn't cut off right after the player's last beat, and that the last window is still open while the sound is playing.

## 6. What Time Is It in the Music?

When the player presses a key, we need to know where the music is at this moment. There are two sources, and both have a weakness:

* `position_in_milliseconds` of the sound is always right on average, but it moves in jumps. The engine calculates sound in blocks, so for about ten milliseconds the position stays the same, and then it jumps ahead.
* A timer runs smoothly, but it doesn't know the music. If the sound starts late or is interrupted, the timer is wrong from then on.

This class combines them:

```NVGT
// Tells how far the music has got, in milliseconds. The position of a sound moves in small jumps,
// so a timer fills the gaps, and the position keeps the timer from drifting away.
class music_clock {
	private sound@ music;
	private timer since_start;
	private double correction = 0;

	music_clock(sound@ music) {
		@this.music = music;
	}

	void start() {
		music.play();
		since_start.restart();
		correction = 0;
	}

	double now() {
		double time = since_start.elapsed + correction;
		double difference = double(music.position_in_milliseconds) - time;
		if (abs(difference) > 60) {
			correction += difference; // Something has held up the sound.
		} else {
			correction += difference * 0.02;
		}
		return since_start.elapsed + correction;
	}
}
```

The time comes from the timer. Each time the clock is asked, it compares itself with the position and corrects two percent of the difference. The jumps are smoothed out in this way, while a real difference disappears within a fraction of a second. If the difference is larger than 60 milliseconds, something serious has happened, for example the computer was asleep, and the clock takes over the position at once.

Measured on a real clock, the result stayed within one millisecond of a constant distance to the true position. The constant part doesn't matter, because the calibration removes it.

## 7. Calibration

When you hear a beat, it is already in the past. The sound has to go through the engine, the system and the headphones. With headphones on a cable, this is usually a short time. Wireless ones can need 200 milliseconds or more, which is longer than any window of the game. A player who hears everything late also presses everything late, and would never get a good result, however well they play.

So the game measures the delay. It plays a steady click, and the player presses space with each one:

```NVGT
// Calibration: how far each key press was from the nearest click.
double distance_to_click(double time, double click_length) {
	double phase = time - floor(time / click_length) * click_length;
	return phase > click_length / 2 ? phase - click_length : phase;
}

// The middle value. Unlike the average, it isn't disturbed by a few bad ones.
double median(double[] values) {
	if (values.length() == 0) {
		return 0;
	}
	values.sort_ascending();
	return values[values.length() / 2];
}

// Turns the distances of a calibration into an offset. Returns false if they are too few or too uneven.
bool calculate_offset(double[]@ distances, double&out offset) {
	offset = median(distances);
	double[] deviations;
	for (uint i = 0; i < distances.length(); i++) {
		deviations.insert_last(abs(distances[i] - offset));
	}
	return distances.length() >= 8 and median(deviations) <= 40;
}
```

`distance_to_click` returns how far a key was from the nearest click, with a negative number for early. The clicks are 600 milliseconds apart, so delays up to 300 can be recognized.

Why the median and not the average? Suppose nine keys are 50 milliseconds late, and one is 290 early, because the player hesitated. The average would be 16, which is wrong for all of them. The median, the value in the middle of the sorted list, is 50.

`calculate_offset` also measures how even the player was. If the keys are scattered, the result isn't worth anything, and it is better to say so than to save a random number.

The result goes into `offset` of the class `performance`, which subtracts it from the time of each key. `update` must take it into account as well, or a target would be given up before the late key arrives.

This also corrects a personal habit. Many people tap a little before the beat without noticing it.

## 8. The Game Loop

```NVGT
void play_song(song@ s) {
	difficulty_level@ level = levels[level_index];
	sound@ music = write_song(s, level.speed).write_wave_sound();
	if (@music == null) {
		show_message("The music could not be created.");
		return;
	}
	sound@[] drums;
	for (int i = 0; i < 3; i++) {
		drums.insert_last(create_drum(s.drums[i], i));
	}
	sound@ buzz = create_buzz();
	performance p(create_targets(s, level.speed), level, key_offset);

	speak(s.title + ". Listen, then repeat.");
	timer delay;
	while (delay.elapsed < 2500) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return;
		}
	}
	read_drum_key(); // Forget keys pressed too early.
	music_clock clock(music);
	clock.start();
	while (music.playing) {
		wait(1);
		double time = clock.now();
		int drum = read_drum_key();
		if (drum >= 0) {
			judgment j = p.press(time, drum);
			if (j == WRONG_DRUM or j == STRAY) {
				play_again(buzz);
			} else if (own_drum) {
				play_again(drums[drum]);
			}
		}
		p.update(time);
		if (key_pressed(KEY_ESCAPE)) {
			music.stop();
			speak("Stopped.");
			return;
		}
	}
	p.update(1e12); // Whatever is left was missed.
	show_result(s, p);
}
```

* `wait(1)` instead of `wait(5)`: each millisecond of waiting is a millisecond by which a key can be noticed late.
* The time is read once and used for both the key and the update.
* `p.update(1e12)` at the end gives up all targets that are still open. The number just has to be later than any target.
* If the player's own drum is switched on, it sounds after the key press and therefore with the delay of the sound output. With slow headphones, this is confusing, so there is a switch for it in the main menu.

At the end, the result is spoken. Besides the counts, it contains the average error with its direction, because "on average you were 40 milliseconds late" is something a player can work with. Someone who hears that after each song should calibrate again.

## 9. Settings and Records

The level, the calibration and the best results are kept in an ini file, with the include `ini.nvgt`. A song's title can contain characters that aren't allowed as the name of a value in an ini file, for example an equals sign. `string_to_hex` turns it into letters and digits:

```NVGT
// The name under which the best result is stored. Titles can contain characters that an ini file doesn't allow.
string best_key(song@ s) {
	return string_to_hex(s.title) + "_" + level_index;
}
```

The level is part of the name, so each level has its own record. Results at different difficulties can't be compared.

`load_settings` limits the values that it reads. A player might edit the file, and `level = 7` must not lead to an index outside the array.

## 10. The Complete Program

Save this as `rhythm_game.nvgt`. To add your own songs, create a folder called `songs` beside it and put text files into it.

```NVGT
// Follow the Drum, a rhythm game. It needs no sound files.
// Your own songs go into a folder called songs beside this script, as text files.
// The manual explains this program step by step in the page Rhythm Game Project.
// To test it without a window: nvgt rhythm_game.nvgt -- test
#include "menu.nvgt" // Also provides speak().
#include "ini.nvgt"

// Songs.

const string[] built_in_songs = {"""
# The first song only uses the simplest rhythms.
title = Harbor March
tempo = 90
drums = C4 E4 G4
bass = C2 G2 C2 G2
bar = L . C . R . . .
bar = L . L . R . . .
bass = F2 C3 F2 C3
bar = R . C . L . . .
bar = R . R . L . . .
bass = C2 G2 C2 G2
bar = L . C . R . C .
bar = L . R . L . R .
bass = G2 D3 G2 B2
bar = C . C . L . R .
bass = C2 G2 C2 .
bar = L . C . L . . .
""", """
title = Stairs in the Rain
tempo = 104
drums = A3 C4 E4
bass = A2 A2 E2 E2
bar = L . C . R . . .
bar = L C R . L . . .
bass = F2 F2 C3 C3
bar = R . R C L . . .
bar = R C L C R . . .
bass = D3 D3 A2 A2
bar = . . C . . . R .
bar = L . . C . . R .
bass = E2 E2 B2 G2
bar = L L . C C . R .
bar = L . C C R . . .
bass = A2 A2 E2 A2
bar = L C R C L C R .
bar = L . . . L . . .
"""};

const int beats_per_bar = 4;

// One rhythm that the band plays and the player repeats.
class song_bar {
	int[] steps; // A drum from 0 to 2 for each step, or -1 for a rest.
	string[] bass; // One note for each beat, "." for a rest.
}

class song {
	string title = "Untitled";
	double tempo = 100; // Beats per minute.
	string[] drums = {"C4", "E4", "G4"};
	song_bar@[] bars;
}

bool is_note(string name) {
	if (name.length() < 2 or name[0] < "A" or name[0] > "G") {
		return false;
	}
	tone_synth test;
	return test.note(name, 1);
}

// Splits a line at its spaces. Several spaces in a row count as one.
string[]@ split_words(string text) {
	string[] result;
	string[]@ words = text.replace("\t", " ").split(" ");
	for (uint i = 0; i < words.length(); i++) {
		if (words[i] != "") {
			result.insert_last(words[i]);
		}
	}
	return result;
}

// Reads a song from text. Returns null if there is a mistake, and explains it in error.
song@ parse_song(string text, string&out error) {
	song result;
	string[] bass = {".", ".", ".", "."};
	string[]@ lines = text.replace("\r", "").split("\n");
	for (uint i = 0; i < lines.length(); i++) {
		string line = lines[i];
		line.trim_whitespace_this();
		if (line == "" or line[0] == "#") {
			continue;
		}
		string place = "Line " + (i + 1) + ": ";
		int equals = line.find("=");
		if (equals < 0) {
			error = place + "there is no equals sign.";
			return null;
		}
		string key = line.substr(0, equals).trim_whitespace().lower();
		string value = line.substr(equals + 1).trim_whitespace();
		string[]@ words = split_words(value);
		if (key == "title") {
			result.title = value;
		} else if (key == "tempo") {
			result.tempo = parse_float(value);
			if (result.tempo < 40 or result.tempo > 240) {
				error = place + "the tempo must be a number from 40 to 240.";
				return null;
			}
		} else if (key == "drums" or key == "bass") {
			uint needed = key == "drums" ? 3 : beats_per_bar;
			if (words.length() != needed) {
				error = place + key + " needs " + needed + " notes.";
				return null;
			}
			for (uint j = 0; j < words.length(); j++) {
				if (!is_note(words[j]) and !(key == "bass" and words[j] == ".")) {
					error = place + words[j] + " is not a note.";
					return null;
				}
			}
			if (key == "drums") {
				result.drums = words;
			} else {
				bass = words; // For all bars from here on.
			}
		} else if (key == "bar") {
			if (words.length() == 0 or words.length() % beats_per_bar != 0) {
				error = place + "the number of steps in a bar must be a multiple of 4.";
				return null;
			}
			song_bar b;
			b.bass = bass;
			for (uint j = 0; j < words.length(); j++) {
				string step = words[j].upper();
				if (step != "L" and step != "C" and step != "R" and step != ".") {
					error = place + "a step is L, C, R or a period, not " + words[j] + ".";
					return null;
				}
				b.steps.insert_last(step == "L" ? 0 : step == "C" ? 1 : step == "R" ? 2 : -1);
			}
			result.bars.insert_last(b);
		} else {
			error = place + key + " is unknown.";
			return null;
		}
	}
	if (result.bars.length() == 0) {
		error = "The song has no bars.";
		return null;
	}
	return result;
}

// Time and judgment. Nothing in this part plays a sound or reads a key.

class difficulty_level {
	string name;
	double speed; // Multiplies the tempo.
	double perfect; // How many milliseconds a perfect beat may be off, in both directions.
	double good; // The same for a good one. Everything beyond is a miss.

	difficulty_level(string name, double speed, double perfect, double good) {
		this.name = name;
		this.speed = speed;
		this.perfect = perfect;
		this.good = good;
	}
}

difficulty_level@[] levels = {
	difficulty_level("Relaxed", 0.8, 70, 150),
	difficulty_level("Normal", 1, 50, 110),
	difficulty_level("Strict", 1.2, 35, 80)
};

// A moment at which the player should hit a drum.
class target {
	double time; // In milliseconds from the start of the music.
	int drum;
	bool finished = false; // Hit or missed.
}

double beat_length(song@ s, double speed) {
	return 60000 / (s.tempo * speed);
}

// The song starts with a bar that counts in. After it, two bars of time belong to each bar
// of the song: in the first the band plays, in the second the player repeats.
target@[]@ create_targets(song@ s, double speed) {
	target@[] result;
	double bar_length = beat_length(s, speed) * beats_per_bar;
	for (uint i = 0; i < s.bars.length(); i++) {
		int[]@ steps = s.bars[i].steps;
		for (uint j = 0; j < steps.length(); j++) {
			if (steps[j] >= 0) {
				target t;
				t.time = bar_length * (2 + i * 2) + bar_length * j / steps.length();
				t.drum = steps[j];
				result.insert_last(t);
			}
		}
	}
	return result;
}

enum judgment { PERFECT, GOOD, WRONG_DRUM, STRAY }

// Compares what the player does with the targets, and counts.
class performance {
	target@[] targets;
	difficulty_level@ level;
	double offset; // How late the player's keys arrive, from the calibration.
	int perfect = 0;
	int good = 0;
	int missed = 0; // Includes the wrong drums.
	int stray = 0; // Keys pressed when nothing was due.
	int combo = 0;
	int best_combo = 0;
	double error_sum = 0; // For the average error, negative is early.

	performance(target@[]@ targets, difficulty_level@ level, double offset) {
		this.targets = targets;
		@this.level = level;
		this.offset = offset;
	}

	judgment press(double time, int drum) {
		time -= offset;
		target@ best = find_target(time, drum);
		if (@best == null) {
			@best = find_target(time, -1);
			combo = 0;
			if (@best == null) {
				stray++;
				return STRAY;
			}
			best.finished = true;
			missed++;
			return WRONG_DRUM;
		}
		best.finished = true;
		double error = time - best.time;
		error_sum += error;
		combo++;
		if (combo > best_combo) {
			best_combo = combo;
		}
		if (abs(error) <= level.perfect) {
			perfect++;
			return PERFECT;
		}
		good++;
		return GOOD;
	}

	// Gives up the targets that can't be hit any more. Returns how many there were.
	int update(double time) {
		int count = 0;
		for (uint i = 0; i < targets.length(); i++) {
			if (!targets[i].finished and time - offset > targets[i].time + level.good) {
				targets[i].finished = true;
				count++;
			}
		}
		if (count > 0) {
			missed += count;
			combo = 0;
		}
		return count;
	}

	// The result in percent. A good hit is worth 60 percent of a perfect one, and a stray key costs 40.
	int accuracy() {
		if (targets.length() == 0) {
			return 0;
		}
		double points = perfect * 100 + good * 60 - stray * 40;
		return points > 0 ? int(points / targets.length()) : 0;
	}

	double average_error() {
		int hits = perfect + good;
		return hits > 0 ? error_sum / hits : 0;
	}

	// The closest target in reach, for one drum or for any if drum is -1.
	private target@ find_target(double time, int drum) {
		target@ best;
		double best_distance = level.good;
		for (uint i = 0; i < targets.length(); i++) {
			target@ t = targets[i];
			double distance = abs(time - t.time);
			if (!t.finished and distance <= best_distance and (drum < 0 or t.drum == drum)) {
				@best = t;
				best_distance = distance;
			}
		}
		return best;
	}
}

// Calibration: how far each key press was from the nearest click.
double distance_to_click(double time, double click_length) {
	double phase = time - floor(time / click_length) * click_length;
	return phase > click_length / 2 ? phase - click_length : phase;
}

// The middle value. Unlike the average, it isn't disturbed by a few bad ones.
double median(double[] values) {
	if (values.length() == 0) {
		return 0;
	}
	values.sort_ascending();
	return values[values.length() / 2];
}

// Turns the distances of a calibration into an offset. Returns false if they are too few or too uneven.
bool calculate_offset(double[]@ distances, double&out offset) {
	offset = median(distances);
	double[] deviations;
	for (uint i = 0; i < distances.length(); i++) {
		deviations.insert_last(abs(distances[i] - offset));
	}
	return distances.length() >= 8 and median(deviations) <= 40;
}

// Music.

tone_synth@ write_song(song@ s, double speed) {
	tone_synth synth;
	synth.tempo = s.tempo * speed;
	for (int i = 0; i < beats_per_bar; i++) {
		write_click(synth, i == 0);
		synth.rest(1);
	}
	for (uint i = 0; i < s.bars.length(); i++) {
		song_bar@ b = s.bars[i];
		for (int part = 0; part < 2; part++) {
			write_bass(synth, b);
			synth.rewind(beats_per_bar);
			if (part == 0) {
				write_drums(synth, s, b);
			} else {
				for (int j = 0; j < beats_per_bar; j++) {
					write_click(synth, j == 0);
					synth.rest(1);
				}
			}
		}
	}
	synth.note(s.drums[0], 2); // A last note, so that the song doesn't break off.
	synth.rest(2);
	return synth;
}

void write_click(tone_synth@ synth, bool first) {
	synth.waveform_type = 2;
	synth.volume = -16;
	synth.pan = 0;
	synth.set_edge_fades(1, 20);
	synth.freq(first ? 1800 : 1300, 0.06);
}

void write_bass(tone_synth@ synth, song_bar@ b) {
	synth.waveform_type = 4;
	synth.volume = -14;
	synth.pan = 0;
	synth.set_edge_fades(5, 120);
	for (uint i = 0; i < b.bass.length(); i++) {
		if (b.bass[i] != ".") {
			synth.note(b.bass[i], 0.8);
		}
		synth.rest(1);
	}
}

void write_drums(tone_synth@ synth, song@ s, song_bar@ b) {
	double step = double(beats_per_bar) / b.steps.length();
	for (uint i = 0; i < b.steps.length(); i++) {
		if (b.steps[i] >= 0) {
			prepare_drum(synth, b.steps[i]);
			synth.note(s.drums[b.steps[i]], 0.3);
		}
		synth.rest(step);
	}
}

// The left drum is heard on the left, the right one on the right.
void prepare_drum(tone_synth@ synth, int drum) {
	synth.waveform_type = 3;
	synth.volume = -8;
	synth.pan = (drum - 1) * 60;
	synth.set_edge_fades(1, 100);
}

// Tells how far the music has got, in milliseconds. The position of a sound moves in small jumps,
// so a timer fills the gaps, and the position keeps the timer from drifting away.
class music_clock {
	private sound@ music;
	private timer since_start;
	private double correction = 0;

	music_clock(sound@ music) {
		@this.music = music;
	}

	void start() {
		music.play();
		since_start.restart();
		correction = 0;
	}

	double now() {
		double time = since_start.elapsed + correction;
		double difference = double(music.position_in_milliseconds) - time;
		if (abs(difference) > 60) {
			correction += difference; // Something has held up the sound.
		} else {
			correction += difference * 0.02;
		}
		return since_start.elapsed + correction;
	}
}

// The interface. Everything from here on needs a window.

song@[] songs;
int level_index = 1;
double key_offset = 0;
bool own_drum = true; // Whether the player's drum makes a sound.
ini settings;
string settings_file;

void load_songs() {
	string error;
	for (uint i = 0; i < built_in_songs.length(); i++) {
		songs.insert_last(parse_song(built_in_songs[i], error));
	}
	string[]@ files = find_files("songs/*.txt");
	files.sort_ascending();
	for (uint i = 0; i < files.length(); i++) {
		song@ s = parse_song(file_get_contents("songs/" + files[i]), error);
		if (@s != null) {
			songs.insert_last(s);
		} else {
			show_message("The song " + files[i] + " can't be used. " + error);
		}
	}
}

void load_settings() {
	settings_file = DIRECTORY_PREFERENCES("NVGT Tutorials", "Follow the Drum") + "settings.ini";
	if (!settings.load(settings_file)) {
		settings.reset(); // The first start, or a damaged file.
	}
	if (!settings.section_exists("best")) {
		settings.create_section("best");
	}
	level_index = clamp(int(settings.get_double("", "level", 1)), 0, levels.length() - 1);
	key_offset = clamp(settings.get_double("", "offset", 0), -300.0, 300.0);
	own_drum = settings.get_bool("", "own_drum", true);
}

void save_settings() {
	settings.set_double("", "level", level_index);
	settings.set_double("", "offset", key_offset);
	settings.set_bool("", "own_drum", own_drum);
	if (!settings.save_robust(settings_file)) {
		show_message("The settings could not be saved.");
	}
}

// The name under which the best result is stored. Titles can contain characters that an ini file doesn't allow.
string best_key(song@ s) {
	return string_to_hex(s.title) + "_" + level_index;
}

sound@ create_drum(string note, int drum) {
	tone_synth synth;
	prepare_drum(synth, drum);
	synth.note_ms(note, 180);
	synth.rest_ms(180);
	return synth.write_wave_sound();
}

sound@ create_buzz() {
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -20;
	synth.freq_ms(95, 90);
	synth.rest_ms(90);
	return synth.write_wave_sound();
}

void play_again(sound@ s) {
	if (@s != null) {
		s.stop();
		s.play();
	}
}

int read_drum_key() {
	if (key_pressed(KEY_LEFT)) {
		return 0;
	}
	if (key_pressed(KEY_DOWN)) {
		return 1;
	}
	if (key_pressed(KEY_RIGHT)) {
		return 2;
	}
	return -1;
}

void play_song(song@ s) {
	difficulty_level@ level = levels[level_index];
	sound@ music = write_song(s, level.speed).write_wave_sound();
	if (@music == null) {
		show_message("The music could not be created.");
		return;
	}
	sound@[] drums;
	for (int i = 0; i < 3; i++) {
		drums.insert_last(create_drum(s.drums[i], i));
	}
	sound@ buzz = create_buzz();
	performance p(create_targets(s, level.speed), level, key_offset);

	speak(s.title + ". Listen, then repeat.");
	timer delay;
	while (delay.elapsed < 2500) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return;
		}
	}
	read_drum_key(); // Forget keys pressed too early.
	music_clock clock(music);
	clock.start();
	while (music.playing) {
		wait(1);
		double time = clock.now();
		int drum = read_drum_key();
		if (drum >= 0) {
			judgment j = p.press(time, drum);
			if (j == WRONG_DRUM or j == STRAY) {
				play_again(buzz);
			} else if (own_drum) {
				play_again(drums[drum]);
			}
		}
		p.update(time);
		if (key_pressed(KEY_ESCAPE)) {
			music.stop();
			speak("Stopped.");
			return;
		}
	}
	p.update(1e12); // Whatever is left was missed.
	show_result(s, p);
}

void show_result(song@ s, performance@ p) {
	int accuracy = p.accuracy();
	string text = accuracy + " percent. " + p.perfect + " perfect, " + p.good + " good, " + p.missed + " missed, "
		+ p.stray + " extra. The longest series was " + p.best_combo + ". ";
	int average = int(round(p.average_error(), 0));
	if (abs(average) >= 15) {
		text += "On average you were " + abs(average) + " milliseconds " + (average < 0 ? "early" : "late") + ". ";
	}
	double best = settings.get_double("best", best_key(s), -1);
	if (accuracy > best) {
		settings.set_double("best", best_key(s), accuracy);
		save_settings();
		if (best >= 0) {
			text += "A new record! The old one was " + int(best) + " percent.";
		}
	} else {
		text += "Your record is " + int(best) + " percent.";
	}
	show_message(text);
}

void calibrate() {
	const int clicks = 20;
	const double click_length = 600;
	show_message("You will hear a steady click. Press space together with each click, for about ten seconds. "
		+ "Don't correct yourself, just keep the beat. Press enter when you are ready.");
	tone_synth synth;
	synth.tempo = 60000 / click_length;
	for (int i = 0; i < clicks; i++) {
		write_click(synth, i % 4 == 0);
		synth.rest(1);
	}
	sound@ music = synth.write_wave_sound();
	if (@music == null) {
		return;
	}
	music_clock clock(music);
	double[] distances;
	key_pressed(KEY_SPACE); // Forget earlier presses.
	clock.start();
	while (music.playing) {
		wait(1);
		if (key_pressed(KEY_ESCAPE)) {
			music.stop();
			speak("Nothing has been changed.");
			return;
		}
		double time = clock.now();
		// The first clicks are for finding the beat.
		if (key_pressed(KEY_SPACE) and time > click_length * 3.5) {
			distances.insert_last(distance_to_click(time, click_length));
		}
	}
	double offset;
	if (!calculate_offset(distances, offset)) {
		show_message("Your key presses were too few or too uneven, so nothing has been changed. Please try again.");
		return;
	}
	key_offset = offset;
	save_settings();
	show_message("Done. Your keys arrive " + abs(int(offset)) + " milliseconds " + (offset < 0 ? "before" : "after") + " the beat. The game takes that into account from now on.");
}

// Shows a text until the player presses enter.
void show_message(string text) {
	menu m;
	m.intro_text = text;
	m.focus_first_item = true;
	m.add_item("Continue");
	m.run();
}

void choose_song() {
	int position = 0;
	while (true) {
		menu m;
		m.intro_text = "Choose a song.";
		m.wrap = true;
		for (uint i = 0; i < songs.length(); i++) {
			string text = songs[i].title;
			int best = int(settings.get_double("best", best_key(songs[i]), -1));
			if (best >= 0) {
				text += ", best result " + best + " percent";
			}
			m.add_item(text);
		}
		m.focused_item = position;
		m.run();
		if (m.selected_item < 0) {
			return;
		}
		position = m.selected_item;
		play_song(songs[position]);
	}
}

const string instructions = "The band plays a short rhythm on three drums, and in the next bar you play the same. "
	+ "Left arrow is the drum on the left, down arrow the one in the middle, right arrow the one on the right. "
	+ "While you hear clicks, it is your turn. Each beat counts as perfect, good or missed, depending on how exactly you hit it. "
	+ "If you often hear that you are late although it feels right, choose Calibrate in the main menu. "
	+ "That is important with wireless headphones, which delay the sound. Escape stops a song.";

void main() {
	if (ARGS.length() > 1 and ARGS[1] == "test") {
		run_tests();
		return;
	}
	show_window("Follow the Drum");
	load_settings();
	speak("Welcome to Follow the Drum.");
	load_songs();
	while (true) {
		menu m;
		m.intro_text = "Main menu";
		m.intro_interrupt = false;
		m.wrap = true;
		m.add_item("Play", "play");
		m.add_item("Difficulty: " + levels[level_index].name, "level");
		m.add_item("Sound of your own drum: " + (own_drum ? "on" : "off"), "own");
		m.add_item("Calibrate", "calibrate");
		m.add_item("Instructions", "help");
		m.add_item("Exit", "exit");
		m.run();
		string choice = m.selected_item_id;
		if (choice == "play") {
			choose_song();
		} else if (choice == "level") {
			level_index = (level_index + 1) % levels.length();
			save_settings();
			speak(levels[level_index].name);
		} else if (choice == "own") {
			own_drum = !own_drum;
			save_settings();
			speak(own_drum ? "On" : "Off");
		} else if (choice == "calibrate") {
			calibrate();
		} else if (choice == "help") {
			show_message(instructions);
		} else {
			break;
		}
	}
}

// Tests. They simulate players, without a window and without a sound.

int failures = 0;

void check(bool passed, string what) {
	if (!passed) {
		failures++;
		println("FAILED: " + what);
	}
}

// Plays a whole song. The player is late by delay, plus or minus up to jitter milliseconds.
performance@ simulate(song@ s, difficulty_level@ level, double offset, double delay, double jitter, random_pcg@ rng) {
	performance p(create_targets(s, level.speed), level, offset);
	double[] times;
	for (uint i = 0; i < p.targets.length(); i++) {
		times.insert_last(p.targets[i].time + delay + (rng.nextf() * 2 - 1) * jitter);
	}
	uint next = 0;
	for (double time = 0; next < times.length(); time += 4) { // The game loop.
		if (time >= times[next]) {
			p.press(time, p.targets[next].drum);
			next++;
		}
		p.update(time);
	}
	p.update(1e12);
	check(p.perfect + p.good + p.missed == int(p.targets.length()), "every target is counted once");
	return p;
}

void run_tests() {
	random_pcg rng(4711);
	string error;

	// Reading songs.
	check(@parse_song("tempo = 100", error) == null and error == "The song has no bars.", "a song needs bars");
	check(@parse_song("title = A\nbar = L . C", error) == null and error.starts_with("Line 2"), "mistakes are found, with their line");
	check(@parse_song("drums = C4 E4 H4", error) == null, "H isn't a note");
	check(@parse_song("bar = L . C . X . . .", error) == null, "X isn't a drum");
	song@ small = parse_song("tempo = 120\r\nbar = L . r .", error);
	check(@small != null and small.bars[0].steps[2] == 2, "small letters and Windows line endings are fine");
	target@[]@ targets = create_targets(small, 1);
	check(targets.length() == 2 and targets[0].time == 4000 and targets[1].time == 5000, "the targets are where they should be");

	// Judging single keys at normal difficulty: 50 is perfect, 110 is good.
	performance p(targets, levels[1], 0);
	check(p.press(3000, 0) == STRAY, "a key without a target");
	check(p.press(3960, 0) == PERFECT, "a perfect beat, slightly early");
	check(p.press(4010, 0) == STRAY, "a target counts only once");
	check(p.press(5100, 1) == WRONG_DRUM and p.missed == 1, "the wrong drum");

	// Whole songs.
	for (uint i = 0; i < built_in_songs.length(); i++) {
		song@ s = parse_song(built_in_songs[i], error);
		check(@s != null, "built-in song " + i + ": " + error);
		for (uint j = 0; j < levels.length(); j++) {
			int exact = simulate(s, levels[j], 0, 0, 0, rng).accuracy();
			int human = simulate(s, levels[j], 0, 0, 90, rng).accuracy();
			int late = simulate(s, levels[j], 0, 200, 20, rng).accuracy();
			int calibrated = simulate(s, levels[j], 200, 200, 20, rng).accuracy();
			println(s.title + ", " + levels[j].name + ": exact player " + exact + ", human " + human + ", with slow headphones " + late + ", after calibration " + calibrated + ".");
			check(exact == 100 and calibrated == 100, "exact players get everything");
			check(late < 50, "a delay without calibration ruins the result");
		}
	}

	// Hammering on all drums must not pay.
	song@ first = parse_song(built_in_songs[0], error);
	performance hammering(create_targets(first, 1), levels[1], 0);
	for (double time = 0; time < 60000; time += 60) {
		hammering.press(time, int(time / 60) % 3);
		hammering.update(time);
	}
	check(hammering.accuracy() < 20, "hammering doesn't pay");

	// Calibration, with a few keys that are completely off.
	double[] distances;
	for (int i = 0; i < 16; i++) {
		double time = i * 600 + 180 + (rng.nextf() * 2 - 1) * 30;
		distances.insert_last(distance_to_click(i == 5 or i == 9 ? time + 250 : time, 600));
	}
	double offset;
	check(calculate_offset(distances, offset) and abs(offset - 180) < 20, "the calibration finds the delay");
	check(distance_to_click(1190, 600) == -10, "early is negative");
	distances.resize(5);
	check(!calculate_offset(distances, offset), "five keys are not enough");

	println(failures == 0 ? "All tests passed." : failures + " checks failed.");
}
```

## 11. Testing Without Ears

```
nvgt rhythm_game.nvgt -- test
```

The function `simulate` is a player made of numbers. It presses each drum with a fixed delay and a random deviation. With it, we can check statements that would be hard to check by playing:

* A player without any deviation gets 100 percent in each song and level.
* A player who varies by up to 90 milliseconds gets fewer points the stricter the level is. In "Harbor March", these are 92, 79 and 63 percent.
* A player who varies by only 20 milliseconds, but whose headphones are 200 milliseconds late, gets 0 percent. After calibration, it is 100.
* Hammering on all drums gets less than 20 percent.
* The calibration finds a delay of 180 milliseconds although two of sixteen keys are completely off.

What the simulation can't tell is whether a rhythm is fun or whether the drums sound good together. And it can't tell you the delay of your own equipment, so calibrate before you judge the game.

## 12. Ideas for Extension

1. **Separate settings:** Let the player choose the speed and the size of the windows independently. Slow music with small windows is good practice.
2. **Practice mode:** Repeat a bar until the player has played it without a mistake, and only then go on.
3. **More drums:** Add a fourth and fifth drum. Which keys are easy to reach, and which places in the stereo field can still be told apart?
4. **Call and answer without a break:** Let the player play along in the bar of the band instead of after it. The targets then have to be in the first of the two bars, and the player needs to know the song.
5. **An editor:** Let the player tap a rhythm, round each beat to the nearest step, and write the bar as text.
6. **Recorded music:** Use a finished piece of music as a sound file, and describe only the targets in the text. You need the exact tempo and the position of the first beat in milliseconds.

# Designing Accessible Audio Games

## What this page is about
A game that can be played without a picture isn't automatically a good audio game, or accessible to everybody who can't see. A blind player with small hearing loss, a player who can only use one hand, and somebody who has never played an audio game before all meet different obstacles. This page is about finding these obstacles while you design, when they are still cheap to remove.

The page mixes advice with code. The programs are small but complete, and they create their sounds with `tone_synth`, so you need no files. The advice comes from what usually goes wrong. Treat it as a starting point, and trust your players more than this page.

Some topics have their own pages. The User Interface and Accessibility Tutorial introduces windows, speech, menus and forms. The Input Cookbook contains ready classes for keys, gamepads and sensors, and the Audio Cookbook does the same for sound. For touch screens, see the pages about touch.nvgt and touch_gestures.nvgt.

## Begin with the questions of the player
Before you think about sounds or speech, write down what a player needs to know in each situation of your game. Someone who walks through a forest full of wolves asks:

* Where am I, and which way am I facing?
* What is around me, and how far away is it?
* What is dangerous right now?
* How am I doing: health, ammunition, time?
* What can I do here?
* Did my last key press work?

Then decide for each question how it is answered. There are three ways, and most games need all of them.

* **All the time**, through sounds that belong to the world: the wolf growls, the river rushes on the left.
* **At the moment when it changes**, through a short signal or a message: the bow is empty, a door has opened.
* **On request**, through a key: H speaks the health, C the coordinates.

If a question has no answer at all, players die without knowing why, which is the most common complaint about audio games. If everything is answered all the time, the important things drown.

A good test is the death of the player. Each time it happens, they should be able to say what they could have done differently.

## Tell it with sound

### Give each sound one meaning
Players learn the sounds of your game like the words of a language. That works if each sound always means the same and no two are alike.

* Sounds that call for different reactions should differ in more than one way: in pitch, in rhythm and in character. "Slightly higher" isn't enough, since not everybody hears small differences in pitch, least of all in the middle of a fight.
* A sound should fit what it stands for. Rising tones suggest gain or opening, falling tones loss or closing.
* Things that belong together should sound related. If all doors share a wooden creak, the player recognizes a new door at the first hearing.
* Every key press deserves an answer, even if nothing can happen. A dull click for "not now" is much better than silence, which could also mean that the key didn't arrive.

Offer a list of all sounds with their meanings in the main menu. `learn_game_sounds_menu` in menu.nvgt builds one for you from files. When testing, play the sounds to somebody without explaining them, and ask what they might mean.

### Turn a number into a sound
Speech is exact but slow, and it stops whatever else was being said. If the player only needs a rough idea, a sound of a tenth of a second is better. This program answers with a short tone whose pitch shows the health. A fixed tone before it tells what full health would sound like, because hardly anyone can judge the height of a single tone.

```nvgt
#include "speech.nvgt"

// The frequency for a value from 0 to 1. Equal steps of the value become equal musical steps, over two octaves.
double value_to_frequency(double value) {
	return 220 * pow(2, clamp(value, 0, 1) * 2);
}
sound@ make_value_sound(double value) {
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -10;
	synth.freq_ms(value_to_frequency(1), 50); // The reference tone.
	synth.rest_ms(80);
	synth.freq_ms(value_to_frequency(value), 120);
	return synth.write_wave_sound();
}

void main() {
	show_window("Health");
	speak("Space plays your health, H speaks it. Up and down change it. Escape exits.");
	int health = 100;
	sound@ value_sound;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int change = 0;
		if (key_pressed(KEY_UP)) change = 10;
		if (key_pressed(KEY_DOWN)) change = -10;
		health = clamp(health + change, 0, 100);
		if (key_pressed(KEY_H)) speak(health + " percent");
		if (key_pressed(KEY_SPACE) or change != 0) {
			@value_sound = make_value_sound(health / 100.0);
			value_sound.play();
		}
	}
}
```

The exact number remains available on another key. Always offer both. Some people can't tell two pitches apart at all, and they shouldn't have to.

Other properties of a sound can carry a value too. The speed of a series of beeps is easier to judge than its pitch. Volume is the worst choice, since it changes with every headphone and every noise in the room. The Audio Cookbook contains a beacon, an engine and a heartbeat that work along these lines.

### Decide what may be heard
Twelve enemies who all growl at once don't tell the player anything. A sighted player looks at the nearest one and ignores the rest. In an audio game, you have to do this for them. Give each object a value for its importance, and only let the most important ones make a sound, or make the others quieter.

```nvgt
#pragma console

class creature {
	string name;
	double distance;
	bool attacking;
	creature() {}
	creature(const string&in name, double distance, bool attacking = false) {
		this.name = name;
		this.distance = distance;
		this.attacking = attacking;
	}
	// The higher, the more the player needs to hear it.
	double importance() const {
		double result = 100 / (distance + 1);
		return attacking ? result * 3 : result;
	}
}

// Returns the creatures that should be heard, the most important first.
creature[] choose_audible(creature[] all, uint maximum) {
	creature[] chosen;
	while (chosen.length() < maximum and all.length() > 0) {
		uint best = 0;
		for (uint i = 1; i < all.length(); i++) {
			if (all[i].importance() > all[best].importance()) best = i;
		}
		chosen.insert_last(all[best]);
		all.remove_at(best);
	}
	return chosen;
}

void main() {
	creature[] forest = {creature("sleepy bear", 6), creature("wolf", 9, true), creature("owl", 3), creature("fox", 14), creature("snake", 2, true)};
	creature[] audible = choose_audible(forest, 3);
	for (uint i = 0; i < audible.length(); i++) println(audible[i].name);
}
```

This prints the snake, the wolf and the owl. The wolf is further away than the owl, but it is attacking. When you use this in a game, run it a few times per second rather than in every round. Otherwise two creatures of nearly the same importance switch on and off all the time.

Think about loudness in the same way. The footsteps of the player are heard thousands of times and may be quiet. A warning is rare and must get through. Music should leave room, and be easy to switch off.

### Leave silence
Quiet moments aren't empty. They let the player hear the drop of water at the end of the corridor, and they give the loud moments their force. They also rest the ears. Playing for an hour with constant noise at full volume is tiring for everybody and unbearable for some.

## Speak just enough

### Put the difference first
With speech, the player has to wait for the information. So the part that they don't know yet belongs at the beginning. In a list of weapons, "Sword, 12 damage, selected" lets them move on after the first word. "The selected weapon is: sword" makes them sit through the same words each time.

| Instead of | Better |
|---|---|
| You now have 20 health points left | Health 20 |
| You have moved to position 4, 7 | 4, 7 |
| There is a door to the north of you | Door, north |
| Error: you can't do that because the chest is locked | Locked |

Stories are different. There, the language is the pleasure, and nobody wants to have it shortened. Keep the two apart: short words for the controls and the fight, full sentences for the tale.

### Let the player choose the amount
A newcomer is glad about "Door, north. Press enter to open it." After an hour, the same sentence is a nuisance. Three levels are enough. Each message says from which level on it is spoken.

A second problem is messages that arrive at the same time. If each one interrupts the one before, only the last is heard, and that may be the least important. The following class solves both problems. A message may interrupt the current one only if it is at least as important. A minor message that arrives while something more important is being read is dropped, but can still be found in the history.

```nvgt
#include "speech.nvgt"

enum speech_level { LEVEL_ESSENTIAL, LEVEL_NORMAL, LEVEL_DETAILED }
enum speech_priority { PRIORITY_LOW, PRIORITY_NORMAL, PRIORITY_HIGH }

class announcer {
	speech_level level = LEVEL_NORMAL; // The player's choice.
	int per_character = 50; // The estimated milliseconds that a character takes. Offer this as an option for slow voices.
	string[] history;
	private speech_priority current = PRIORITY_LOW;
	private uint64 busy_until = 0;
	// Decides whether a message is spoken now. The time is passed in so that this can be tested without speech.
	bool accept(const string&in text, speech_priority priority, speech_level from_level, uint64 now) {
		if (from_level > level) return false;
		history.insert_last(text);
		if (history.length() > 100) history.remove_at(0);
		if (now < busy_until and priority < current) return false;
		current = priority;
		busy_until = now + text.length() * per_character;
		return true;
	}
	void say(const string&in text, speech_priority priority = PRIORITY_NORMAL, speech_level from_level = LEVEL_ESSENTIAL) {
		if (accept(text, priority, from_level, ticks())) speak(text);
	}
}

void main() {
	show_window("Announcements");
	announcer messages;
	string[] level_names = {"Only essential messages", "Normal messages", "Detailed messages"};
	int position = -1; // In the history, or -1 for none.
	speak("Press 1 for a warning, 2 for a found item, 3 for a remark. V changes the amount of speech. Comma and period go through earlier messages. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) messages.say("Look out, the ceiling is falling down!", PRIORITY_HIGH);
		if (key_pressed(KEY_2)) {
			messages.say("Lamp oil");
			messages.say("Press L to fill the lamp", PRIORITY_LOW, LEVEL_DETAILED);
		}
		if (key_pressed(KEY_3)) messages.say("A cold wind blows", PRIORITY_LOW, LEVEL_NORMAL);
		if (key_pressed(KEY_V)) {
			messages.level = speech_level((messages.level + 1) % 3);
			speak(level_names[messages.level]);
		}
		int step = 0;
		if (key_pressed(KEY_COMMA)) step = -1;
		if (key_pressed(KEY_PERIOD)) step = 1;
		if (step == 0) continue;
		int count = messages.history.length();
		if (count == 0) {
			speak("No messages yet");
			continue;
		}
		if (position < 0) position = count; // Begin after the last message.
		position = clamp(position + step, 0, count - 1);
		speak(messages.history[position]);
	}
}
```

Why does the class guess how long a message takes? Because it can't ask. Most screen readers don't tell a program whether they are speaking, so `screen_reader_is_speaking` isn't reliable. An estimate is good enough for this decision. But never let the game itself depend on such an estimate, for example by starting an attack "when the text is over". Let the player press a key to go on.

The history isn't a luxury. Speech is gone once it has been spoken, and a doorbell, a cough or a careless key press is enough to miss it. If you only want to repeat the last message, the variable `speechbuff` of speech.nvgt already contains it.

### Respect the player's own voice
People who use a screen reader have chosen its voice, and many listen at a speed at which newcomers don't understand a word. Send your texts there, and don't force another voice on them for menus and messages. `speak` of speech.nvgt does this, and uses the voice of the system if there is no screen reader. `tts_config` in the same file lets those players choose the voice and its speed.

`speak` also sends the text to a braille display. Texts for braille should be short as well, as many displays show 40 characters or fewer.

Recorded voices are wonderful for characters. For the controls, they are a trap, because they can't be sped up or read letter by letter, or translated. If you record them all the same, offer the screen reader as an alternative.

## Let the player know where they are

### Name directions in more than one way
When the player asks for an object, "12, 47" is exact but has to be worked out. "Ahead on the right, 5 steps" can be followed at once. Which one is better depends on the person and on the game. Offer several ways of naming a direction, and let the player choose: relative to their view, as a compass direction, or as on the face of a clock.

```nvgt
#pragma console

enum direction_style { STYLE_RELATIVE, STYLE_COMPASS, STYLE_CLOCK }

// The angle in degrees from the player to a point, clockwise from north. North is where y grows.
double angle_to(double dx, double dy) {
	double angle = atan2(dx, dy) * 180 / 3.14159265;
	return angle < 0 ? angle + 360 : angle;
}
// Describes where a point is, seen by a player who is facing an angle in degrees.
string describe_place(double dx, double dy, double facing, direction_style style = STYLE_RELATIVE) {
	int distance = int(round(sqrt(dx * dx + dy * dy), 0));
	if (distance == 0) return "here";
	double angle = angle_to(dx, dy);
	string steps = distance + (distance == 1 ? " step" : " steps");
	if (style != STYLE_COMPASS) angle = fmod(angle - facing + 720, 360); // Now relative to the view.
	if (style == STYLE_CLOCK) {
		int hour = int(round(angle / 30, 0)) % 12;
		return (hour == 0 ? 12 : hour) + " o'clock, " + steps;
	}
	string[] relative = {"ahead", "ahead right", "right", "behind right", "behind", "behind left", "left", "ahead left"};
	string[] compass = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
	int sector = int(round(angle / 45, 0)) % 8;
	return (style == STYLE_COMPASS ? compass[sector] : relative[sector]) + ", " + steps;
}

void main() {
	// The player faces east. The well is 3 steps to the north and 4 to the east.
	println("Well: " + describe_place(4, 3, 90));
	println("Well: " + describe_place(4, 3, 90, STYLE_COMPASS));
	println("Well: " + describe_place(4, 3, 90, STYLE_CLOCK));
}
```

The three lines say "ahead left, 5 steps", "northeast, 5 steps" and "11 o'clock, 5 steps". Again, the most important word comes first.

### Tools for orientation
These help in nearly every game with a map. Choose the ones that fit yours.

* **A sound for each kind of ground.** Then the player knows without a word that they have left the path.
* **Fixed points.** A fountain that can be heard from everywhere in the village is worth more than ten coordinates. Place one in each area.
* **Signs of the walls.** A change of the echo, or a soft sound when a side passage opens, saves the player from bumping along the wall.
* **A key that describes the surroundings.** Name the place, the exits, and then the objects from near to far. Stop after a few and offer the rest on another press.
* **A key that looks in one direction** without walking there, up to the next obstacle.
* **A beacon** that the player can put on a goal or on the way back. The Audio Cookbook has one under the title "Guide the player to a target".
* **Steps with a fixed angle.** Turning by 45 degrees at a time is much easier to follow than turning smoothly. If your game needs smooth turning, add a key that snaps to the next compass direction.

Front and behind are hard to tell apart, even with HRTF. If it matters, make a difference that doesn't depend on the ear, such as a duller sound for what is behind. The Audio Cookbook shows how.

## Teach inside the game

### Let the player do it
Few people read a manual before they play, and nobody can remember twenty keys that are read out in a row. Introduce one thing at a time, when it is needed, and have the player do it at once. A first level in which nothing can go wrong is the best manual.

A lesson consists of an instruction and a condition that ends it. If the player doesn't manage it, the program repeats the instruction after a while, in other words and with more detail.

```nvgt
#include "speech.nvgt"

class lesson {
	string instruction, hint, praise;
	int key;
	int times; // How often the key must be pressed.
	lesson() {}
	lesson(const string&in instruction, const string&in hint, const string&in praise, int key, int times = 1) {
		this.instruction = instruction;
		this.hint = hint;
		this.praise = praise;
		this.key = key;
		this.times = times;
	}
}

class tutorial {
	lesson[] lessons;
	int patience = 12000; // Milliseconds until the hint.
	private uint index = 0;
	private int done = 0;
	private uint64 last_help = 0;
	bool get_finished() const property { return index >= lessons.length(); }
	string start(uint64 now) {
		index = 0;
		done = 0;
		last_help = now;
		return lessons[0].instruction;
	}
	// Tells the tutorial what the player did. Returns what should be spoken, or an empty string.
	string press(int key, uint64 now) {
		if (finished or key != lessons[index].key) return "";
		last_help = now;
		if (++done < lessons[index].times) return "";
		string text = lessons[index].praise;
		index++;
		done = 0;
		if (!finished) text += " " + lessons[index].instruction;
		return text;
	}
	string update(uint64 now) {
		if (finished or now - last_help < uint64(patience)) return "";
		last_help = now;
		return lessons[index].hint;
	}
}

void main() {
	show_window("First steps");
	tutorial course;
	course.lessons = {
		lesson("Walk to the right with the right arrow.", "The right arrow is one of the four keys that stand apart, at the lower right of most keyboards. Press it three times.", "Good, you hear your steps.", KEY_RIGHT, 3),
		lesson("There is a crate in your way. Jump over it with space.", "Space is the wide key in the lowest row.", "Over it!", KEY_SPACE),
		lesson("Press H to hear your health.", "H is in the middle row. Any time you want to know how you are, press it.", "100 percent. That was all.", KEY_H)
	};
	speak(course.start(ticks()) + " Escape skips the lessons.");
	while (!course.finished) {
		wait(5);
		string text = course.update(ticks());
		int[]@ pressed = keys_pressed();
		if (pressed.find(KEY_ESCAPE) >= 0) break;
		for (uint i = 0; i < pressed.length() and text.empty(); i++) text = course.press(pressed[i], ticks());
		if (!text.empty()) speak(text);
	}
	speak("Now the game would begin.");
	wait(2000);
}
```

Note what the program doesn't do. It doesn't scold the player for a wrong key, and it doesn't lock them in, as escape leads out. In your own game, let the lessons ask for actions rather than fixed keys, and speak the name of the key that the player has configured.

### Help at any time
* Make F1 tell the keys that work in the current situation, not all keys of the game.
* Let players repeat the tutorial from the main menu. Somebody who comes back after a year will be glad.
* Say something about a new item when it is picked up for the first time, and never again unless asked.
* Mention headphones at the beginning if your game needs stereo, and offer a short test that plays a sound on the left and on the right. Swapped headphones are more common than one would think.

## Difficulty is not one number

### Separate the parts
"Easy, normal, hard" mixes things that have nothing to do with each other. One player reacts slowly but plans brilliantly. Another gets lost in mazes but wins every fight. If the parts can be set separately, each of them finds a game that is hard where they enjoy it. Good candidates are the time to react, the damage that enemies do, how much help there is with orientation, the number of enemies, and the speed of the game.

Offer a few prepared combinations for those who don't want to decide. Allow changes in the middle of the game, because before the first fight, nobody knows how hard "hard" is. And use neutral names. A player who needs more time doesn't need to be called a baby for it.

### Help that comes by itself
A game can notice that somebody is stuck. After a few defeats at the same place, it can become a little easier, or offer to.

```nvgt
#pragma console

class challenge {
	double reaction_time = 800; // Milliseconds that the player has to dodge.
	double fastest = 450, slowest = 1600;
	bool adaptive = true; // Some players want to fail until they manage it. Let them.
	private int losses = 0, wins = 0;
	void finished(bool won) {
		if (!adaptive) return;
		losses = won ? 0 : losses + 1;
		wins = won ? wins + 1 : 0;
		if (losses >= 2) change(1.15); // Failing twice in a row gives 15 percent more time.
		else if (wins >= 3) change(0.92); // It becomes harder later, and more gently.
	}
	private void change(double factor) {
		reaction_time = clamp(reaction_time * factor, fastest, slowest);
		losses = 0;
		wins = 0;
	}
}

void main() {
	challenge fight;
	bool[] results = {false, false, false, false, true, true, true};
	for (uint i = 0; i < results.length(); i++) {
		fight.finished(results[i]);
		println((results[i] ? "Won. " : "Lost. ") + "Time to react: " + round(fight.reaction_time, 0) + " milliseconds");
	}
}
```

Don't keep this secret. A line in the options such as "The game adapts to you" is honest, and it lets proud players switch it off. If there are high scores, note which settings were used rather than excluding anybody.

## Time and speed

### A speed for the whole game
Speed is what shuts out most players. Older people, beginners, people who listen to slow speech and people with limited movement all need more time. Yet the rules don't have to change for this. If everything in the game world takes its time from one clock, a single option slows the whole world down.

```nvgt
#include "speech.nvgt"

// A clock for the game world. It can run slower or faster than real time and be paused.
class game_clock {
	double speed = 1;
	bool paused = false;
	private double now = 0;
	private uint64 last;
	game_clock(uint64 real_time) { last = real_time; }
	// Call this once per round with ticks().
	void update(uint64 real_time) {
		double passed = real_time - last;
		last = real_time;
		if (passed > 100) passed = 100; // After a hang, the world shouldn't jump.
		if (!paused) now += passed * speed;
	}
	double get_time() const property { return now; } // In milliseconds of the game world.
}

void main() {
	show_window("Speed");
	speak("An arrow flies toward you. Press space when it is there. Plus and minus change the speed. Escape exits.");
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -8;
	synth.freq_ms(500, 60);
	sound@ whistle = synth.write_wave_sound();
	game_clock clock(ticks());
	double start = 3000, last_whistle = 0; // The arrow is shot at this time of the game world.
	const double flight = 1500;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		clock.update(ticks());
		double change = 0;
		if (key_pressed(KEY_EQUALS) or key_pressed(KEY_NUMPAD_PLUS)) change = 0.1;
		if (key_pressed(KEY_MINUS) or key_pressed(KEY_NUMPAD_MINUS)) change = -0.1;
		if (change != 0) {
			clock.speed = clamp(clock.speed + change, 0.3, 1.5);
			speak(round(clock.speed * 100, 0) + " percent");
		}
		double way = (clock.time - start) / flight; // From 0 when it is shot to 1 when it arrives.
		if (way >= 0 and way < 1 and clock.time - last_whistle >= 150) {
			last_whistle = clock.time;
			whistle.pitch = 100 + way * 100; // The higher, the nearer.
			whistle.stop();
			whistle.play();
		}
		bool struck = key_pressed(KEY_SPACE);
		if (way < 0 or !struck and way < 1.15) continue; // Not shot yet, or still on its way.
		if (!struck) speak("Hit");
		else if (way > 0.85) speak("Blocked!");
		else speak("Too early");
		start = clock.time + 2000;
	}
}
```

Sounds need care here. If you lower the pitch of everything along with the speed, the world sounds sleepy, and signals change their meaning. As in this example, leave the sounds as they are and only change when they are played.

### Time to read, time to think
* Let the player pause everywhere, also in the middle of a fight. In the pause, they should still be able to ask for their status.
* Don't let messages pass by on their own. Wait for a key.
* If a decision has a time limit, say so beforehand, and make the limit an option.
* Save often, or let the player save anywhere. Somebody who tires quickly shouldn't lose half an hour. The page about save_game.nvgt helps with this.

## Players who hear differently

### Hearing with one ear
Some players hear with one ear only, or much better with one than with the other. Others use a single earphone to stay aware of their surroundings, or a phone with one speaker. With stereo sound, half the world is missing for them. Offer a mono option. The audio engine can do this for a whole mixer with a single node.

But mono alone isn't enough. As the direction is lost, it has to be told in another way. In this example, the sound of what is on the left is lower, and that of what is on the right is higher.

```nvgt
#include "speech.nvgt"

// The pitch in percent for a direction from -1 for left to 1 for right, up to four semitones each way.
float side_pitch(double side) {
	return 100 * pow(2, clamp(side, -1, 1) * 4 / 12.0);
}

void main() {
	show_window("One ear");
	mixer world; // All sounds of the game world play through this mixer.
	audio_stereo_width_node width;
	world.effects_chain.add_node(width);
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -8;
	synth.freq_ms(440, 150);
	sound@ thing = synth.write_wave_sound();
	thing.set_mixer(world);
	bool mono = false;
	int side = 0;
	speak("Left, down and right play something on the left, in the middle and on the right. M switches between stereo and mono. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_M)) {
			mono = !mono;
			width.width = mono ? 0 : 1;
			speak(mono ? "Mono. Low means left, high means right" : "Stereo");
		}
		bool play = true;
		if (key_pressed(KEY_LEFT)) side = -1;
		else if (key_pressed(KEY_RIGHT)) side = 1;
		else if (key_pressed(KEY_DOWN)) side = 0;
		else play = false;
		if (!play) continue;
		thing.stop();
		thing.pan = mono ? 0 : side * 25;
		thing.pitch = mono ? side_pitch(side) : 100.0;
		thing.play();
	}
}
```

In mono, the pan is set to 0 as well. The node takes the average of both channels, so without this, sounds from the side would be quieter than those from the middle.

### Losing high or low tones
With age, high tones disappear first. A signal at 8000 hertz doesn't exist for many adults, and one at 60 hertz doesn't exist on small speakers. Keep important signals between about 300 and 3000 hertz, and let them consist of more than a single pure tone.

Offer separate volumes for speech, signals, the world and music. Hearing aids often make it hard to pick one sound out of many, so "music off, signals loud" can make the difference between playing and giving up. The Audio Cookbook has a ready class for this under "Volume options for each kind of sound".

### When a sound isn't enough
Give important sounds a second way to reach the player. A text that names the sound can be spoken, shown in the window and sent to a braille display. With a gamepad, vibration is another. If everything runs through one function, no sound is forgotten.

```nvgt
#include "speech.nvgt"

class signal {
	string caption;
	sound@ audio;
	uint64 last_caption = 0;
	signal(const string&in caption, double frequency) {
		this.caption = caption;
		tone_synth synth;
		synth.waveform_type = 4;
		synth.volume = -8;
		synth.freq_ms(frequency, 120);
		@audio = synth.write_wave_sound();
	}
}

class signal_player {
	bool captions = false; // The player's choice.
	int repeat_after = 3000; // The same caption isn't shown again within this time.
	// Whether the caption is due. Separate from play, so that it can be tested without sound.
	bool caption_due(signal& s, uint64 now) {
		if (!captions or s.last_caption > 0 and now - s.last_caption < uint64(repeat_after)) return false;
		s.last_caption = now;
		return true;
	}
	void play(signal& s, const string&in place = "") {
		s.audio.stop();
		s.audio.play();
		if (caption_due(s, ticks())) speak(s.caption + (place.empty() ? "" : ", " + place), false);
	}
}

void main() {
	show_window("Captions");
	signal wolf("Wolf growls", 200), door("Door opens", 500);
	signal_player signals;
	speak("Press 1 for a wolf, 2 for a door, C to switch captions. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) signals.play(wolf, "left");
		if (key_pressed(KEY_2)) signals.play(door, "ahead");
		if (key_pressed(KEY_C)) {
			signals.captions = !signals.captions;
			speak(signals.captions ? "Captions on" : "Captions off");
		}
	}
}
```

The pause between two equal captions is important. A wolf that growls every second would otherwise fill the whole braille display.

A player who is deaf and blind reads everything in braille, and needs time for it. Fast action is hardly possible that way. But a game that is played in turns, tells everything as text and waits for the player works without any change. If you make such a game, check that no information exists only as a sound.

## Players who move differently

### Few keys, no hurry
* Let players change all keys, and offer the most important actions on a gamepad as well. The Input Cookbook contains both.
* Don't require keys to be held together. If it can't be avoided, offer a switch, as in "Switch instead of hold" in the Input Cookbook.
* Avoid hammering. If ten quick presses open a door, holding the key should open it too.
* Keep the main actions together, so that they can be reached with one hand, on the left as well as on the right side of the keyboard.
* Someone whose hand trembles may press a key twice. For actions that cost something, ignore a second press within a short time, and make that time an option.
* Tilting, shaking and gestures with several fingers always need an alternative.

### Playing with a single key
Some people operate their computer with one switch, which they press with a hand, a foot or the head. For them, the program goes through the choices by itself, and a press takes the current one. This is called scanning. It isn't much work, and it suits all games that are played in turns.

```nvgt
#include "speech.nvgt"

class scanner {
	string[] choices;
	int interval; // Milliseconds for each choice. The player must be able to change this.
	private uint index = 0;
	private uint64 next_time = 0;
	scanner(string[] choices, int interval = 1800) {
		this.choices = choices;
		this.interval = interval;
	}
	// Returns to the first choice. The next update announces it.
	void restart(uint64 now) {
		index = choices.length() - 1;
		next_time = now;
	}
	// Returns true if there is a new choice to announce.
	bool update(uint64 now) {
		if (now < next_time) return false;
		index = (index + 1) % choices.length();
		next_time = now + interval;
		return true;
	}
	string get_current() const property { return choices[index]; }
}

void main() {
	show_window("One switch");
	string[] actions = {"Attack", "Defend", "Drink a potion", "Flee"};
	scanner menu(actions);
	speak("Press space when you hear what you want to do. Escape exits.");
	menu.restart(ticks() + 4000);
	bool started = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (menu.update(ticks())) {
			started = true;
			speak(menu.current);
		}
		if (!key_pressed(KEY_SPACE) or !started) continue;
		speak("You chose: " + menu.current);
		started = false;
		menu.restart(ticks() + 2500); // Time to hear the result.
	}
}
```

Special switches usually appear to the computer as a key such as space or enter, or as a mouse button. So let the player choose which key it is.

## Players who see
Audio games are also played by people who see a little, by sighted friends and family, and by those who are losing their sight and are looking for something new. An empty black window tells them that the program has crashed. A few lines of large text are enough to include them.

```nvgt
#include "speech.nvgt"

bool dark = true; // White on black, or black on white.

// Shows a text in the window and speaks it.
void tell(const string&in text) {
	uint back = dark ? 0 : 255, front = dark ? 255 : 0;
	window.clear(back, back, back);
	int width = get_window_width() - 40; // A margin of 20 pixels on each side.
	window.draw_text_wrapped(text, 20, 20, width, front, front, front);
	speak(text);
}

void main() {
	show_window("Large text");
	if (window.font !is null) window.font.set_size(40);
	string text = "The bridge is broken. You hear water far below. Press C to change the contrast, or escape to exit.";
	tell(text);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5); // This also shows what has been drawn.
		if (key_pressed(KEY_C)) {
			dark = !dark;
			tell(text);
		}
	}
}
```

* Use large letters, and let the player change the size.
* Use strong contrast. White on black glares less for many, but some need the opposite, so offer both.
* Never let anything depend on a color alone. Write "Health low" rather than only painting the number red.
* Don't let the screen flash. Quick flashes can cause seizures in some people.
* Show the same information as the speech, not less and not more. Then a sighted and a blind person can play together and talk about it.

## A game that is easy to understand
Every player profits from clear rules, and for people who find it hard to concentrate or remember, they decide whether the game can be played at all.

* Use the same key for the same thing everywhere. If escape goes back in one menu, it must not end the game in another.
* Tell the player the current goal on a key press. After a week's break, nobody remembers what the old woman wanted.
* Use one name for each thing. If the "amulet" is called "pendant" elsewhere, players look for a second object.
* Ask before something is lost forever, and only then.
* Warn about sudden loud noises in the description of a horror game, and offer to soften them.

## The first two minutes
Many players leave before the game has begun, because they can't get through the beginning. Go through this part with special care.

1. The program starts and speaks at once, even if it is still loading. Silence sounds like a crash.
2. If neither a screen reader nor a voice is available, the window shows a text.
3. The first text says how to go on: "Main menu. Use the arrows and enter."
4. The volume is moderate. A loud introduction makes the screen reader inaudible, and with it the option that would lower the volume.
5. The introduction can be skipped with any of the usual keys.
6. The options are available in the main menu before the first game, and they are saved.
7. A new game leads into a situation where the player can try things out safely.

## Test with players

### What you can do on your own
You know your game too well. You know that the hum on the left is the generator, since you put it there. A few experiments make up for some of this.

* Play with the screen switched off, not just with closed eyes. You will otherwise open them more often than you think.
* Play with a screen reader, and also without one. NVDA for Windows is free.
* Play with one earphone, at low volume, and next to a running washing machine.
* Play with one hand. Then change the hand.
* Ask the game for things that you know. Do you get the answer without your knowledge?
* Leave the game alone for two weeks, then start it again.

### What only others can show
Find people early, when changing something doesn't hurt yet. Three or four are enough for the first round, and they will find most of the big problems. Choose them to be different: somebody with a lot of experience with audio games, a beginner, somebody who isn't technical. If you can't find testers among your friends, ask in the communities where audio games are discussed. If you see and make a game for blind people, their judgment counts for more than yours from the first day.

While they play, the most important rule is to be quiet. Don't explain anything and don't help, however hard it is. Each moment where you want to say something is a fault in the game. Ask them to think aloud, and write down where they hesitate.

Afterwards, ask open questions: What did you hear? What were you trying to do there? What did you expect? "Did you like it?" only brings you politeness. If several people suggest different solutions for the same place, they probably agree about the problem, even if none of the solutions is right.

### Let the program take notes
Testers can't always say where they got stuck. A simple record helps. It notes what happened and when, in a file that the tester can read and then send to you.

```nvgt
#pragma console

class play_record {
	private string[] lines;
	private uint64 start;
	play_record(uint64 now) { start = now; }
	void note(const string&in what, uint64 now) {
		uint64 seconds = (now - start) / 1000;
		lines.insert_last(seconds + " s: " + what);
	}
	string get_text() const property { return join(lines, "\r\n") + "\r\n"; }
	bool save(const string&in filename) { return file_put_contents(filename, text); }
}

void main() {
	play_record record(ticks());
	record.note("Level 1 begins", ticks());
	wait(1100);
	record.note("Player died, killed by the wolf at 12, 4", ticks());
	record.note("Help opened", ticks());
	println(record.text);
	// In a game: record.save("play record.txt");
}
```

If you read "killed by the wolf at 12, 4" in every record, you know where to look. Tell the testers what is noted. Never record typed text, and never send anything without asking.

## Checklist
Go through this list before each release. Not every point fits every game, but for each no, you should have a reason.

### Information
* Each important question of the player has an answer: through sound, through a message or through a key.
* No two sounds with different meanings can be confused, and there is a list to learn them.
* Every key press has an audible result.
* The player can tell why they lost.

### Speech
* Messages begin with the important word.
* The amount of speech can be set.
* Earlier messages can be heard again.
* The screen reader of the player is used, and there is a voice for those without one.
* Nothing waits for the end of a spoken text except the player.

### Sound
* Speech, signals, world and music have their own volumes.
* There is a mono option, and in mono, directions are told in another way.
* No important sound consists only of very high or very low tones.
* The game isn't louder at the start than the screen reader.

### Controls
* All keys can be changed, and the change is saved.
* No action needs keys that belong to screen readers.
* Nothing must be held, hammered or pressed together without an alternative.
* The game pauses when its window loses the focus, and can be paused at any time.
* Escape works the same everywhere.

### Time and difficulty
* The speed or the time to react can be set.
* Difficulty can be changed during the game, and its parts separately.
* The game can be saved often enough.

### Beginning
* The program speaks within a moment after it has been started.
* The first lessons teach by doing, can be skipped and can be repeated.
* A stranger has started the game and played it for ten minutes without any help from you.

If you can only do three things from this page, let players change the keys, let them change the speed, and watch somebody else play. The third will tell you what the fourth should be.

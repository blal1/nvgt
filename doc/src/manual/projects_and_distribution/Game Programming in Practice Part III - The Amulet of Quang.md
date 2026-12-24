# Game Programming in Practice Part III: The Amulet of Quang

This is the last of three tutorials in which you build a complete game. It assumes that you have worked through the first two.

## 1. Introduction

In Part I you met the basic elements of a script. In Part II you learned to find the game state, to write a game loop, and to define a class. Both games fit into a few hundred lines, and you could keep all of it in your head.

Larger games don't fit in anyone's head. This tutorial is about dividing a program into parts that you can understand one at a time. The result is a small adventure game, but also a set of modules for music, sound, speech, items and maps that you can take along into your next project.

## 2. The Name of the Game

Long ago, the Kingdom of Quang was swallowed by the sea. The story goes that its two rulers fell out over the last honey cake, that neither would admit to having eaten it, and that the war which followed left nothing standing. The wizards of Quang had seen it coming. Before the end, they stored everything they knew in a single piece of jewelry: **the Amulet of Quang**.

You are an agent of a government so secret that it doesn't know about you either. You have been lowered into the ruins to bring the amulet back.

## 3. Let's Get Serious

Behind the story, there is a program to write. What does it have to do?

* The player walks through areas, which consist of floor and walls. Each area can have its own music.
* There are items in the areas. The player is told about items they can see, and can examine them, pick some of them up, and use them.
* Items that were picked up are kept in an inventory, from which they can be used too.
* The player can pause the game, change the volume of the music, and ask for help.

## 4. Designing the Interface

### Exercise

The list says what the player can do, but not how. Decide the following before you read on:

1. How does the player walk? What happens if they hold the key down?
2. How do they know that they have moved, or that they have walked into a wall?
3. When are they told about an item, and what exactly does the message say?
4. Which keys examine, take and use an item?
5. Which keys are for the inventory?
6. How does the player pause, get help and quit?

### Interface Specification

There are many good answers. These are ours:

* **Walking:** The arrow keys walk one step. If a key is held down, another step follows every half second. Pressing the key repeatedly is faster.
* **Footsteps:** Each step makes a sound. If the directions in which the player can go on have changed, a different footstep is used. So someone walking down a corridor hears that they are passing an opening. Walking into a wall has its own sound.
* **Seeing:** The player can see an item if it is directly north, east, south or west of them, with no wall in between. The message contains its name, distance and direction, as in "a rusty key, 3 steps north".
* **Looking:** `L` describes the area and everything in sight. This also happens when the player enters an area. After a step, only what has newly come into view is announced: walking north can only reveal things in the east and west.
* **Items on the ground:** On reaching an item, the player hears a sound and its name. `X` examines it, `T` takes it, and space uses it.
* **Inventory:** Tab moves through the items the player carries. `I` examines the selected one, and `U` uses it.
* **Other keys:** `P` pauses, page up and page down change the volume of the music, `F1` reads out the keys, and escape quits.

The rule about seeing deserves a closer look. The simplest solution would be to read out everything in the area after every step, and the player would quickly stop listening. In an audio game, messages take time. Say what is new, and let the player ask for the rest.

## 5. Music

When the player enters another area, the music should change, and it sounds better if it fades than if it breaks off.

### Exercise

Write the following function. It moves the volume of a sound from one value to another over the given number of milliseconds. If the last argument is true, the player can cut it short by pressing space, and the function then returns true.

```NVGT
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable)
```

### Solution

```NVGT
// Returns true if the player interrupted the fade by pressing space
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable) {
	timer t;
	while (t.elapsed < time) {
		noise.volume = start_volume + (end_volume - start_volume) * t.elapsed / time;
		wait(10);
		if (interruptable and key_pressed(KEY_SPACE)) {
			return true;
		}
	}
	noise.volume = end_volume;
	return false;
}
```

The timer tells us how far we have got, from 0 to 1, as `t.elapsed / time`. We add that share of the difference to the start volume. Because the volume depends on the time that has really passed, the fade takes the right time even if a `wait` is late.

Now for the module itself. A module is a group of variables and functions that belong together. This one has everything to do with music:

```NVGT
sound music; // The one sound object used for all music
int music_volume = -15; // Chosen by the player, in decibels

// Changes the music, fading the old track out and the new one in
void music_change(string music_file) {
	music_stop();
	if (music_file.empty() or !music.stream(music_file)) {
		return; // This area has no music, or the file is missing
	}
	music.volume = -50;
	music.play_looped();
	fade(music, -50, music_volume, 500, false);
}

// Fades out the music
void music_stop() {
	if (music.playing) {
		fade(music, music_volume, -50, 500, false);
		music.stop();
	}
}

// Pauses the music abruptly
void music_pause() {
	if (music.playing) {
		music.pause();
	}
}

// Resumes the music where it was paused
void music_resume() {
	if (music.paused) {
		music.play_looped();
	}
}

// Makes the music louder or quieter by the given number of decibels
void music_adjust(int change) {
	int old_volume = music_volume;
	music_volume = clamp(music_volume + change, -50, 0);
	if (music.playing) {
		fade(music, old_volume, music_volume, 200, false);
	}
}
```

The rest of the game never touches the variable `music`. It calls `music_change`, and doesn't need to know that this involves two fades and an object of the class `sound`. If you later decide on a different way to play music, this is the only place you have to change.

`stream` is a relative of `load`. While `load` reads the whole file into memory, `stream` reads it bit by bit as it is played, which suits long pieces of music.

After `pause`, a call to `play_looped` goes on from the same place. After `stop`, it starts from the beginning. The property `paused` tells us which of the two applies.

You can try the module on its own. Create a folder for the game, and generate the placeholder sounds from section 8 in it. Then run this script. The keys 1 and 2 switch between two pieces of music, and page up and page down change the volume:

```NVGT
// Returns true if the player interrupted the fade by pressing space
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable) {
	timer t;
	while (t.elapsed < time) {
		noise.volume = start_volume + (end_volume - start_volume) * t.elapsed / time;
		wait(10);
		if (interruptable and key_pressed(KEY_SPACE)) {
			return true;
		}
	}
	noise.volume = end_volume;
	return false;
}

sound music; // The one sound object used for all music
int music_volume = -15; // Chosen by the player, in decibels

// Changes the music, fading the old track out and the new one in
void music_change(string music_file) {
	music_stop();
	if (music_file.empty() or !music.stream(music_file)) {
		return; // This area has no music, or the file is missing
	}
	music.volume = -50;
	music.play_looped();
	fade(music, -50, music_volume, 500, false);
}

// Fades out the music
void music_stop() {
	if (music.playing) {
		fade(music, music_volume, -50, 500, false);
		music.stop();
	}
}

// Pauses the music abruptly
void music_pause() {
	if (music.playing) {
		music.pause();
	}
}

// Resumes the music where it was paused
void music_resume() {
	if (music.paused) {
		music.play_looped();
	}
}

// Makes the music louder or quieter by the given number of decibels
void music_adjust(int change) {
	int old_volume = music_volume;
	music_volume = clamp(music_volume + change, -50, 0);
	if (music.playing) {
		fade(music, old_volume, music_volume, 200, false);
	}
}

void main() {
	show_window("Music test");
	music_change("hall.wav");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) {
			music_change("hall.wav");
		}
		if (key_pressed(KEY_2)) {
			music_change("vault.wav");
		}
		if (key_pressed(KEY_PAGEUP)) {
			music_adjust(5);
		}
		if (key_pressed(KEY_PAGEDOWN)) {
			music_adjust(-5);
		}
	}
	music_stop();
}
```

Our `fade` makes the game wait until it is finished. For this game, that is fine: half a second of silence between two areas feels like a transition. In Windows Attack it would have been a disaster, for reasons you know from Part II. There, you would use the method `set_fade` of the class `sound`, which fades in the background. Be aware that it doesn't use decibels. Its volumes are factors, so 1 is the full volume, 0.5 is half the amplitude, and 0 is silence.

## 6. Sound Effects

The next module plays sound effects through a sound pool:

```NVGT
sound_pool pool; // The sound pool used for all sound effects

// Plays a sound in the center of the stereo field
void sound_play_centered(string filename) {
	pool.play_stationary(filename, false); // Not looping
}

// Pauses all sounds
void sound_pause_all() {
	pool.pause_all();
}

// Resumes the looping sounds
void sound_resume_all() {
	pool.resume_all();
}

// Gets rid of all sounds at once
void sound_purge() {
	pool.destroy_all();
}
```

These functions are so short that you may wonder what they are good for. They keep the decision to use a sound pool in one place. They also give you a place to add things, such as a setting for the volume of all effects.

A limitation to know about: at present, the sound pool continues only looping sounds after a pause. An effect that is playing when the player pauses is not resumed. With sounds as short as footsteps, nobody will notice.

### Exercise

Items could make sounds: a humming amulet, or water dripping by the door. Add a function `sound_play_2d` that plays a looping sound at a position, and a function `sound_move_listener`. Windows Attack shows how both are done. Which existing function has to call the second one?

## 7. Speech

The speech module has three functions:

```NVGT
tts_voice voice; // The voice used for all in-game messages

// Speaks some text after whatever is being spoken now
void voice_speak(string text) {
	voice.speak(text);
}

// Speaks some text at once, interrupting whatever is being spoken
void voice_speak_immediately(string text) {
	voice.speak_interrupt(text);
}

// Silences the voice
void voice_stop() {
	voice.stop();
}
```

The first adds a message to the queue, so that it is spoken after the others. The second interrupts everything. When should you use which? Answers to a key press should interrupt, because the player wants to know now. Messages that follow from one event, such as three items that come into view together, should be queued, or only the last would be heard.

If you prefer to use the player's screen reader, include `speech.nvgt` and use its functions `speak` and `stop_speech` in this module. No other part of the game will need to change. That is what modules are for.

## 8. Sound Design

### Exercise

List the sounds the specification asks for.

**Solution:**

* An ordinary footstep: `step.wav`
* A footstep when the possible directions have changed: `step_alert.wav`
* A bump into a wall: `wall.wav`
* Reaching an item: `item.wav`
* Music for the two areas we will build: `hall.wav` and `vault.wav`

As before, this script writes placeholders. Save it as `make_sounds.nvgt` in the folder of the game, and run it once:

```NVGT
// Writes the placeholder sounds for The Amulet of Quang into the current folder.
void beep(string filename, double frequency, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.set_edge_fades(2, length / 2);
	synth.freq_ms(frequency, length);
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

// Writes a row of long notes, each with its fifth, that can be looped as background music.
void drone(string filename, string[]@ low, string[]@ high) {
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -14;
	synth.set_edge_fades(400, 400);
	for (uint i = 0; i < low.length(); i++) {
		// Writing a note does not move the cursor, so these two sound together.
		synth.note_ms(low[i], 2000);
		synth.note_ms(high[i], 2000);
		synth.rest_ms(2000); // Now step past them.
	}
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	beep("step.wav", 110, 60, 4, -8);
	beep("step_alert.wav", 165, 90, 4, -3);
	beep("wall.wav", 70, 150, 2, -10);
	beep("item.wav", 880, 350, 3, -8);
	drone("hall.wav", {"D3", "C3", "A2", "D3"}, {"A3", "G3", "E3", "A3"});
	drone("vault.wav", {"E3", "G3", "F#3", "E3"}, {"B3", "D4", "C#4", "B3"});
	alert("Done", "The sounds are ready.");
}
```

## 9. Inventory

The inventory is an array of handles to items, plus the position of the selected one:

```NVGT
item@[] inventory; // Handles to the items the player carries
int inventory_position = -1; // Index of the selected item, -1 if none is selected

void inventory_add(item@ entry) {
	inventory.insert_last(entry);
}

// Returns true on success, false if the player does not have the item
bool inventory_remove(item@ entry) {
	for (uint i = 0; i < inventory.length(); i++) {
		if (@inventory[i] == @entry) {
			inventory.remove_at(i);
			inventory_position = -1; // The old selection may be gone
			return true;
		}
	}
	return false;
}

// Returns the selected item, or null
item@ inventory_current() {
	if (inventory_position < 0) {
		return null;
	}
	return inventory[inventory_position];
}

// Selects the next item, starting over after the last one
void inventory_cycle() {
	if (inventory.length() == 0) {
		return;
	}
	inventory_position = (inventory_position + 1) % inventory.length();
}
```

Here again, the value -1 stands for "none".

`inventory_cycle` uses the remainder of a division to get back to the start. With three items, the positions run 0, 1, 2, and then (2 + 1) % 3 is 0 again.

`inventory_remove` compares handles with `@` on both sides. That asks whether they refer to the same object, not whether two objects have the same content. If there are two identical keys, we still remove the right one.

## 10. Items

```NVGT
class item {
	string name; // Spoken when the item is spotted, reached or selected
	string description; // Spoken when the item is examined
	bool takeable; // Whether the player can pick it up

	item(string name, string description, bool takeable) {
		this.name = name;
		this.description = description;
		this.takeable = takeable;
	}
}
```

An item is anything the player can do something with. That includes doors, which is why there is a property that says whether it can be picked up.

The class doesn't contain what happens when an item is used, because this is different for each one and has to do with the story. We will deal with that in section 15.

## 11. Areas

An area is a rectangle of tiles. x grows toward the east, y toward the north, and the southwest corner is 0, 0. For each tile we need to know whether it is a wall, and which item is on it, if any:

```NVGT
class area {
	int size_x; // East-west size
	int size_y; // North-south size
	bool[][] walls; // true for a wall, false for floor
	item@[][] items; // null where there is no item
	string description; // Spoken when entering or looking around
	string music_file; // Empty for no music

	area(int size_x, int size_y, string description, string music_file = "") {
		this.size_x = size_x;
		this.size_y = size_y;
		this.description = description;
		this.music_file = music_file;
		walls.resize(size_x);
		items.resize(size_x);
		for (int x = 0; x < size_x; x++) {
			walls[x].resize(size_y);
			items[x].resize(size_y);
			for (int y = 0; y < size_y; y++) {
				walls[x][y] = false;
			}
		}
	}

	void add_wall(int x, int y) {
		walls[x][y] = true;
	}

	// Pass null to remove whatever is there
	void set_item(int x, int y, item@ entry) {
		@items[x][y] = entry;
	}

	bool get_wall(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) {
			return true; // Everything outside the area is solid
		}
		return walls[x][y];
	}

	item@ get_item(int x, int y) {
		return items[x][y];
	}
}
```

`bool[][]` is an array of arrays, so `walls[x][y]` is a single tile. Every one of the inner arrays has to be given its size, which is why there is a loop in the constructor. The handles in `items` are null to begin with.

`get_wall` returns true for everything outside of the area. This saves us from building a wall around each one. It also means that we never have to check anywhere else whether a position is valid: the player can't walk onto a wall, so they can't leave the area.

The argument `music_file` has a default value. If you leave it out, the area has no music.

## 12. Player Position

```NVGT
area@ player_area; // The area the player is in
int player_x; // Grows toward the east
int player_y; // Grows toward the north
```

The position alone would not be enough, because every area has a tile 2, 3.

## 13. Looking Around

```NVGT
// Announces every item in a straight line from the player, up to the first wall
void look(int x_increment, int y_increment) {
	string direction;
	if (y_increment > 0) {
		direction = "north";
	} else if (y_increment < 0) {
		direction = "south";
	}
	if (x_increment > 0) {
		direction += "east";
	} else if (x_increment < 0) {
		direction += "west";
	}

	int distance = 1;
	int x = player_x + x_increment;
	int y = player_y + y_increment;
	while (!player_area.get_wall(x, y)) {
		item@ found = player_area.get_item(x, y);
		if (@found != null) {
			voice_speak(found.name + ", " + distance + (distance == 1 ? " step " : " steps ") + direction + ".");
		}
		distance++;
		x += x_increment;
		y += y_increment;
	}
}

// Describes the area and everything in sight
void look_around() {
	voice_speak(player_area.description);
	look(0, 1);
	look(1, 0);
	look(0, -1);
	look(-1, 0);
}
```

`look` can look in any direction. `look(0, 1)` looks north, `look(-1, 0)` west, and `look(1, 1)` would look northeast. It walks from tile to tile in its mind and mentions each item it comes across, until it hits a wall. There is always a wall at some point, because everything outside the area counts as one.

This is where the time spent on `get_wall` pays off. The loop doesn't contain a single check for the edge of the map.

## 14. Moving Around

### Exercise

Write a function `bool move(int x_increment, int y_increment)` that moves the player according to the specification in section 4. If there is a wall in the way, it plays `wall.wav` and returns false. Otherwise it plays the right footstep, announces an item on the new tile, and looks to the left and right of the player's path.

### Reference Solution

```NVGT
// Returns true if the player moved, false if a wall is in the way
bool move(int x_increment, int y_increment) {
	if (player_area.get_wall(player_x + x_increment, player_y + y_increment)) {
		sound_play_centered("wall.wav");
		return false;
	}
	string old_exits = list_exits();
	player_x += x_increment;
	player_y += y_increment;
	voice_stop(); // What was said about the last step is out of date
	if (list_exits() == old_exits) {
		sound_play_centered("step.wav");
	} else {
		sound_play_centered("step_alert.wav");
	}

	item@ here = player_area.get_item(player_x, player_y);
	if (@here != null) {
		sound_play_centered("item.wav");
		voice_speak("You reached " + here.name + ".");
	}
	// A step only reveals what lies to its left and right
	if (x_increment == 0) {
		look(1, 0);
		look(-1, 0);
	} else {
		look(0, 1);
		look(0, -1);
	}
	return true;
}

// Returns the directions the player can walk in, for example "NE"
string list_exits() {
	string exits;
	if (!player_area.get_wall(player_x, player_y + 1)) {
		exits += "N";
	}
	if (!player_area.get_wall(player_x + 1, player_y)) {
		exits += "E";
	}
	if (!player_area.get_wall(player_x, player_y - 1)) {
		exits += "S";
	}
	if (!player_area.get_wall(player_x - 1, player_y)) {
		exits += "W";
	}
	return exits;
}

// Puts the player in an area, changes the music and describes the place
void enter_area(area@ destination, int x, int y) {
	@player_area = destination;
	player_x = x;
	player_y = y;
	music_change(destination.music_file);
	look_around();
}
```

To find out whether the possible directions have changed, we compare two short strings: the exits before the step, and those after it. In an empty hall, `list_exits` returns "NESW". Along the north wall it returns "ESW".

`voice_stop` at the beginning of a step cuts off messages about the previous one. Someone who walks quickly would otherwise hear about items they passed long ago.

`enter_area` doesn't interrupt the voice. The description of the new area is queued behind a message like "You push open the bronze door", which was spoken just before.

## 15. Object Manipulation

### Exercises

Write these functions:

1. `examine` speaks the description of the item the player is standing on.
2. `take` moves that item to the inventory, if it can be taken.
3. `use` does something with the item the player is standing on, such as going through a door.
4. `use_inventory` does something with the selected item in the inventory, such as unlocking a door with a key.

Don't forget that there may be no item, and that the player always needs an answer.

### Reference Solution

The first two work for any game. The other two contain our story: there is a locked door, a key, and an amulet, which ends the game when it is used.

```NVGT
// The world of our story
area@ entrance_hall;
area@ treasure_vault;
item@ rusty_key;
item@ bronze_door;
item@ doorway;
item@ amulet;
bool door_unlocked = false;
bool game_over = false;

void examine() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to examine.");
	} else {
		voice_speak_immediately(here.description);
	}
}

void take() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to pick up.");
	} else if (!here.takeable) {
		voice_speak_immediately("You cannot pick up " + here.name + ".");
	} else {
		inventory_add(here);
		player_area.set_item(player_x, player_y, null);
		voice_speak_immediately("You picked up " + here.name + ".");
	}
}

// Interacts with the item at the player's position
void use() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to use.");
	} else if (@here == @bronze_door) {
		if (door_unlocked) {
			voice_speak_immediately("You push open the bronze door and step into the vault.");
			enter_area(treasure_vault, 2, 0);
		} else {
			voice_speak_immediately("The door is locked. There is a rusty keyhole.");
		}
	} else if (@here == @doorway) {
		voice_speak_immediately("You step back into the hall.");
		enter_area(entrance_hall, 2, 4);
	} else {
		voice_speak_immediately("You cannot do anything with " + here.name + " while it lies there.");
	}
}

// Uses the selected item in the inventory
void use_inventory() {
	item@ selected = inventory_current();
	if (@selected == null) {
		voice_speak_immediately("No item selected. Press tab to go through what you carry.");
	} else if (@selected == @rusty_key) {
		if (@player_area.get_item(player_x, player_y) == @bronze_door) {
			door_unlocked = true;
			inventory_remove(selected);
			voice_speak_immediately("The key turns with a groan, then snaps. The door is unlocked. Press space to go through it.");
		} else {
			voice_speak_immediately("There is no lock here.");
		}
	} else if (@selected == @amulet) {
		voice_speak_immediately("The amulet blazes with ancient light, and you find yourself on the surface of the earth. Mission accomplished!");
		game_over = true;
	}
}
```

The items that matter to the story are kept in global variables, so that we can ask `if (@here == @bronze_door)`. Comparing names would work too, but only until someone corrects a spelling mistake in one of them.

The game state now has one more element: `door_unlocked`. Whenever something in the world can change, there has to be a variable for it.

## 16. Game Loop

### Exercise

Write the game loop, so that every command in the specification works.

### Reference Solution

```NVGT
void game_loop() {
	timer move_timer; // Time since the last step
	while (!game_over) {
		wait(5);
		if (wants_to_walk(KEY_UP, move_timer)) {
			move(0, 1);
		} else if (wants_to_walk(KEY_DOWN, move_timer)) {
			move(0, -1);
		} else if (wants_to_walk(KEY_RIGHT, move_timer)) {
			move(1, 0);
		} else if (wants_to_walk(KEY_LEFT, move_timer)) {
			move(-1, 0);
		}

		if (key_pressed(KEY_L)) {
			voice_stop();
			look_around();
		}
		if (key_pressed(KEY_X)) {
			examine();
		}
		if (key_pressed(KEY_T)) {
			take();
		}
		if (key_pressed(KEY_SPACE)) {
			use();
		}
		if (key_pressed(KEY_TAB)) {
			inventory_cycle();
			item@ selected = inventory_current();
			voice_speak_immediately(@selected == null ? "You carry nothing." : selected.name);
		}
		if (key_pressed(KEY_I)) {
			item@ selected = inventory_current();
			voice_speak_immediately(@selected == null ? "No item selected." : selected.description);
		}
		if (key_pressed(KEY_U)) {
			use_inventory();
		}
		if (key_pressed(KEY_PAGEUP)) {
			music_adjust(5);
		}
		if (key_pressed(KEY_PAGEDOWN)) {
			music_adjust(-5);
		}
		if (key_pressed(KEY_F1)) {
			show_help();
		}
		if (key_pressed(KEY_P)) {
			pause_game();
		}
		if (key_pressed(KEY_ESCAPE)) {
			voice_stop();
			game_over = true;
		}
	}
}

// True when the key was just pressed, or has been held for another half second
bool wants_to_walk(int key, timer@ move_timer) {
	if (key_pressed(key) or (key_down(key) and move_timer.elapsed >= 500)) {
		move_timer.restart();
		return true;
	}
	return false;
}

void show_help() {
	voice_speak_immediately("Use the arrow keys to walk, and L to look around. "
		+ "X examines the item you are standing on, T takes it and space uses it. "
		+ "Tab goes through the items you carry, I examines the selected one and U uses it. "
		+ "Page up and page down change the volume of the music. "
		+ "P pauses the game and escape quits.");
}

void pause_game() {
	music_pause();
	sound_pause_all();
	voice_speak_immediately("Paused. Press P to go on.");
	while (!key_pressed(KEY_P)) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			game_over = true;
			return;
		}
	}
	sound_resume_all();
	music_resume();
	voice_speak_immediately("Resumed.");
}
```

Walking is the only command for which holding the key down makes a difference. The four directions share the same rule, so it goes into a function, `wants_to_walk`. The timer is restarted with every step, no matter which key caused it.

While the game is paused, the program is inside `pause_game`, in a small loop of its own. The game loop doesn't run, so nothing can move.

## 17. Use Your Imagination (Complete Starter Game)

What remains is a world to explore. Ours has two areas:

```NVGT
void create_entrance_hall() {
	@entrance_hall = area(5, 5, "You stand in the damp entrance hall of the sunken Kingdom of Quang. Press F1 for help.", "hall.wav");
	entrance_hall.add_wall(1, 2);
	entrance_hall.add_wall(3, 2);
	@rusty_key = item("a rusty key", "A heavy iron key, green with age and sea salt.", true);
	entrance_hall.set_item(0, 3, rusty_key);
	@bronze_door = item("a bronze door", "An ornate bronze door. Whatever lies behind it was worth locking up.", false);
	entrance_hall.set_item(2, 4, bronze_door);
}

void create_treasure_vault() {
	@treasure_vault = area(5, 5, "You are in the treasure vault of the wizards of Quang. The air hums.", "vault.wav");
	@doorway = item("the doorway to the hall", "The open bronze door, leading south.", false);
	treasure_vault.set_item(2, 0, doorway);
	@amulet = item("the Amulet of Quang", "A golden amulet, warm to the touch. It wants to be used.", true);
	treasure_vault.set_item(4, 3, amulet);
}
```

The main function creates both, puts the player into the hall, and starts the game loop. You will find it at the end of the listing below.

### Exercise

Before you play, find out from the code what the player has to do to win. Where is the key? Where are the walls? Then see whether it feels the way you expected.

Here is the complete game. Save it as `amulet_of_quang.nvgt` in the folder with the sounds:

```NVGT
#include "sound_pool.nvgt"

// Music

// Returns true if the player interrupted the fade by pressing space
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable) {
	timer t;
	while (t.elapsed < time) {
		noise.volume = start_volume + (end_volume - start_volume) * t.elapsed / time;
		wait(10);
		if (interruptable and key_pressed(KEY_SPACE)) {
			return true;
		}
	}
	noise.volume = end_volume;
	return false;
}

sound music; // The one sound object used for all music
int music_volume = -15; // Chosen by the player, in decibels

// Changes the music, fading the old track out and the new one in
void music_change(string music_file) {
	music_stop();
	if (music_file.empty() or !music.stream(music_file)) {
		return; // This area has no music, or the file is missing
	}
	music.volume = -50;
	music.play_looped();
	fade(music, -50, music_volume, 500, false);
}

// Fades out the music
void music_stop() {
	if (music.playing) {
		fade(music, music_volume, -50, 500, false);
		music.stop();
	}
}

// Pauses the music abruptly
void music_pause() {
	if (music.playing) {
		music.pause();
	}
}

// Resumes the music where it was paused
void music_resume() {
	if (music.paused) {
		music.play_looped();
	}
}

// Makes the music louder or quieter by the given number of decibels
void music_adjust(int change) {
	int old_volume = music_volume;
	music_volume = clamp(music_volume + change, -50, 0);
	if (music.playing) {
		fade(music, old_volume, music_volume, 200, false);
	}
}

// Sound effects

sound_pool pool; // The sound pool used for all sound effects

// Plays a sound in the center of the stereo field
void sound_play_centered(string filename) {
	pool.play_stationary(filename, false); // Not looping
}

// Pauses all sounds
void sound_pause_all() {
	pool.pause_all();
}

// Resumes the looping sounds
void sound_resume_all() {
	pool.resume_all();
}

// Gets rid of all sounds at once
void sound_purge() {
	pool.destroy_all();
}

// Speech

tts_voice voice; // The voice used for all in-game messages

// Speaks some text after whatever is being spoken now
void voice_speak(string text) {
	voice.speak(text);
}

// Speaks some text at once, interrupting whatever is being spoken
void voice_speak_immediately(string text) {
	voice.speak_interrupt(text);
}

// Silences the voice
void voice_stop() {
	voice.stop();
}

// Inventory

item@[] inventory; // Handles to the items the player carries
int inventory_position = -1; // Index of the selected item, -1 if none is selected

void inventory_add(item@ entry) {
	inventory.insert_last(entry);
}

// Returns true on success, false if the player does not have the item
bool inventory_remove(item@ entry) {
	for (uint i = 0; i < inventory.length(); i++) {
		if (@inventory[i] == @entry) {
			inventory.remove_at(i);
			inventory_position = -1; // The old selection may be gone
			return true;
		}
	}
	return false;
}

// Returns the selected item, or null
item@ inventory_current() {
	if (inventory_position < 0) {
		return null;
	}
	return inventory[inventory_position];
}

// Selects the next item, starting over after the last one
void inventory_cycle() {
	if (inventory.length() == 0) {
		return;
	}
	inventory_position = (inventory_position + 1) % inventory.length();
}

// Items

class item {
	string name; // Spoken when the item is spotted, reached or selected
	string description; // Spoken when the item is examined
	bool takeable; // Whether the player can pick it up

	item(string name, string description, bool takeable) {
		this.name = name;
		this.description = description;
		this.takeable = takeable;
	}
}

// Areas

class area {
	int size_x; // East-west size
	int size_y; // North-south size
	bool[][] walls; // true for a wall, false for floor
	item@[][] items; // null where there is no item
	string description; // Spoken when entering or looking around
	string music_file; // Empty for no music

	area(int size_x, int size_y, string description, string music_file = "") {
		this.size_x = size_x;
		this.size_y = size_y;
		this.description = description;
		this.music_file = music_file;
		walls.resize(size_x);
		items.resize(size_x);
		for (int x = 0; x < size_x; x++) {
			walls[x].resize(size_y);
			items[x].resize(size_y);
			for (int y = 0; y < size_y; y++) {
				walls[x][y] = false;
			}
		}
	}

	void add_wall(int x, int y) {
		walls[x][y] = true;
	}

	// Pass null to remove whatever is there
	void set_item(int x, int y, item@ entry) {
		@items[x][y] = entry;
	}

	bool get_wall(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) {
			return true; // Everything outside the area is solid
		}
		return walls[x][y];
	}

	item@ get_item(int x, int y) {
		return items[x][y];
	}
}

// The player

area@ player_area; // The area the player is in
int player_x; // Grows toward the east
int player_y; // Grows toward the north

// Announces every item in a straight line from the player, up to the first wall
void look(int x_increment, int y_increment) {
	string direction;
	if (y_increment > 0) {
		direction = "north";
	} else if (y_increment < 0) {
		direction = "south";
	}
	if (x_increment > 0) {
		direction += "east";
	} else if (x_increment < 0) {
		direction += "west";
	}

	int distance = 1;
	int x = player_x + x_increment;
	int y = player_y + y_increment;
	while (!player_area.get_wall(x, y)) {
		item@ found = player_area.get_item(x, y);
		if (@found != null) {
			voice_speak(found.name + ", " + distance + (distance == 1 ? " step " : " steps ") + direction + ".");
		}
		distance++;
		x += x_increment;
		y += y_increment;
	}
}

// Describes the area and everything in sight
void look_around() {
	voice_speak(player_area.description);
	look(0, 1);
	look(1, 0);
	look(0, -1);
	look(-1, 0);
}

// Returns true if the player moved, false if a wall is in the way
bool move(int x_increment, int y_increment) {
	if (player_area.get_wall(player_x + x_increment, player_y + y_increment)) {
		sound_play_centered("wall.wav");
		return false;
	}
	string old_exits = list_exits();
	player_x += x_increment;
	player_y += y_increment;
	voice_stop(); // What was said about the last step is out of date
	if (list_exits() == old_exits) {
		sound_play_centered("step.wav");
	} else {
		sound_play_centered("step_alert.wav");
	}

	item@ here = player_area.get_item(player_x, player_y);
	if (@here != null) {
		sound_play_centered("item.wav");
		voice_speak("You reached " + here.name + ".");
	}
	// A step only reveals what lies to its left and right
	if (x_increment == 0) {
		look(1, 0);
		look(-1, 0);
	} else {
		look(0, 1);
		look(0, -1);
	}
	return true;
}

// Returns the directions the player can walk in, for example "NE"
string list_exits() {
	string exits;
	if (!player_area.get_wall(player_x, player_y + 1)) {
		exits += "N";
	}
	if (!player_area.get_wall(player_x + 1, player_y)) {
		exits += "E";
	}
	if (!player_area.get_wall(player_x, player_y - 1)) {
		exits += "S";
	}
	if (!player_area.get_wall(player_x - 1, player_y)) {
		exits += "W";
	}
	return exits;
}

// Puts the player in an area, changes the music and describes the place
void enter_area(area@ destination, int x, int y) {
	@player_area = destination;
	player_x = x;
	player_y = y;
	music_change(destination.music_file);
	look_around();
}

// The story

// The world of our story
area@ entrance_hall;
area@ treasure_vault;
item@ rusty_key;
item@ bronze_door;
item@ doorway;
item@ amulet;
bool door_unlocked = false;
bool game_over = false;

void examine() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to examine.");
	} else {
		voice_speak_immediately(here.description);
	}
}

void take() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to pick up.");
	} else if (!here.takeable) {
		voice_speak_immediately("You cannot pick up " + here.name + ".");
	} else {
		inventory_add(here);
		player_area.set_item(player_x, player_y, null);
		voice_speak_immediately("You picked up " + here.name + ".");
	}
}

// Interacts with the item at the player's position
void use() {
	item@ here = player_area.get_item(player_x, player_y);
	if (@here == null) {
		voice_speak_immediately("There is nothing here to use.");
	} else if (@here == @bronze_door) {
		if (door_unlocked) {
			voice_speak_immediately("You push open the bronze door and step into the vault.");
			enter_area(treasure_vault, 2, 0);
		} else {
			voice_speak_immediately("The door is locked. There is a rusty keyhole.");
		}
	} else if (@here == @doorway) {
		voice_speak_immediately("You step back into the hall.");
		enter_area(entrance_hall, 2, 4);
	} else {
		voice_speak_immediately("You cannot do anything with " + here.name + " while it lies there.");
	}
}

// Uses the selected item in the inventory
void use_inventory() {
	item@ selected = inventory_current();
	if (@selected == null) {
		voice_speak_immediately("No item selected. Press tab to go through what you carry.");
	} else if (@selected == @rusty_key) {
		if (@player_area.get_item(player_x, player_y) == @bronze_door) {
			door_unlocked = true;
			inventory_remove(selected);
			voice_speak_immediately("The key turns with a groan, then snaps. The door is unlocked. Press space to go through it.");
		} else {
			voice_speak_immediately("There is no lock here.");
		}
	} else if (@selected == @amulet) {
		voice_speak_immediately("The amulet blazes with ancient light, and you find yourself on the surface of the earth. Mission accomplished!");
		game_over = true;
	}
}

// Game loop

void game_loop() {
	timer move_timer; // Time since the last step
	while (!game_over) {
		wait(5);
		if (wants_to_walk(KEY_UP, move_timer)) {
			move(0, 1);
		} else if (wants_to_walk(KEY_DOWN, move_timer)) {
			move(0, -1);
		} else if (wants_to_walk(KEY_RIGHT, move_timer)) {
			move(1, 0);
		} else if (wants_to_walk(KEY_LEFT, move_timer)) {
			move(-1, 0);
		}

		if (key_pressed(KEY_L)) {
			voice_stop();
			look_around();
		}
		if (key_pressed(KEY_X)) {
			examine();
		}
		if (key_pressed(KEY_T)) {
			take();
		}
		if (key_pressed(KEY_SPACE)) {
			use();
		}
		if (key_pressed(KEY_TAB)) {
			inventory_cycle();
			item@ selected = inventory_current();
			voice_speak_immediately(@selected == null ? "You carry nothing." : selected.name);
		}
		if (key_pressed(KEY_I)) {
			item@ selected = inventory_current();
			voice_speak_immediately(@selected == null ? "No item selected." : selected.description);
		}
		if (key_pressed(KEY_U)) {
			use_inventory();
		}
		if (key_pressed(KEY_PAGEUP)) {
			music_adjust(5);
		}
		if (key_pressed(KEY_PAGEDOWN)) {
			music_adjust(-5);
		}
		if (key_pressed(KEY_F1)) {
			show_help();
		}
		if (key_pressed(KEY_P)) {
			pause_game();
		}
		if (key_pressed(KEY_ESCAPE)) {
			voice_stop();
			game_over = true;
		}
	}
}

// True when the key was just pressed, or has been held for another half second
bool wants_to_walk(int key, timer@ move_timer) {
	if (key_pressed(key) or (key_down(key) and move_timer.elapsed >= 500)) {
		move_timer.restart();
		return true;
	}
	return false;
}

void show_help() {
	voice_speak_immediately("Use the arrow keys to walk, and L to look around. "
		+ "X examines the item you are standing on, T takes it and space uses it. "
		+ "Tab goes through the items you carry, I examines the selected one and U uses it. "
		+ "Page up and page down change the volume of the music. "
		+ "P pauses the game and escape quits.");
}

void pause_game() {
	music_pause();
	sound_pause_all();
	voice_speak_immediately("Paused. Press P to go on.");
	while (!key_pressed(KEY_P)) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			game_over = true;
			return;
		}
	}
	sound_resume_all();
	music_resume();
	voice_speak_immediately("Resumed.");
}

// The world

void create_entrance_hall() {
	@entrance_hall = area(5, 5, "You stand in the damp entrance hall of the sunken Kingdom of Quang. Press F1 for help.", "hall.wav");
	entrance_hall.add_wall(1, 2);
	entrance_hall.add_wall(3, 2);
	@rusty_key = item("a rusty key", "A heavy iron key, green with age and sea salt.", true);
	entrance_hall.set_item(0, 3, rusty_key);
	@bronze_door = item("a bronze door", "An ornate bronze door. Whatever lies behind it was worth locking up.", false);
	entrance_hall.set_item(2, 4, bronze_door);
}

void create_treasure_vault() {
	@treasure_vault = area(5, 5, "You are in the treasure vault of the wizards of Quang. The air hums.", "vault.wav");
	@doorway = item("the doorway to the hall", "The open bronze door, leading south.", false);
	treasure_vault.set_item(2, 0, doorway);
	@amulet = item("the Amulet of Quang", "A golden amulet, warm to the touch. It wants to be used.", true);
	treasure_vault.set_item(4, 3, amulet);
}

void main() {
	show_window("The Amulet of Quang");
	create_entrance_hall();
	create_treasure_vault();
	enter_area(entrance_hall, 2, 0);
	game_loop();
	music_stop();
	sound_purge();
	voice.speak_wait("Thanks for playing The Amulet of Quang.");
}
```

The engine works. The adventure is up to you. Some ideas:

1. **More places:** Add a third area with a puzzle of its own. You will need a function that creates it, and new branches in `use` or `use_inventory`.
2. **Items with behavior:** With twenty items, `use` becomes a very long function. Give the class `item` a method `use`, and create classes that inherit from `item` and replace it, for example `door`. Inheritance is explained in the AngelScript Language Reference.
3. **Dropping items:** Add a key which puts the selected item on the ground. What if there is already something there?
4. **Sounds in the world:** Use the functions from the exercise in section 6 to give some items a sound that can be heard from a distance.
5. **Saving:** Write down the game state of this game. The tutorial about the turn based game Lantern Road shows how to put it into a file.

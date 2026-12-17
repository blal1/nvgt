# Game Programming in Practice Part III: The Amulet of Quang

> Adapted for NVGT from Part III of the classic BGT *Game Programming in Practice* tutorial series, updated for NVGT's `show_window`, `sound_pool.nvgt`, `sound::stream()`, `abs()`, and expanded with complete, runnable NVGT reference implementations for the final exercises.

## 1. Introduction

Welcome to the third and final installment of *Game Programming in Practice*, the series of tutorials in which you develop actual playable games while learning the core concepts and techniques of NVGT programming. If you have not completed the first two installments in this series, we strongly recommend that you do so before starting Part III.

Let us briefly review what you learned in the first two parts:

* In **Part I (*Memory Train*)**, you dove straight into NVGT syntax and fundamentals: functions calling other functions, return values, decisions with `if`/`else`, displaying a window, polling keyboard input, loading and playing sounds and music, tracking time with `timer`, and creating accessible menus with `menu.nvgt`.
* In **Part II (*Windows Attack*)**, you took a systematic approach to game design: extracting a sound list and game state from a design document, writing a driver loop, defining your own script class (`virus`), and harnessing `sound_pool` to position multiple sounds in real time.

This final installment focuses on software architecture and modular design—the techniques that keep larger projects clean, readable, and easy to evolve. Combined with your own imagination and creativity, these patterns will let you build audio games of high software quality and consistent user experience.

## 2. The Name of the Game

In ancient and altogether more interesting days—ages before the golden days of yore, the mysterious days of lore, and the ridiculously long-ago days of nevermore—the Kingdom of Quang stood proudly. Proudly indeed it stood, impervious to the ravages of slime, until its two supreme rulers, during one of their regular and excessive drinking binges, got into a fateful and bloody argument about who stole the cookies from the cookie jar. The question was never answered, but such was the monstrosity of the ensuing war that the mighty Kingdom of Quang fell and sank beneath the sea. The wizards of Quang, however, having gazed deeply into their crystal balls, knew that tragedy was afoot, and managed to transfer all the knowledge of their high culture into a powerful magical artifact—**the Amulet of Quang**.

You, a secret agent of the even more secret world government, have been transported to the vast underground empire of Quang. Your mission is to recover the Amulet of Quang and transport it back to the surface of the earth.

## 3. Let's Get Serious

Here is a concrete description of the game:

*The Amulet of Quang* is an audio adventure in which the player explores their surroundings, walks from place to place, and interacts with objects scattered through the game world. Every area of the game map may provide its own background music, and objects may emit sound. The player is informed by spoken messages whenever they spot a new object. The player can examine an object for a detailed description, pick up takeable objects into an inventory list, cycle through and use inventory items, pause at any time, adjust music volume, and consult built-in help.

## 4. Designing the Interface

### Exercise

Analyzing the description in section 3, write a detailed specification of the game's user interface. Consider:

1. How does the player walk around the map?
2. When and how is the player informed of visible objects?
3. Will there be footstep sounds?
4. How does the player examine, pick up, or interact with an object?
5. How does the player access the inventory list?
6. How does the player examine or use an object in the inventory?
7. How does the player pause and resume the game?
8. How does the player exit the game?

### Interface Specification

The more complete your specification at design time, the less trial and error you will face while coding. Here is the specification we will implement:

* **Movement (Arrow keys):** Tapping an arrow key moves the player one step in that direction immediately. Holding an arrow key down moves the player one step every half second (`500 ms`), giving comfortable continuous movement while still letting impatient players tap faster.
* **Footsteps:** Every step plays a footstep sound (`step.wav`). If the set of walkable directions changes after a step (for example, walking down an east-west corridor and reaching a new opening to the north), a slightly more prominent alert footstep (`step_alert.wav`) is played instead.
* **Model of visibility:** An object is visible if:
  1. It shares the player's `x` or `y` coordinate (directly north, south, east, or west), **and**
  2. No wall stands between the player and the object.
  Whenever a step brings new objects into view, the game speaks each object's name, distance in steps, and direction. Moving north or south only reveals new objects to the east or west; moving east or west only reveals new objects to the north or south.
* **Area description (`L`):** Spoken when entering an area and repeated whenever the player presses `L` (*look*).
* **Interacting with ground objects:** Walking onto an object's tile plays `item.wav` and announces the object. Pressing `X` examines it, `T` attempts to take (pick up) it, and `Space` interacts with it (for example walking through an unlocked door or striking a gong).
* **Inventory (`Tab`, `I`, `U`):** `Tab` cycles through items in the inventory and announces the selected item. `I` examines the currently selected inventory item, and `U` uses it.
* **Pause (`P`):** Pauses and resumes the game, pausing music and sound effects cleanly.
* **Music volume (`Page Up` / `Page Down`):** Smoothly raises or lowers background music volume so it never drowns out spoken messages.
* **Help (`F1`):** Speaks a summary of all keyboard commands so the game is self-documenting.
* **Exit (`Escape`):** Exits the game cleanly at any time.

## 5. Music

### Exercise

Write a `fade` function with the signature:

```nvgt
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable)
```

When called, it fades `noise` from `start_volume` to `end_volume` over `time` milliseconds. If `interruptable` is `true`, pressing Space interrupts the fade and returns `true`; otherwise it completes and returns `false`.

### Solution

```nvgt
bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable) {
	noise.volume = start_volume;
	timer t;
	double elapsed = t.elapsed;
	while (elapsed < time) {
		noise.volume = start_volume + (end_volume - start_volume) * elapsed / time;
		wait(10);
		elapsed = t.elapsed;
		if (key_pressed(KEY_SPACE) and interruptable) {
			return true;
		}
	}
	noise.volume = end_volume;
	return false;
}
```

> **NVGT Tip:** In addition to manual fading loops like the one above (which are great when you want blocking or key-interruptible transitions), NVGT's `sound` class also supports native non-blocking fades in the audio thread via `sound::set_fade(start_volume, end_volume, length_ms)` and `sound::set_timed_fade(...)`.

Now let us build a clean **music module** around a single streaming `sound` object and a `music_volume` setting:

```nvgt
sound music; // The single sound object used for background music
int music_volume = -15; // Current player-configured music volume (in dB)

// Changes the music track, fading out the old track and fading in the new one
void music_change(string music_file) {
	if (music.playing) {
		fade(@music, music_volume, -50, 500, false);
		music.stop();
	}
	if (music_file.empty()) {
		return;
	}
	if (music.stream(music_file)) {
		music.volume = -50;
		music.play_looped();
		fade(@music, -50, music_volume, 500, false);
	}
}

// Fades out and stops the music
void music_stop() {
	if (music.playing) {
		fade(@music, music_volume, -50, 500, false);
		music.stop();
	}
}

// Pauses the music immediately
void music_pause() {
	if (music.playing) {
		music.pause();
	}
}

// Resumes paused music
void music_resume() {
	if (music.active) {
		music.play_looped();
	}
}

// Increases music volume smoothly
void music_volume_up() {
	if (music_volume <= -5) {
		int old_volume = music_volume;
		music_volume += 5;
		if (music.playing) {
			fade(@music, old_volume, music_volume, 200, false);
		}
	}
}

// Decreases music volume smoothly
void music_volume_down() {
	if (music_volume >= -55) {
		int old_volume = music_volume;
		music_volume -= 5;
		if (music.playing) {
			fade(@music, old_volume, music_volume, 200, false);
		}
	}
}
```

Notice that the rest of the game never touches `music` directly—it only calls `music_change`, `music_stop`, `music_pause`, `music_resume`, `music_volume_up`, and `music_volume_down`. Software engineering calls this **modularization** (or encapsulation): if you later decide to switch from streaming `.ogg`/`.wav` files to dynamic stems, `soundtrack.nvgt`, or non-blocking `set_fade()`, you only change this small module without touching a single line of gameplay code.

## 6. Sound Effects

Using `sound_pool` (`#include "sound_pool.nvgt"`), we apply the same modularization principle to sound effects:

```nvgt
sound_pool pool; // Sound pool used for all sound effects

// Plays a non-looping sound centered in the stereo field
void sound_play_centered(string filename) {
	pool.play_stationary(filename, false);
}

// Pauses all active sound effects
void sound_pause_all() {
	pool.pause_all();
}

// Resumes all paused sound effects
void sound_resume_all() {
	pool.resume_all();
}

// Destroys all sounds in the pool
void sound_purge() {
	pool.destroy_all();
}
```

### Exercise

Our starter framework plays centered sound effects. Extend this sound module with `sound_play_2d(string filename, float x, float y, bool looping = false)` and `sound_update_listener(float x, float y)` so objects in an area can emit positional audio as you walk past them.

## 7. Speech

Next, let us wrap speech output in a dedicated module. Using `tts_voice` directly works everywhere, and because it is modularized behind three functions, you can swap in `#include "speech.nvgt"` (`speak(text, interrupt)` and `stop_speech()`) later to gain automatic screen-reader output with a three-line change:

```nvgt
tts_voice voice; // Voice used for all in-game messages

// Speaks text without interrupting previous speech
void voice_speak(string text) {
	voice.speak(text);
}

// Speaks text immediately, interrupting current speech
void voice_speak_immediately(string text) {
	voice.speak_interrupt(text);
}

// Silences speech immediately
void voice_stop() {
	voice.stop();
}
```

## 8. Sound Design

### Exercise

From the specification in section 4, extract the list of core sound effects required by the framework.

**Solution:**

* `step.wav` — Standard footstep sound
* `step_alert.wav` — Modified footstep played when available walkable exits change
* `item.wav` — Played when the player steps onto a tile containing an item
* Optional area music files (for example `hall.ogg`, `vault.ogg`)

## 9. Inventory

Now we move from general-purpose audio modules to game-specific modules. The player's inventory is managed as a dynamic array of `item@` handles paired with an `inventory_position` cursor:

```nvgt
item@[] inventory; // Handles to items carried by the player
int inventory_position = -1; // Currently selected index (-1 when none selected)

// Adds an entry to the inventory list
void inventory_add(item@ entry) {
	inventory.insert_last(@entry);
}

// Removes an item from the inventory; returns true on success, false if not found
bool inventory_remove(item@ entry) {
	for (uint i = 0; i < inventory.length(); i++) {
		if (inventory[i] is entry) {
			inventory.remove_at(i);
			inventory_position = -1;
			return true;
		}
	}
	return false;
}

// Returns the currently selected inventory item, or null if none is selected
item@ inventory_current() {
	if (inventory_position < 0 or inventory_position >= int(inventory.length())) {
		return null;
	}
	return @inventory[inventory_position];
}

// Advances the inventory cursor, wrapping cleanly around to index 0
void inventory_cycle() {
	if (inventory.length() == 0) {
		inventory_position = -1;
		return;
	}
	if (inventory_position + 1 >= int(inventory.length())) {
		inventory_position = 0;
	} else {
		inventory_position++;
	}
}
```

> **Note:** Notice how `inventory.insert_last(...)` and `inventory.remove_at(i)` make adding and removing elements much cleaner than manually resizing and shifting arrays, and the `else` branch in `inventory_cycle()` prevents skipping item `0` when wrapping around.

## 10. Items

In an adventure game, an **item** is any interactive object in the world: treasures, keys, doors, levers, or gongs. Each item has a `name` (used when spotting it or cycling the inventory), a `description` (spoken when examined), and a `takeable` flag:

```nvgt
class item {
	string name;
	string description;
	bool takeable;

	item() {
		alert("Programming Error", "Cannot make item without parameters.");
	}

	item(string name, string description, bool takeable) {
		this.name = name;
		this.description = description;
		this.takeable = takeable;
	}
}
```

## 11. Areas

An **area** represents a room or map region with dimensions `(size_x, size_y)`, a 2D grid of `walls`, a 2D grid of `items`, an optional `music_file`, and a `description` spoken on entry or when pressing `L`. Coordinates outside `[0, size_x)` or `[0, size_y)` automatically return `true` from `get_wall()` ("the wall of the universe"), preventing out-of-bounds access:

```nvgt
class area {
	int size_x; // East-west size of area
	int size_y; // North-south size of area
	bool[][] walls; // true for wall tiles, false for walkable floor
	item@[][] items; // Items placed on tiles
	string description; // Spoken when entering or looking around
	string music_file; // Optional background music track for this area

	area() {
		alert("Programming Error", "Cannot construct area without parameters.");
	}

	area(int size_x, int size_y, string description, string music_file = "") {
		this.size_x = size_x;
		this.size_y = size_y;
		this.description = description;
		this.music_file = music_file;
		walls.resize(size_x);
		items.resize(size_x);
		for (int i = 0; i < size_x; i++) {
			walls[i].resize(size_y);
			items[i].resize(size_y);
			for (int j = 0; j < size_y; j++) {
				walls[i][j] = false;
				@items[i][j] = null;
			}
		}
	}

	void add_wall(int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) {
			walls[x][y] = true;
		}
	}

	void add_item(item@ entry, int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) {
			@items[x][y] = @entry;
		}
	}

	void remove_item(int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) {
			@items[x][y] = null;
		}
	}

	bool get_wall(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) {
			return true; // The wall of the universe
		}
		return walls[x][y];
	}

	item@ get_item(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) {
			return null;
		}
		return @items[x][y];
	}
}
```

## 12. Player Position

The player's current location consists of a handle to the active `area` and integer `(x, y)` coordinates, plus a global `game_over` flag:

```nvgt
area@ player_area = null;
int player_x = 0;
int player_y = 0;
bool game_over = false;
```

## 13. Looking Around

The `look(int x_increment, int y_increment)` function scans outward from `(player_x, player_y)` along the given direction vector until it hits a wall, announcing every item it spots along with its distance in steps (using NVGT's built-in `abs()` function) and compass direction:

```nvgt
void look(int x_increment, int y_increment) {
	if (player_area is null) return;
	if (x_increment == 0 and y_increment == 0) return;

	int x = player_x;
	int y = player_y;
	string direction;

	if (x_increment < 0) {
		if (y_increment < 0) direction = "southwest";
		else if (y_increment == 0) direction = "west";
		else direction = "northwest";
	} else if (x_increment == 0) {
		if (y_increment < 0) direction = "south";
		else direction = "north";
	} else {
		if (y_increment < 0) direction = "southeast";
		else if (y_increment == 0) direction = "east";
		else direction = "northeast";
	}

	while (true) {
		x += x_increment;
		y += y_increment;
		if (player_area.get_wall(x, y)) {
			break; // Hit a wall
		}
		item@ found = player_area.get_item(x, y);
		if (found is null) {
			continue; // Empty floor tile, keep scanning
		}
		int distance = int(abs(x - player_x) + abs(y - player_y));
		voice_speak(found.name + ", " + distance + (distance == 1 ? " step " : " steps ") + direction + ".");
	}
}
```

## 14. Moving Around

### Exercise

Write a function `bool move(int x_increment, int y_increment)` that moves the player in the given direction if the target tile is not a wall. It should:

* Return `false` without changing `player_x` or `player_y` if blocked by a wall.
* Compare available exits before and after moving, playing `step_alert.wav` when the available directions change and `step.wav` otherwise.
* Scan only the newly exposed perpendicular directions (east and west after moving north/south; north and south after moving east/west).
* Play `item.wav` and announce the item if the player stepped onto a tile containing an item.

### Reference Solution

```nvgt
// Encodes which of the 4 cardinal exits are walkable from (x, y) as a bitmask
int get_exit_mask(int x, int y) {
	int mask = 0;
	if (!player_area.get_wall(x, y + 1)) mask |= 1; // North
	if (!player_area.get_wall(x, y - 1)) mask |= 2; // South
	if (!player_area.get_wall(x + 1, y)) mask |= 4; // East
	if (!player_area.get_wall(x - 1, y)) mask |= 8; // West
	return mask;
}

bool move(int x_increment, int y_increment) {
	if (player_area is null) return false;
	int target_x = player_x + x_increment;
	int target_y = player_y + y_increment;
	if (player_area.get_wall(target_x, target_y)) {
		return false; // Blocked by a wall
	}

	int old_exits = get_exit_mask(player_x, player_y);
	player_x = target_x;
	player_y = target_y;
	int new_exits = get_exit_mask(player_x, player_y);

	if (new_exits != old_exits) {
		sound_play_centered("step_alert.wav");
	} else {
		sound_play_centered("step.wav");
	}

	// Announce item reached on the current tile
	item@ here = player_area.get_item(player_x, player_y);
	if (here !is null) {
		sound_play_centered("item.wav");
		voice_speak_immediately("You reached " + here.name + ".");
	}

	// Scan perpendicular directions for newly visible items
	if (y_increment != 0) {
		look(1, 0);
		look(-1, 0);
	}
	if (x_increment != 0) {
		look(0, 1);
		look(0, -1);
	}
	return true;
}
```

## 15. Object Manipulation

### Exercises

1. Write `examine()` to speak the description of the item at `(player_x, player_y)`, or a message if nothing is there.
2. Write `take()` to pick up a `takeable` item at `(player_x, player_y)` and move it into the inventory.
3. Write `use()` to interact with the object at `(player_x, player_y)` (for example stepping through an unlocked door).
4. Write `use_inventory()` to use the currently selected item in the inventory (for example unlocking a door with a key or activating the Amulet of Quang to win the game).

### Reference Solution

```nvgt
// World references used by the starter adventure in section 17
area@ entrance_hall = null;
area@ treasure_vault = null;
bool vault_door_unlocked = false;

void enter_area(area@ destination, int start_x, int start_y) {
	@player_area = @destination;
	player_x = start_x;
	player_y = start_y;
	music_change(player_area.music_file);
	voice_speak_immediately(player_area.description);
	look(0, 1);
	look(0, -1);
	look(1, 0);
	look(-1, 0);
}

void examine() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to examine.");
		return;
	}
	voice_speak_immediately(here.description);
}

void take() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to pick up.");
		return;
	}
	if (!here.takeable) {
		voice_speak_immediately("You cannot pick up " + here.name + ".");
		return;
	}
	inventory_add(@here);
	player_area.remove_item(player_x, player_y);
	voice_speak_immediately("You picked up " + here.name + ".");
}

void use() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to interact with.");
		return;
	}
	if (here.name == "heavy bronze door") {
		if (!vault_door_unlocked) {
			voice_speak_immediately("The bronze door is locked. Perhaps a key from your inventory will open it.");
		} else {
			voice_speak_immediately("You push open the bronze door and step into the vault.");
			enter_area(@treasure_vault, 2, 0);
		}
	} else if (here.name == "return doorway") {
		voice_speak_immediately("You step back into the entrance hall.");
		enter_area(@entrance_hall, 2, 4);
	} else {
		voice_speak_immediately("You cannot interact directly with " + here.name + ".");
	}
}

void use_inventory() {
	item@ selected = inventory_current();
	if (selected is null) {
		voice_speak_immediately("No inventory item selected. Press Tab to cycle your inventory.");
		return;
	}
	if (selected.name == "rusty key") {
		item@ here = player_area.get_item(player_x, player_y);
		if (here !is null and here.name == "heavy bronze door") {
			if (vault_door_unlocked) {
				voice_speak_immediately("The bronze door is already unlocked.");
			} else {
				vault_door_unlocked = true;
				inventory_remove(@selected);
				voice_speak_immediately("You unlock the heavy bronze door with the rusty key! Press Space to enter.");
			}
		} else {
			voice_speak_immediately("There is nothing here that fits the rusty key.");
		}
	} else if (selected.name == "the Amulet of Quang") {
		voice_speak_immediately("The Amulet of Quang blazes with ancient energy and teleports you safely back to the surface. Mission accomplished!");
		game_over = true;
	} else {
		voice_speak_immediately("You cannot use " + selected.name + " right now.");
	}
}
```

## 16. Game Loop

### Exercise

Write `game_loop()` (plus `pause_game()` and `show_help()`) so every command from the interface specification in section 4 works smoothly, including tap-and-hold movement on the four arrow keys.

### Reference Solution

```nvgt
void show_help() {
	voice_speak_immediately(
		"Arrow keys to walk. L to look around the area. X to examine an object at your feet. "
		+ "T to pick up an object. Space to interact with an object. Tab to cycle inventory. "
		+ "I to inspect the selected inventory item. U to use the selected inventory item. "
		+ "Page Up and Page Down to adjust music volume. P to pause. Escape to quit."
	);
}

void pause_game() {
	music_pause();
	sound_pause_all();
	voice_speak_immediately("Game paused. Press P to resume.");
	while (true) {
		if (key_pressed(KEY_P)) {
			break;
		}
		if (key_pressed(KEY_ESCAPE)) {
			game_over = true;
			return;
		}
		wait(5);
	}
	sound_resume_all();
	music_resume();
	voice_speak_immediately("Game resumed.");
}

void game_loop() {
	timer move_timer;
	const int hold_delay = 500; // Half a second when holding an arrow key

	while (!game_over) {
		// Tap-or-hold movement
		if (key_pressed(KEY_UP) or (key_down(KEY_UP) and move_timer.elapsed >= hold_delay)) {
			move(0, 1);
			move_timer.restart();
		} else if (key_pressed(KEY_DOWN) or (key_down(KEY_DOWN) and move_timer.elapsed >= hold_delay)) {
			move(0, -1);
			move_timer.restart();
		} else if (key_pressed(KEY_RIGHT) or (key_down(KEY_RIGHT) and move_timer.elapsed >= hold_delay)) {
			move(1, 0);
			move_timer.restart();
		} else if (key_pressed(KEY_LEFT) or (key_down(KEY_LEFT) and move_timer.elapsed >= hold_delay)) {
			move(-1, 0);
			move_timer.restart();
		}

		// Area and object commands
		if (key_pressed(KEY_L)) {
			voice_speak_immediately(player_area.description);
			look(0, 1);
			look(0, -1);
			look(1, 0);
			look(-1, 0);
		} else if (key_pressed(KEY_X)) {
			examine();
		} else if (key_pressed(KEY_T)) {
			take();
		} else if (key_pressed(KEY_SPACE)) {
			use();
		}

		// Inventory commands
		if (key_pressed(KEY_TAB)) {
			inventory_cycle();
			item@ cur = inventory_current();
			if (cur is null) {
				voice_speak_immediately("Your inventory is empty.");
			} else {
				voice_speak_immediately(cur.name);
			}
		} else if (key_pressed(KEY_I)) {
			item@ cur = inventory_current();
			if (cur is null) {
				voice_speak_immediately("No inventory item selected.");
			} else {
				voice_speak_immediately(cur.description);
			}
		} else if (key_pressed(KEY_U)) {
			use_inventory();
		}

		// Music volume, help, pause, and exit
		if (key_pressed(KEY_PAGEUP)) {
			music_volume_up();
		} else if (key_pressed(KEY_PAGEDOWN)) {
			music_volume_down();
		} else if (key_pressed(KEY_F1)) {
			show_help();
		} else if (key_pressed(KEY_P)) {
			pause_game();
		} else if (key_pressed(KEY_ESCAPE)) {
			game_over = true;
		}

		wait(5);
	}
}
```

## 17. Use Your Imagination (Complete Starter Game)

### Exercise

Using the adventure framework you built, create multiple interconnected areas, puzzles, ambient positional sounds, and items. Writing a dedicated initializer function for each area keeps your world definitions tidy and easy to expand.

Below is the complete, self-contained `amulet_of_quang.nvgt` starter game with two areas (*Entrance Hall* and *Treasure Vault*), a rusty key, a locked bronze door, and the Amulet of Quang itself:

```nvgt
#include "sound_pool.nvgt"

// --- Music module ---
sound music;
int music_volume = -15;

bool fade(sound@ noise, double start_volume, double end_volume, double time, bool interruptable) {
	noise.volume = start_volume;
	timer t;
	double elapsed = t.elapsed;
	while (elapsed < time) {
		noise.volume = start_volume + (end_volume - start_volume) * elapsed / time;
		wait(10);
		elapsed = t.elapsed;
		if (key_pressed(KEY_SPACE) and interruptable) {
			return true;
		}
	}
	noise.volume = end_volume;
	return false;
}

void music_change(string music_file) {
	if (music.playing) {
		fade(@music, music_volume, -50, 500, false);
		music.stop();
	}
	if (music_file.empty()) return;
	if (music.stream(music_file)) {
		music.volume = -50;
		music.play_looped();
		fade(@music, -50, music_volume, 500, false);
	}
}

void music_stop() {
	if (music.playing) {
		fade(@music, music_volume, -50, 500, false);
		music.stop();
	}
}

void music_pause() {
	if (music.playing) music.pause();
}

void music_resume() {
	if (music.active) music.play_looped();
}

void music_volume_up() {
	if (music_volume <= -5) {
		int old_volume = music_volume;
		music_volume += 5;
		if (music.playing) fade(@music, old_volume, music_volume, 200, false);
	}
}

void music_volume_down() {
	if (music_volume >= -55) {
		int old_volume = music_volume;
		music_volume -= 5;
		if (music.playing) fade(@music, old_volume, music_volume, 200, false);
	}
}

// --- Sound effects module ---
sound_pool pool;

void sound_play_centered(string filename) {
	pool.play_stationary(filename, false);
}

void sound_pause_all() {
	pool.pause_all();
}

void sound_resume_all() {
	pool.resume_all();
}

void sound_purge() {
	pool.destroy_all();
}

// --- Speech module ---
tts_voice voice;

void voice_speak(string text) {
	voice.speak(text);
}

void voice_speak_immediately(string text) {
	voice.speak_interrupt(text);
}

void voice_stop() {
	voice.stop();
}

// --- Items and Areas ---
class item {
	string name;
	string description;
	bool takeable;

	item() {
		alert("Programming Error", "Cannot make item without parameters.");
	}

	item(string name, string description, bool takeable) {
		this.name = name;
		this.description = description;
		this.takeable = takeable;
	}
}

class area {
	int size_x;
	int size_y;
	bool[][] walls;
	item@[][] items;
	string description;
	string music_file;

	area() {
		alert("Programming Error", "Cannot construct area without parameters.");
	}

	area(int size_x, int size_y, string description, string music_file = "") {
		this.size_x = size_x;
		this.size_y = size_y;
		this.description = description;
		this.music_file = music_file;
		walls.resize(size_x);
		items.resize(size_x);
		for (int i = 0; i < size_x; i++) {
			walls[i].resize(size_y);
			items[i].resize(size_y);
			for (int j = 0; j < size_y; j++) {
				walls[i][j] = false;
				@items[i][j] = null;
			}
		}
	}

	void add_wall(int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) walls[x][y] = true;
	}

	void add_item(item@ entry, int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) @items[x][y] = @entry;
	}

	void remove_item(int x, int y) {
		if (x >= 0 and x < size_x and y >= 0 and y < size_y) @items[x][y] = null;
	}

	bool get_wall(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) return true;
		return walls[x][y];
	}

	item@ get_item(int x, int y) {
		if (x < 0 or x >= size_x or y < 0 or y >= size_y) return null;
		return @items[x][y];
	}
}

// --- Inventory module ---
item@[] inventory;
int inventory_position = -1;

void inventory_add(item@ entry) {
	inventory.insert_last(@entry);
}

bool inventory_remove(item@ entry) {
	for (uint i = 0; i < inventory.length(); i++) {
		if (inventory[i] is entry) {
			inventory.remove_at(i);
			inventory_position = -1;
			return true;
		}
	}
	return false;
}

item@ inventory_current() {
	if (inventory_position < 0 or inventory_position >= int(inventory.length())) return null;
	return @inventory[inventory_position];
}

void inventory_cycle() {
	if (inventory.length() == 0) {
		inventory_position = -1;
		return;
	}
	if (inventory_position + 1 >= int(inventory.length())) {
		inventory_position = 0;
	} else {
		inventory_position++;
	}
}

// --- Player & World state ---
area@ player_area = null;
area@ entrance_hall = null;
area@ treasure_vault = null;
int player_x = 0;
int player_y = 0;
bool vault_door_unlocked = false;
bool game_over = false;

void look(int x_increment, int y_increment) {
	if (player_area is null) return;
	if (x_increment == 0 and y_increment == 0) return;

	int x = player_x;
	int y = player_y;
	string direction;
	if (x_increment < 0) {
		if (y_increment < 0) direction = "southwest";
		else if (y_increment == 0) direction = "west";
		else direction = "northwest";
	} else if (x_increment == 0) {
		if (y_increment < 0) direction = "south";
		else direction = "north";
	} else {
		if (y_increment < 0) direction = "southeast";
		else if (y_increment == 0) direction = "east";
		else direction = "northeast";
	}

	while (true) {
		x += x_increment;
		y += y_increment;
		if (player_area.get_wall(x, y)) break;
		item@ found = player_area.get_item(x, y);
		if (found is null) continue;
		int distance = int(abs(x - player_x) + abs(y - player_y));
		voice_speak(found.name + ", " + distance + (distance == 1 ? " step " : " steps ") + direction + ".");
	}
}

int get_exit_mask(int x, int y) {
	int mask = 0;
	if (!player_area.get_wall(x, y + 1)) mask |= 1;
	if (!player_area.get_wall(x, y - 1)) mask |= 2;
	if (!player_area.get_wall(x + 1, y)) mask |= 4;
	if (!player_area.get_wall(x - 1, y)) mask |= 8;
	return mask;
}

bool move(int x_increment, int y_increment) {
	if (player_area is null) return false;
	int target_x = player_x + x_increment;
	int target_y = player_y + y_increment;
	if (player_area.get_wall(target_x, target_y)) return false;

	int old_exits = get_exit_mask(player_x, player_y);
	player_x = target_x;
	player_y = target_y;
	int new_exits = get_exit_mask(player_x, player_y);

	if (new_exits != old_exits) sound_play_centered("step_alert.wav");
	else sound_play_centered("step.wav");

	item@ here = player_area.get_item(player_x, player_y);
	if (here !is null) {
		sound_play_centered("item.wav");
		voice_speak_immediately("You reached " + here.name + ".");
	}

	if (y_increment != 0) {
		look(1, 0);
		look(-1, 0);
	}
	if (x_increment != 0) {
		look(0, 1);
		look(0, -1);
	}
	return true;
}

void enter_area(area@ destination, int start_x, int start_y) {
	@player_area = @destination;
	player_x = start_x;
	player_y = start_y;
	music_change(player_area.music_file);
	voice_speak_immediately(player_area.description);
	look(0, 1);
	look(0, -1);
	look(1, 0);
	look(-1, 0);
}

void examine() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to examine.");
		return;
	}
	voice_speak_immediately(here.description);
}

void take() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to pick up.");
		return;
	}
	if (!here.takeable) {
		voice_speak_immediately("You cannot pick up " + here.name + ".");
		return;
	}
	inventory_add(@here);
	player_area.remove_item(player_x, player_y);
	voice_speak_immediately("You picked up " + here.name + ".");
}

void use() {
	item@ here = player_area.get_item(player_x, player_y);
	if (here is null) {
		voice_speak_immediately("There is nothing here to interact with.");
		return;
	}
	if (here.name == "heavy bronze door") {
		if (!vault_door_unlocked) {
			voice_speak_immediately("The bronze door is locked. Perhaps a key from your inventory will open it.");
		} else {
			voice_speak_immediately("You push open the bronze door and step into the vault.");
			enter_area(@treasure_vault, 2, 0);
		}
	} else if (here.name == "return doorway") {
		voice_speak_immediately("You step back into the entrance hall.");
		enter_area(@entrance_hall, 2, 4);
	} else {
		voice_speak_immediately("You cannot interact directly with " + here.name + ".");
	}
}

void use_inventory() {
	item@ selected = inventory_current();
	if (selected is null) {
		voice_speak_immediately("No inventory item selected. Press Tab to cycle your inventory.");
		return;
	}
	if (selected.name == "rusty key") {
		item@ here = player_area.get_item(player_x, player_y);
		if (here !is null and here.name == "heavy bronze door") {
			if (vault_door_unlocked) {
				voice_speak_immediately("The bronze door is already unlocked.");
			} else {
				vault_door_unlocked = true;
				inventory_remove(@selected);
				voice_speak_immediately("You unlock the heavy bronze door with the rusty key! Press Space to enter.");
			}
		} else {
			voice_speak_immediately("There is nothing here that fits the rusty key.");
		}
	} else if (selected.name == "the Amulet of Quang") {
		voice_speak_immediately("The Amulet of Quang blazes with ancient energy and teleports you safely back to the surface. Mission accomplished!");
		game_over = true;
	} else {
		voice_speak_immediately("You cannot use " + selected.name + " right now.");
	}
}

void show_help() {
	voice_speak_immediately(
		"Arrow keys to walk. L to look around the area. X to examine an object at your feet. "
		+ "T to pick up an object. Space to interact with an object. Tab to cycle inventory. "
		+ "I to inspect the selected inventory item. U to use the selected inventory item. "
		+ "Page Up and Page Down to adjust music volume. P to pause. Escape to quit."
	);
}

void pause_game() {
	music_pause();
	sound_pause_all();
	voice_speak_immediately("Game paused. Press P to resume.");
	while (true) {
		if (key_pressed(KEY_P)) break;
		if (key_pressed(KEY_ESCAPE)) {
			game_over = true;
			return;
		}
		wait(5);
	}
	sound_resume_all();
	music_resume();
	voice_speak_immediately("Game resumed.");
}

void game_loop() {
	timer move_timer;
	const int hold_delay = 500;

	while (!game_over) {
		if (key_pressed(KEY_UP) or (key_down(KEY_UP) and move_timer.elapsed >= hold_delay)) {
			move(0, 1);
			move_timer.restart();
		} else if (key_pressed(KEY_DOWN) or (key_down(KEY_DOWN) and move_timer.elapsed >= hold_delay)) {
			move(0, -1);
			move_timer.restart();
		} else if (key_pressed(KEY_RIGHT) or (key_down(KEY_RIGHT) and move_timer.elapsed >= hold_delay)) {
			move(1, 0);
			move_timer.restart();
		} else if (key_pressed(KEY_LEFT) or (key_down(KEY_LEFT) and move_timer.elapsed >= hold_delay)) {
			move(-1, 0);
			move_timer.restart();
		}

		if (key_pressed(KEY_L)) {
			voice_speak_immediately(player_area.description);
			look(0, 1);
			look(0, -1);
			look(1, 0);
			look(-1, 0);
		} else if (key_pressed(KEY_X)) {
			examine();
		} else if (key_pressed(KEY_T)) {
			take();
		} else if (key_pressed(KEY_SPACE)) {
			use();
		}

		if (key_pressed(KEY_TAB)) {
			inventory_cycle();
			item@ cur = inventory_current();
			if (cur is null) voice_speak_immediately("Your inventory is empty.");
			else voice_speak_immediately(cur.name);
		} else if (key_pressed(KEY_I)) {
			item@ cur = inventory_current();
			if (cur is null) voice_speak_immediately("No inventory item selected.");
			else voice_speak_immediately(cur.description);
		} else if (key_pressed(KEY_U)) {
			use_inventory();
		}

		if (key_pressed(KEY_PAGEUP)) music_volume_up();
		else if (key_pressed(KEY_PAGEDOWN)) music_volume_down();
		else if (key_pressed(KEY_F1)) show_help();
		else if (key_pressed(KEY_P)) pause_game();
		else if (key_pressed(KEY_ESCAPE)) game_over = true;

		wait(5);
	}
}

void init_world() {
	@entrance_hall = area(5, 5, "You stand in the damp entrance hall of the sunken Kingdom of Quang. Press F1 for help.", "hall.ogg");
	entrance_hall.add_wall(1, 2);
	entrance_hall.add_wall(3, 2);
	entrance_hall.add_item(item("rusty key", "A heavy iron key covered in green sea salt.", true), 0, 3);
	entrance_hall.add_item(item("heavy bronze door", "An ornate bronze door sealing the northern vault.", false), 2, 4);

	@treasure_vault = area(5, 5, "You have entered the quiet treasure vault of the wizards of Quang.", "vault.ogg");
	treasure_vault.add_item(item("return doorway", "The open bronze doorway leading south back to the entrance hall.", false), 2, 0);
	treasure_vault.add_item(item("the Amulet of Quang", "A glowing golden amulet humming with ancient knowledge.", true), 2, 4);
}

void main() {
	show_window("The Amulet of Quang");
	init_world();
	enter_area(@entrance_hall, 2, 0);
	game_loop();
	music_stop();
	sound_purge();
	voice.speak_wait("Thanks for playing The Amulet of Quang.");
}
```

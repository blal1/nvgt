# First Person Map Tutorial: The Flooded Mine

This tutorial shows how to build a game in which the player walks through a map in first person: they face in a direction, turn, and walk ahead, and all sounds turn around them. There is also a creature that finds its way through the map. You should have read the Game Programming in Practice series or know its contents. The Pathfinder Tutorial and the Audio and 3D Spatialization Tutorial explain two of the tools in more depth.

## 1. The Game

The lift of an old mine has stopped, and the player is at the bottom. To repair it, they need three fuses, which are lying around in the mine and beeping. Something else is down there, too. It can't see, but it hears very well.

* Walking makes noise, and the creature comes to look. Sneaking is silent, but slow.
* Some tunnels are flooded. Walking in water takes twice as long, and it can't be done silently.
* The player can throw a stone. The creature runs to where it lands.
* If the creature catches the player, the game is lost. If the player brings all three fuses to the lift, it is won.

The keys:

* Left and right arrows: turn by 90 degrees
* Up and down arrows: walk forward and backward. Hold shift to sneak.
* Space: throw a stone
* L: look around, which tells how many free tiles there are in each direction
* H: a hint about the way
* C: coordinates. I: what is missing and what you have
* Escape: give up

Most of the tension comes from a single decision, which has to be made over and over: fast and loud, or slow and quiet? When you design a game of your own, look for a decision like this one, in which both sides are tempting.

Create a folder for the game, save this script there as `make_sounds.nvgt`, and run it once. It writes placeholders for all the sounds:

```NVGT
// Writes the placeholder sounds for The Flooded Mine into the current folder.
// A sound consists of short notes, given as frequencies, that follow each other. 0 is a pause.
void write(string filename, double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.allow_silent_output = true;
	synth.set_edge_fades(3, length / 3);
	for (uint i = 0; i < frequencies.length(); i++) {
		if (frequencies[i] > 0) {
			synth.freq_ms(frequencies[i], length);
		}
		synth.rest_ms(length);
	}
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	write("step.wav", {130}, 60, 4, -8);
	write("splash.wav", {500, 350, 420}, 50, 4, -10);
	write("wall.wav", {70, 60}, 60, 2, -12);
	write("fuse.wav", {1200, 0, 1200, 0, 0, 0}, 60, 2, -16); // Looped.
	write("pickup.wav", {784, 988, 1319}, 70, 3, -8);
	write("lift.wav", {220, 277, 330, 277}, 200, 4, -12); // Looped.
	write("creature.wav", {85, 95, 80, 0}, 160, 1, -8); // Looped.
	write("roar.wav", {140, 180, 160, 120, 90}, 120, 1, -4);
	write("throw.wav", {400, 600}, 60, 3, -10);
	write("stone.wav", {900, 700, 0, 800}, 40, 2, -8);
	write("caught.wav", {300, 250, 200, 150, 100, 70}, 130, 1, -4);
	write("won.wav", {523, 659, 784, 1047}, 150, 4, -6);
	alert("Done", "The sounds are ready.");
}
```

## 2. Turning

On a map, x grows toward the east and y toward the north. Directions are given in degrees: 0 is north, 90 is east, 180 is south, 270 is west. The include `rotation.nvgt` contains functions that work with these:

* `move(x, y, facing)` returns the position one step ahead. A fourth argument is added to the direction, so `move(x, y, facing, 180)` is a step backward.
* `dir_to_string(facing)` returns the name of a direction.
* `calculate_theta(facing)` converts degrees to radians.
* `calculate_x_y_angle(x1, y1, x2, y2, facing)` tells in which direction the second position lies, as seen by someone at the first position who is facing in the given direction. `calculate_x_y_string` puts the result into words.

The class `sound_pool` knows about turning as well. The methods for two and three dimensions have an argument for the rotation. It has to be in radians, so we always pass `calculate_theta(facing)`.

In this small test, the melody of a lift is five steps north of you. Turn and walk, and listen to how it moves around you:

```NVGT
#include "rotation.nvgt"
#include "sound_pool.nvgt"
#include "speech.nvgt"

void main() {
	show_window("Turning test");
	sound_pool pool;
	vector player(5, 5, 0);
	int facing = 0;
	int slot = pool.play_3d("lift.wav", player, vector(5, 10, 0), calculate_theta(facing), true);
	if (slot < 0) {
		alert("Turning test", "The sound could not be played. Is lift.wav in this folder?");
		return;
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int old_facing = facing;
		if (key_pressed(KEY_LEFT)) {
			facing = (facing + 270) % 360;
		}
		if (key_pressed(KEY_RIGHT)) {
			facing = (facing + 90) % 360;
		}
		if (facing != old_facing) {
			speak(dir_to_string(facing));
		}
		if (key_pressed(KEY_UP)) {
			player = move(player.x, player.y, facing);
		}
		pool.update_listener_3d(player, calculate_theta(facing));
	}
}
```

The sound pool uses HRTF by default, which lets you hear whether a sound is in front of or behind you, provided that you wear headphones.

## 3. The Map

The map is a grid. Each tile is rock, dry floor or water:

```NVGT
void create_map() {
	tiles.resize(0);
	tiles.resize(map_width);
	for (int x = 0; x < map_width; x++) {
		tiles[x].resize(map_height); // Everything is 0 now, which means rock.
	}
	carve(1, 1, 5, 4, dry_floor); // Lift hall, in the southwest.
	carve(12, 1, 17, 5, dry_floor); // Pump room, in the southeast.
	carve(1, 12, 6, 16, dry_floor); // Store, in the northwest.
	carve(13, 12, 18, 16, dry_floor); // Machine hall, in the northeast.
	carve(6, 2, 11, 2, dry_floor); // Southern tunnel.
	carve(7, 14, 12, 14, water); // Northern tunnel, flooded.
	carve(3, 5, 3, 11, dry_floor); // Western tunnel.
	carve(15, 6, 15, 11, dry_floor); // Eastern tunnel.
	carve(4, 8, 14, 8, dry_floor); // Middle tunnel...
	carve(8, 8, 10, 8, water); // ...with a puddle.
	fuses = {vector(16, 4, 0), vector(2, 15, 0), vector(17, 13, 0)};
}

int get_tile(int x, int y) {
	if (x < 0 or x >= map_width or y < 0 or y >= map_height) {
		return rock;
	}
	return tiles[x][y];
}
```

We start with solid rock and carve rooms and tunnels out of it:

```NVGT
void carve(int left, int bottom, int right, int top, int kind) {
	for (int x = left; x <= right; x++) {
		for (int y = bottom; y <= top; y++) {
			tiles[x][y] = kind;
		}
	}
}
```

There are four rooms, one near each corner, and tunnels between them. Look at how they are connected. The northern and the southern half both form a ring, so there is always a second way out. If a dead end led to a fuse, a player who meets the creature there could do nothing but wait for the end. Two of the shortcuts are flooded: they save distance, but cost time and make noise.

`get_tile` can be called with any position. Everything outside the map is rock, so no other function has to worry about the edges.

## 4. Finding a Way

The creature needs to find its way around corners. That is the job of the class `pathfinder`. It doesn't know our map. Instead, it asks a function of ours how difficult it is to enter a tile:

```NVGT
int tile_difficulty(int x, int y, int z, any@ data) {
	if (z != 0) {
		return 10; // Our mine has only one level.
	}
	int kind = get_tile(x, y);
	if (kind == rock) {
		return 10;
	}
	return kind == water ? 4 : 0;
}

vector[]@ find_path(vector from, vector to) {
	return finder.find(from.x, from.y, from.z, to.x, to.y, to.z, null);
}
```

The answer is a number from 0 to 9, and 10 or more stands for impossible. Water has a difficulty of 4. As a result, the creature uses a flooded tunnel only if the way around it is much longer.

A pathfinder works in three dimensions, so it also asks about the tiles above and below. Our mine has only one level, and without the first check the pathfinder would try to walk through the ceiling.

`find` returns an array with all steps from the start to the goal. The start isn't included. If there is no way, or if we are already there, the array is empty.

The pathfinder remembers the difficulties that it has asked for. `reset` makes it forget them. Call it whenever the map changes, for example when a door is opened.

## 5. Walking

```NVGT
void step(int direction, bool sneaking) {
	vector target = move(player.x, player.y, facing, direction);
	target = vector(round(target.x, 0), round(target.y, 0), 0);
	int kind = get_tile(target.x, target.y);
	step_timer.restart();
	if (kind == rock) {
		step_duration = walk_time;
		pool.play_stationary("wall.wav", false);
		return;
	}
	player = target;
	update_listener();
	step_duration = sneaking ? sneak_time : walk_time;
	if (kind == water) {
		step_duration *= water_factor;
	}
	int slot = pool.play_stationary(kind == water ? "splash.wav" : "step.wav", false);
	if (sneaking) {
		pool.update_sound_start_values(slot, 0, -15, 100); // Much quieter.
	}
	// Water can't be crossed silently.
	if (!sneaking or kind == water) {
		make_noise(player, hearing_range);
	}
	pick_up_fuse();
}
```

`move` calculates with sines and cosines, so its results may be off by a tiny fraction. We round them to whole tiles. Otherwise, a comparison such as `player == lift` could fail.

A step takes time: `step_duration` says how much, and the function that reads the keys doesn't allow another step until this time is over. So the player can simply hold the arrow key.

Each step that isn't silent calls `make_noise`, which is where the creature comes in.

## 6. The Creature

```NVGT
void make_noise(vector position, int range) {
	if (get_2d_distance(position.x, position.y, creature.x, creature.y) > range) {
		return;
	}
	if (!creature_hunting) {
		play_at("roar.wav", creature); // A warning for the player.
	}
	creature_hunting = true;
	creature_target = position;
}

void choose_random_target() {
	vector[] places = {vector(3, 3, 0), vector(14, 3, 0), vector(4, 14, 0), vector(16, 14, 0)};
	creature_target = places[random(0, places.length() - 1)];
	creature_hunting = false;
}

void move_creature() {
	int time = creature_time;
	if (get_tile(creature.x, creature.y) == water) {
		time *= water_factor;
	}
	if (creature_timer.elapsed < time) {
		return;
	}
	creature_timer.restart();
	// Right next to the player, it doesn't need its ears.
	if (get_2d_distance(player.x, player.y, creature.x, creature.y) < 2) {
		make_noise(player, 2);
	}
	vector[]@ path = find_path(creature, creature_target);
	if (@path == null or path.length() == 0) {
		choose_random_target(); // It has arrived, and there is nothing here.
		return;
	}
	creature = path[0];
	pool.update_sound_3d(creature_slot, creature.x, creature.y, creature.z);
}
```

The creature always has a target, and always walks toward it. That is all. The rest is about how the target is chosen:

* If it hears a noise, the target is the place the noise came from. A roar tells the player that they have been noticed.
* When it arrives and finds nothing, it picks one of the four rooms at random.

This leads to behavior that seems clever. Run away from it, and it follows, because each of your steps is a new noise. Stop making noise, and it goes to the place where it last heard you, looks around, and wanders off. Throw a stone, and you can watch it run after the sound. None of this had to be programmed separately.

The way is calculated again for each step the creature takes, since the target may have changed. It uses only the first tile of the path.

At 600 milliseconds per step, it is slower than a walking player and faster than a sneaking one. You can outrun it, then. But the noise you make while you run tells it exactly where you are.

`make_noise` compares the distance with a range. A normal step can be heard seven tiles away, a stone everywhere.

## 7. Helping the Player

A map that can only be heard is hard to remember, so the game needs good tools for finding your way:

```NVGT
int free_tiles(int direction) {
	int count = 0;
	vector position = player;
	while (true) {
		position = move(position.x, position.y, facing, direction);
		position = vector(round(position.x, 0), round(position.y, 0), 0);
		if (get_tile(position.x, position.y) == rock) {
			return count;
		}
		count++;
	}
	return count;
}

void look() {
	speak("Ahead " + free_tiles(0) + ", left " + free_tiles(270) + ", right " + free_tiles(90) + ", behind " + free_tiles(180) + ".");
}

// Tells the player which way to go for the nearest fuse, or for the lift.
void give_hint() {
	vector[] goals = fuses;
	if (goals.length() == 0) {
		goals.insert_last(lift);
	}
	vector[]@ best = null;
	for (uint i = 0; i < goals.length(); i++) {
		vector[]@ path = find_path(player, goals[i]);
		if (@path != null and path.length() > 0 and (@best == null or path.length() < best.length())) {
			@best = path;
		}
	}
	if (@best == null) {
		speak("You are already there.");
		return;
	}
	double angle = calculate_x_y_angle(player.x, player.y, best[0].x, best[0].y, facing);
	speak(best.length() + " steps. The way starts " + calculate_x_y_string(angle) + ".");
}
```

`look` reports what is around you in relation to the direction you are facing, because that is how you will turn next. "Right 0" means that there is a wall directly to your right.

`give_hint` uses the pathfinder for the player. It compares the ways to all missing fuses and says how long the shortest one is and in which direction it starts. The sound of a fuse tells you where it is, but not how to get there: it may be right behind a wall.

Whether to offer such help is up to you. You could limit the number of hints, or let them cost something. But consider that a player who is lost isn't having an adventure. They are just lost.

## 8. The Complete Program

Save this as `flooded_mine.nvgt` in the folder with the sounds:

```NVGT
#include "rotation.nvgt"
#include "sound_pool.nvgt"
#include "speech.nvgt"

// Kinds of tiles.
const int rock = 0;
const int dry_floor = 1;
const int water = 2;

// Settings. Times are in milliseconds.
const int map_width = 20;
const int map_height = 18;
const int walk_time = 350; // One step on dry floor.
const int sneak_time = 750;
const int creature_time = 600;
const int water_factor = 2; // Steps in water take this much longer.
const int hearing_range = 7; // How far away the creature hears a normal step.

// The world.
int[][] tiles;
vector[] fuses; // Those that haven't been found yet.
int[] fuse_slots; // Their sounds in the pool.
const vector lift(3, 1, 0);
sound_pool pool;
pathfinder finder;

// The player.
vector player;
int facing; // In degrees: 0 is north, 90 east, 180 south, 270 west.
int stones;
timer step_timer;
int step_duration; // How long the current step takes.

// The creature.
vector creature;
vector creature_target; // Where it is going.
bool creature_hunting; // True if it is following a noise.
int creature_slot;
timer creature_timer;

void carve(int left, int bottom, int right, int top, int kind) {
	for (int x = left; x <= right; x++) {
		for (int y = bottom; y <= top; y++) {
			tiles[x][y] = kind;
		}
	}
}

void create_map() {
	tiles.resize(0);
	tiles.resize(map_width);
	for (int x = 0; x < map_width; x++) {
		tiles[x].resize(map_height); // Everything is 0 now, which means rock.
	}
	carve(1, 1, 5, 4, dry_floor); // Lift hall, in the southwest.
	carve(12, 1, 17, 5, dry_floor); // Pump room, in the southeast.
	carve(1, 12, 6, 16, dry_floor); // Store, in the northwest.
	carve(13, 12, 18, 16, dry_floor); // Machine hall, in the northeast.
	carve(6, 2, 11, 2, dry_floor); // Southern tunnel.
	carve(7, 14, 12, 14, water); // Northern tunnel, flooded.
	carve(3, 5, 3, 11, dry_floor); // Western tunnel.
	carve(15, 6, 15, 11, dry_floor); // Eastern tunnel.
	carve(4, 8, 14, 8, dry_floor); // Middle tunnel...
	carve(8, 8, 10, 8, water); // ...with a puddle.
	fuses = {vector(16, 4, 0), vector(2, 15, 0), vector(17, 13, 0)};
}

int get_tile(int x, int y) {
	if (x < 0 or x >= map_width or y < 0 or y >= map_height) {
		return rock;
	}
	return tiles[x][y];
}

// Tells the pathfinder how hard it is to enter a tile, from 0 to 9. 10 means impossible.
int tile_difficulty(int x, int y, int z, any@ data) {
	if (z != 0) {
		return 10; // Our mine has only one level.
	}
	int kind = get_tile(x, y);
	if (kind == rock) {
		return 10;
	}
	return kind == water ? 4 : 0;
}

vector[]@ find_path(vector from, vector to) {
	return finder.find(from.x, from.y, from.z, to.x, to.y, to.z, null);
}

// Plays a short sound somewhere in the mine.
void play_at(string filename, vector position) {
	pool.play_3d(filename, player, position, calculate_theta(facing), false);
}

int loop_at(string filename, vector position) {
	int slot = pool.play_3d(filename, player, position, calculate_theta(facing), true);
	if (slot < 0) {
		alert("The Flooded Mine", "The sound file " + filename + " could not be played.");
		exit();
	}
	return slot;
}

void update_listener() {
	pool.update_listener_3d(player, calculate_theta(facing));
}

// The player's actions.

void turn(int degrees) {
	facing = (facing + degrees + 360) % 360;
	update_listener();
	speak(dir_to_string(facing));
}

void step(int direction, bool sneaking) {
	vector target = move(player.x, player.y, facing, direction);
	target = vector(round(target.x, 0), round(target.y, 0), 0);
	int kind = get_tile(target.x, target.y);
	step_timer.restart();
	if (kind == rock) {
		step_duration = walk_time;
		pool.play_stationary("wall.wav", false);
		return;
	}
	player = target;
	update_listener();
	step_duration = sneaking ? sneak_time : walk_time;
	if (kind == water) {
		step_duration *= water_factor;
	}
	int slot = pool.play_stationary(kind == water ? "splash.wav" : "step.wav", false);
	if (sneaking) {
		pool.update_sound_start_values(slot, 0, -15, 100); // Much quieter.
	}
	// Water can't be crossed silently.
	if (!sneaking or kind == water) {
		make_noise(player, hearing_range);
	}
	pick_up_fuse();
}

void pick_up_fuse() {
	for (uint i = 0; i < fuses.length(); i++) {
		if (fuses[i] == player) {
			pool.destroy_sound(fuse_slots[i]);
			fuses.remove_at(i);
			fuse_slots.remove_at(i);
			pool.play_stationary("pickup.wav", false);
			if (fuses.length() == 0) {
				speak("That was the last fuse. Back to the lift!");
				loop_at("lift.wav", lift);
			} else {
				speak("A fuse! " + fuses.length() + " to go.");
			}
			return;
		}
	}
}

// Throws a stone up to six tiles ahead.
void throw_stone() {
	if (stones == 0) {
		speak("You have no stones left.");
		return;
	}
	stones--;
	vector landing = player;
	for (int i = 0; i < 6; i++) {
		vector next = move(landing.x, landing.y, facing);
		next = vector(round(next.x, 0), round(next.y, 0), 0);
		if (get_tile(next.x, next.y) == rock) {
			break;
		}
		landing = next;
	}
	pool.play_stationary("throw.wav", false);
	play_at("stone.wav", landing);
	make_noise(landing, 100); // It echoes through the whole mine.
}

// Counts the free tiles in a direction relative to the player.
int free_tiles(int direction) {
	int count = 0;
	vector position = player;
	while (true) {
		position = move(position.x, position.y, facing, direction);
		position = vector(round(position.x, 0), round(position.y, 0), 0);
		if (get_tile(position.x, position.y) == rock) {
			return count;
		}
		count++;
	}
	return count;
}

void look() {
	speak("Ahead " + free_tiles(0) + ", left " + free_tiles(270) + ", right " + free_tiles(90) + ", behind " + free_tiles(180) + ".");
}

// Tells the player which way to go for the nearest fuse, or for the lift.
void give_hint() {
	vector[] goals = fuses;
	if (goals.length() == 0) {
		goals.insert_last(lift);
	}
	vector[]@ best = null;
	for (uint i = 0; i < goals.length(); i++) {
		vector[]@ path = find_path(player, goals[i]);
		if (@path != null and path.length() > 0 and (@best == null or path.length() < best.length())) {
			@best = path;
		}
	}
	if (@best == null) {
		speak("You are already there.");
		return;
	}
	double angle = calculate_x_y_angle(player.x, player.y, best[0].x, best[0].y, facing);
	speak(best.length() + " steps. The way starts " + calculate_x_y_string(angle) + ".");
}

// The creature.

// Lets the creature know about a noise, if it is close enough to hear it.
void make_noise(vector position, int range) {
	if (get_2d_distance(position.x, position.y, creature.x, creature.y) > range) {
		return;
	}
	if (!creature_hunting) {
		play_at("roar.wav", creature); // A warning for the player.
	}
	creature_hunting = true;
	creature_target = position;
}

void choose_random_target() {
	vector[] places = {vector(3, 3, 0), vector(14, 3, 0), vector(4, 14, 0), vector(16, 14, 0)};
	creature_target = places[random(0, places.length() - 1)];
	creature_hunting = false;
}

void move_creature() {
	int time = creature_time;
	if (get_tile(creature.x, creature.y) == water) {
		time *= water_factor;
	}
	if (creature_timer.elapsed < time) {
		return;
	}
	creature_timer.restart();
	// Right next to the player, it doesn't need its ears.
	if (get_2d_distance(player.x, player.y, creature.x, creature.y) < 2) {
		make_noise(player, 2);
	}
	vector[]@ path = find_path(creature, creature_target);
	if (@path == null or path.length() == 0) {
		choose_random_target(); // It has arrived, and there is nothing here.
		return;
	}
	creature = path[0];
	pool.update_sound_3d(creature_slot, creature.x, creature.y, creature.z);
}

// The game.

void start_game() {
	create_map();
	finder.set_callback_function(tile_difficulty);
	finder.reset();
	player = vector(3, 2, 0);
	facing = 0;
	stones = 4;
	step_duration = 0;
	creature = vector(17, 15, 0);
	choose_random_target();
	pool.max_distance = 25;
	update_listener();
	creature_slot = loop_at("creature.wav", creature);
	fuse_slots.resize(0);
	for (uint i = 0; i < fuses.length(); i++) {
		fuse_slots.insert_last(loop_at("fuse.wav", fuses[i]));
	}
	creature_timer.restart();
}

void read_keys() {
	if (key_pressed(KEY_LEFT)) {
		turn(-90);
	}
	if (key_pressed(KEY_RIGHT)) {
		turn(90);
	}
	if (step_timer.elapsed >= step_duration) {
		bool sneaking = key_down(KEY_LSHIFT) or key_down(KEY_RSHIFT);
		if (key_down(KEY_UP)) {
			step(0, sneaking);
		} else if (key_down(KEY_DOWN)) {
			step(180, sneaking);
		}
	}
	if (key_pressed(KEY_SPACE)) {
		throw_stone();
	}
	if (key_pressed(KEY_L)) {
		look();
	}
	if (key_pressed(KEY_H)) {
		give_hint();
	}
	if (key_pressed(KEY_C)) {
		speak(int(player.x) + ", " + int(player.y) + ", facing " + dir_to_string(facing));
	}
	if (key_pressed(KEY_I)) {
		speak(fuses.length() + " fuses missing, " + stones + " stones left.");
	}
}

// Returns the message for the end of the game.
string play() {
	start_game();
	speak("Find three fuses and return to the lift. Press H for a hint.");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return "You gave up.";
		}
		read_keys();
		if (fuses.length() == 0 and player == lift) {
			pool.play_stationary("won.wav", false);
			return "The lift takes you up into the daylight. You made it!";
		}
		vector creature_before = creature;
		move_creature();
		if (creature == player or creature_before == player) {
			pool.play_stationary("caught.wav", false);
			return "The creature got you.";
		}
	}
	return "";
}

void main() {
	show_window("The Flooded Mine");
	do {
		string result = play();
		wait(1000); // Let the last sound finish.
		pool.destroy_all();
		alert("The Flooded Mine", result);
	} while (question("The Flooded Mine", "Do you want to play again?") == 1);
}
```

Some details:

* `pool.max_distance = 25` stops the looping sounds that are far away. The pool starts them again when the player gets closer.
* In `play`, the player loses not only when the creature is on their tile, but also when it was there before it moved. Otherwise, the two could pass through each other by swapping places.
* `speak(...)` interrupts the previous message. For the messages in this game that is what we want, as each answers something the player has just done.
* The include `rotation.nvgt` defines names such as `move`, `north` and `pi`. If you use one of them for something else, you will get an error about a conflict.

## 9. Exercises

1. **Your own mine:** Add a fifth room with a fourth fuse. Before you write any code, think about where the loops are.
2. **Finer turns:** Let the player turn by 45 degrees. `move` and `dir_to_string` can deal with it. Which other functions have to change? Should it be possible to slip diagonally between two rocks?
3. **Doors:** Add a new kind of tile for a closed door, which opens when the player presses Enter in front of it. Don't forget the pathfinder.
4. **Smells:** Give the creature a second sense. For example, it could follow the player's trail for some seconds, even without a noise.
5. **Difficulty:** Make the speed of the creature, the number of stones and the hearing range depend on a level that is chosen in a menu.

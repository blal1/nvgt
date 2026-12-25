# Positional Audio with the Sound Pool

In an audio game, the player finds the way with their ears. A machine hums on the left, water drips ahead, something with an engine comes closer from behind. For this to work, every sound in the world has to be placed again each time the player takes a step, sounds that are far away should not waste memory, and short sounds have to disappear once they have finished. The class `sound_pool` in the include sound_pool.nvgt does all of that.

This article builds up a small game world in steps:

1. A corridor, where things are only to the left or right.
2. Sounds that move, and what a slot number is.
3. A room seen from above, with objects that cover an area.
4. A robot that owns several sounds.
5. A listener who can turn.
6. A finished little game on two floors.

After that come advice on settings, a list of common mistakes, and the question of when to use mixers and the sound engine directly instead of the pool.

You should know functions, arrays and classes, and how a game loop works. If you don't, begin with the Game Development Tutorial. Wear headphones while you try the programs. The pool uses HRTF by default, a process that imitates how the shape of your head and ears changes a sound. It lets you hear what is in front of you and what is behind, but only works well on headphones.

## The sounds

So that you don't have to search for files, this program writes everything that we need. Create a folder, save the program there as make_sounds.nvgt and run it once. Save all other programs of this article in the same folder.

```NVGT
// Each sound consists of short notes that follow each other. The numbers are frequencies, and 0 is a pause.
void write(string filename, double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.set_edge_fades(3, length / 3);
	for (uint i = 0; i < frequencies.length(); i++) {
		if (frequencies[i] > 0) synth.freq_ms(frequencies[i], length);
		synth.rest_ms(length);
	}
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	write("machine.wav", {110, 165, 110, 220}, 120, 1, -10); // Looped.
	write("drip.wav", {1500, 1900, 0, 0, 0, 0, 0, 0}, 70, 4, -6); // Looped.
	write("water.wav", {900, 1300, 700, 1600, 1100, 800, 1450, 1000}, 45, 1, -16); // Looped.
	write("motor.wav", {80, 95, 80, 105}, 60, 1, -8); // Looped.
	write("beep.wav", {2000, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 100, 2, -18); // Looped.
	write("stone.wav", {600, 700, 800, 700}, 50, 4, -8); // Looped.
	write("landing.wav", {200, 150, 0, 170}, 40, 2, -10);
	write("step.wav", {130}, 60, 4, -8);
	write("wall.wav", {70, 60}, 60, 2, -12);
	write("ladder.wav", {300, 350, 400}, 60, 4, -8);
	write("fixed.wav", {784, 988, 1319}, 80, 3, -8);
	write("hit.wav", {300, 200, 120}, 100, 1, -6);
	alert("Done", "The sounds are ready.");
}
```

The sounds are crude, but there is one thing to learn from them: they contain many frequencies. A pure sine tone is very hard to locate, on headphones just as in real life. Rough, noisy and clicking sounds are easy to locate. Remember this when you choose the sounds of important objects.

Sounds that are placed in the world should also be mono recordings. A stereo recording already contains a left and a right side of its own, and that contradicts the position that you give it.

## Step 1: a corridor

In a corridor, every position is a single number. Tile 0 is at the left end and tile 40 at the right. The player walks with the left and right arrow keys, a machine stands on tile 12, and on tile 30 the ceiling leaks.

```NVGT
#include "sound_pool.nvgt"
#include "speech.nvgt"

const int corridor_end = 40;
const int step_time = 300; // Milliseconds between two steps.
sound_pool pool;
int player = 0;
timer step_timer;

void main() {
	show_window("Corridor");
	pool.max_distance = 35;
	if (pool.play_1d("machine.wav", player, 12, true) < 0) {
		alert("Error", "machine.wav can't be played. Run make_sounds.nvgt in this folder first.");
		return;
	}
	pool.play_1d("drip.wav", player, 30, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (step_timer.elapsed >= step_time) {
			if (key_down(KEY_LEFT)) walk(-1);
			else if (key_down(KEY_RIGHT)) walk(1);
		}
		if (key_pressed(KEY_C)) speak("Tile " + player);
		pool.update_listener_1d(player);
	}
}

void walk(int direction) {
	step_timer.restart();
	int target = player + direction;
	if (target < 0 or target > corridor_end) {
		pool.play_stationary("wall.wav", false);
		return;
	}
	player = target;
	pool.play_stationary("step.wav", false);
}
```

Walk to the right. The machine becomes louder, is in the middle of your head for a moment, and then falls behind on the left while the dripping comes closer.

There are four kinds of calls here, and they are the core of everything that follows:

* `play_1d` starts a sound that has a place in the world. Its arguments are the file, the position of the listener, the position of the sound, and whether it is looped. The pool needs to know the position of the listener because the sound must be right from the first moment.
* `play_stationary` starts a sound without a place. It is always heard in the middle at full volume. Use it for what the player does, for menus and for music.
* `update_listener_1d` tells the pool where the player is now. It then places all sounds again.
* `max_distance` is the distance in tiles from which on a sound is no longer worth the effort. Looping sounds beyond it are closed and are loaded again when the player comes back.

`update_listener_1d` is called in every round of the loop, although the player hasn't moved in most of them. This costs next to nothing, and you can never forget it.

Why do we check only the first sound for an error? The play methods return a negative number if something went wrong, in most cases because the file is missing. A missing sound is silent, and in a game full of sounds you may not notice it for weeks. While you develop, it is a good idea to check every sound. A short function of your own that calls the play method and writes a line into a log file makes this easy.

### Looping sounds and one-shot sounds

The machine and the dripping are part of the world. They are looped, they exist until you remove them, and they are always there even if the player is too far away to hear them.

The footsteps are one-shot sounds. You start them and never think of them again. When one has finished, the pool frees its place by itself. Because each footstep has a place of its own, a new one doesn't cut off the last one, as would happen with a single `sound` object.

One-shot sounds can have a position too: `pool.play_1d("landing.wav", player, 20, false)` is something that falls down on tile 20. If the player walks on while it plays, it is moved like all others.

## Step 2: moving sounds and slot numbers

Each play method returns a number, the slot. Think of the pool as a wall with 100 numbered shelves. Every sound is put on a free shelf, and you get the number of the shelf. With this number you can move, pause, change or destroy the sound.

Now the player can throw a stone with the space bar. It flies 15 tiles to the right and whistles on its way:

```NVGT
#include "sound_pool.nvgt"

sound_pool pool;
int player = 0;
int stone = -1; // The slot of the flying stone, or -1 if there is none.
int stone_x, stone_target;
timer stone_timer;

void main() {
	show_window("Stones");
	pool.max_distance = 35;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) player--;
		if (key_pressed(KEY_RIGHT)) player++;
		if (key_pressed(KEY_SPACE) and stone == -1) throw_stone();
		update_stone();
		pool.update_listener_1d(player);
	}
}

void throw_stone() {
	stone_x = player;
	stone_target = player + 15;
	stone = pool.play_1d("stone.wav", player, stone_x, true);
	stone_timer.restart();
}

void update_stone() {
	if (stone == -1 or stone_timer.elapsed < 60) return;
	stone_timer.restart();
	stone_x++;
	pool.update_sound_1d(stone, stone_x);
	if (stone_x < stone_target) return;
	pool.destroy_sound(stone);
	stone = -1;
	pool.play_1d("landing.wav", player, stone_x, false);
}
```

`update_sound_1d` moves a sound that is already playing. It takes whole numbers, so everything that moves does so in steps of one tile. At 60 milliseconds per tile this sounds like an even flight.

Look at the line `stone = -1;` after the sound has been destroyed. It is the most important line of the program. After `destroy_sound`, shelf number 5 is empty, and the next footstep may be put there. If your variable still says 5, you believe that you are moving the stone, but you are moving the footstep. Such errors are nasty, because they only happen now and then. All methods accept -1 and do nothing, so a variable with -1 is safe.

### Who may keep a number?

* The number of a looping sound is yours until you call `destroy_sound`.
* The number of a one-shot sound is only yours while the sound plays. After that, the shelf goes to somebody else, and nobody tells you.
* If you need the number of a one-shot sound afterwards, pass true for the last argument, persistent. Then the shelf stays yours, even if the sound has finished, until you call `destroy_sound`.

Persistent is what you want if the game has to wait for the end of a sound, for example of a recorded message:

```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Message");
	sound_pool pool;
	int message = pool.play_stationary("fixed.wav", false, true);
	while (pool.sound_is_playing(message)) wait(5);
	pool.destroy_sound(message);
	alert("Message", "It has ended.");
}
```

But if you forget `destroy_sound` for persistent sounds, the shelves fill up one by one. When none is left, the play methods return -1 and the game becomes silent. So make sounds persistent only if you really have to.

## Step 3: a room seen from above

With a second coordinate the world becomes a plane. X still goes from left to right, and y goes forward, away from you. On a map, x points to the east and y to the north.

The methods now have the ending `_2d`. The room of the next program is 20 tiles wide and 15 deep. A machine stands in the northeast, and a stream flows through the whole room from west to east.

```NVGT
#include "sound_pool.nvgt"
#include "speech.nvgt"

const int width = 20, depth = 15;
sound_pool pool;
int x = 10, y = 2;
timer step_timer;

void main() {
	show_window("Room");
	pool.max_distance = 35;
	pool.play_2d("machine.wav", x, y, 17, 12, true);
	// The stream begins on tile 0, 8 and extends 19 tiles to the right and one tile forward.
	pool.play_extended_2d("water.wav", x, y, 0, 8, 0, 0, 19, 0, 1, true, 0, 0, -4, 100);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (step_timer.elapsed >= 250) {
			if (key_down(KEY_LEFT)) walk(-1, 0);
			else if (key_down(KEY_RIGHT)) walk(1, 0);
			else if (key_down(KEY_UP)) walk(0, 1);
			else if (key_down(KEY_DOWN)) walk(0, -1);
		}
		if (key_pressed(KEY_C)) speak(x + ", " + y);
		pool.update_listener_2d(x, y);
	}
}

void walk(int change_x, int change_y) {
	step_timer.restart();
	int new_x = x + change_x, new_y = y + change_y;
	if (new_x < 0 or new_x >= width or new_y < 0 or new_y >= depth) {
		// The wall is heard from the side on which it is.
		pool.play_2d("wall.wav", x, y, new_x, new_y, false);
		return;
	}
	x = new_x;
	y = new_y;
	pool.play_stationary("step.wav", false);
}
```

A small detail makes a big difference here: the bump against the wall is played at the position of the wall and not as a stationary sound. The player hears immediately which way is blocked.

### Ranges: sounds that cover an area

If the stream were a single point in the middle of the room, it would sound wrong. Somebody who stands at its western end, with wet feet, would hear the water ten tiles away. A range turns the point into a rectangle:

* Inside of the rectangle, the sound has full volume and no direction. The player is in the middle of it.
* Outside, the sound comes from the nearest point of the edge. If you walk along the stream, it stays beside you, like a real one.

`play_extended_2d` takes many arguments. In order, they are: the file, the position of the listener, the position of the sound, the rotation, the ranges to the left, right, backward and forward, looping, the offset in milliseconds at which the sound begins, the start values for pan, volume and pitch, and if you wish the persistent argument and a mixer.

The ranges are counted from the position of the sound. Many maps store an area by its lowest and highest coordinates. In that case, use the lowest coordinates as the position, 0 to the left and backward, and the differences to the right and forward. This stream reaches from 0, 8 to 19, 9, so the ranges are 19 and 1.

Good uses for a range are rivers, lawns, roads, a crowd, a long conveyor belt, or the wind at the edge of a cliff. An area can also change while the game runs: `update_sound_range_2d` lets a fire spread.

### Start values

The last three numbers of the call are the start values: 0 for the pan, -4 for the volume and 100 for the pitch. They describe the sound itself, before its position comes into play. The volume is in decibels, where 0 is the original and -6 about half the amplitude. The pitch is a percentage.

With start values, one file can serve several objects. Two machines with the pitches 100 and 85 can be told apart easily. To change the values later, call `update_sound_start_values`. An engine that revs up is a pitch that rises from 80 to 160. Always pass all three values, since the call replaces them all.

Don't use the start pan for objects in the world. Their direction is the task of the pool.

## Step 4: a robot with several sounds

A robot has an engine, and it also beeps so that nobody trips over it. Those are two sounds in two slots, and with three robots there would be six. Instead of keeping all these numbers, give the sounds an owner. An owner is simply a text:

```NVGT
#include "sound_pool.nvgt"

sound_pool pool;
vector player(10, 2, 0);

class robot {
	string owner;
	vector position;
	int direction = 1;
	timer move_timer;

	robot(string name, vector start) {
		owner = "robot." + name + ".";
		position = start;
		add_sound("motor.wav");
		add_sound("beep.wav");
	}
	void add_sound(string filename) {
		int slot = pool.play_3d(filename, player, position, 0, true);
		pool.set_sound_owner(slot, owner);
	}
	void update() {
		if (move_timer.elapsed < 350) return;
		move_timer.restart();
		position.x += direction;
		if (position.x <= 0 or position.x >= 19) direction = -direction;
		pool.update_sounds_3d(owner, position); // Moves the engine and the beeping.
	}
	void destroy() {
		pool.destroy_sounds(owner);
	}
}

void main() {
	show_window("Robots");
	robot first("cleaner", vector(0, 5, 0));
	robot second("guard", vector(15, 9, 0));
	bool guard_exists = true;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		first.update();
		if (guard_exists) second.update();
		if (key_pressed(KEY_SPACE)) { // Switches the guard off.
			second.destroy();
			guard_exists = false;
		}
		pool.update_listener_3d(player);
	}
}
```

The object no longer knows anything about slots. It says "move everything that belongs to me" and "remove everything that belongs to me".

There is no `update_sounds_2d`. The methods for owners exist only for three dimensions, so the program uses `play_3d` and `update_listener_3d` with a z coordinate of 0. That's no loss. Many games use vectors and the 3D methods from the beginning, even if nothing in them ever leaves the ground.

### Why the names end with a period

The pool only compares the beginning of an owner's name. If you had named the robots "robot1" to "robot10", then `destroy_sounds("robot1")` would silence number 10 as well. With a period at the end this can't happen, because "robot.1." is not the beginning of "robot.10.".

You can also use this on purpose. `pool.destroy_sounds("robot.")` removes all robots, and `pool.set_sounds_amp("robot.", 0, 0.3)` makes all of them quieter. Begin the name with the largest group, such as the floor or the building, then the kind of object, then its own name.

An empty text is the beginning of every name, so `pool.destroy_sounds("")` destroys all sounds of the pool. Take care that the variable with the name is never empty.

If you need one particular sound of an owner, give it a priority as the third argument of `set_sound_owner`. `get_sound_by_owner(owner, priority)` then returns its slot. The priority is a number of your choice that tells the sounds of one owner apart, and has nothing to do with how important a sound is.

## Step 5: turning

Up to now the player always looked to the north, and the up arrow was a step to the north. In a game in the first person, the player turns with left and right and walks in the direction they are facing. Then everything around them has to turn as well: whoever looks to the east hears the machine in the north on their left.

The pool does this if you tell it the direction. All methods for two and three dimensions have an argument named rotation. Two units are involved here, and mixing them up is the most frequent error:

* Your game counts in degrees, clockwise like a compass. 0 is north, 90 is east, 180 is south and 270 is west. The functions `turnleft`, `turnright` and `move` in the include rotation.nvgt work with degrees. The sound pool already includes this file.
* The sound pool expects radians. `calculate_theta` converts degrees to radians. Put it around the direction every time you pass one to the pool.

```NVGT
#include "sound_pool.nvgt"
#include "speech.nvgt"

void main() {
	show_window("Turning");
	sound_pool pool;
	pool.max_distance = 35;
	vector player(0, 0, 0);
	double facing = 0;
	pool.play_3d("machine.wav", player, vector(0, 8, 0), calculate_theta(facing), true); // North.
	pool.play_3d("drip.wav", player, vector(8, 0, 0), calculate_theta(facing), true); // East.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		double old_facing = facing;
		if (key_pressed(KEY_LEFT)) facing = turnleft(facing, 45);
		if (key_pressed(KEY_RIGHT)) facing = turnright(facing, 45);
		if (facing != old_facing) speak(dir_to_string(int(facing)));
		if (key_pressed(KEY_UP)) {
			player = move(player.x, player.y, facing);
			pool.play_stationary("step.wav", false);
		}
		if (key_pressed(KEY_C)) speak(round(player.x, 1) + ", " + round(player.y, 1));
		pool.update_listener_3d(player, calculate_theta(facing));
	}
}
```

Press right arrow twice. You are looking to the east now, so the dripping is in front of you and the machine on your left. Turn twice more, and the machine is behind you.

`move` returns the position one step ahead. At 45 degrees, this step goes partly to the east and partly to the north, and the coordinates become fractions such as 0.7. The pool accepts fractions for the listener. If your map consists of tiles, round the position when you look up a tile, or let the player turn by 90 degrees only, as the game in the next step does.

### In front or behind?

Many players find it hard to tell sounds in front of them from sounds behind them. There are several ways to help:

* HRTF makes a difference between the two, and is on unless you set the `hrtf` property of the pool to false.
* `behind_pitch_decrease` lowers the pitch of everything behind the player by a few percent. The default of 0.25 can't really be heard. With 5 it is a clear signal, though music and melodies then sound out of tune.
* Turning is the best help. If a sound moves to the left when you turn right, it is in front of you. Let the player turn quickly and without a penalty.

## Step 6: a game on two floors

Now everything comes together. You are the plumber in an old cellar with two floors. Three pipes are leaking somewhere. Find them by ear and repair them, and keep out of the way of the cleaning robot, which has not noticed that you are there.

Each floor consists of two rooms with a wall between them and one door in it. A ladder connects the floors.

The keys: left and right turn, up and down walk, page up and page down climb the ladder, space repairs a pipe that is no more than one tile away, H gives a hint, C tells where you are, and escape ends the game.

```NVGT
#include "sound_pool.nvgt"
#include "speech.nvgt"

const int width = 15, depth = 9; // The size of each floor.
const int wall_x = 7, door_y = 4; // The wall between the rooms, and the door in it.
const int floor_height = 4; // How far apart the two floors are.
const vector ladder(2, 4, 0);

sound_pool pool;
vector player(2, 1, 0);
double facing = 0;
int hits = 0;
vector[] leaks;
string[] leak_owners;
timer step_timer;

string floor_owner(double z) {
	return z > 0 ? "upper." : "lower.";
}

void add_sound(string filename, vector position, string owner, float volume = 0, float pitch = 100) {
	int slot = pool.play_extended_3d(filename, player.x, player.y, player.z, position.x, position.y, position.z, calculate_theta(facing), 0, 0, 0, 0, 0, 0, true, 0, 0, volume, pitch);
	pool.set_sound_owner(slot, owner);
}

// The class of the cleaning robot, which drives to and fro on the lower floor.
class robot {
	vector position = vector(13, 4, 0);
	int direction = -1;
	timer move_timer;

	void create() {
		add_sound("motor.wav", position, "lower.robot.");
		add_sound("beep.wav", position, "lower.robot.", -4);
	}
	void update() {
		if (move_timer.elapsed < 450) return;
		move_timer.restart();
		drive();
	}
	void drive() {
		vector next = position + vector(direction, 0, 0);
		if (next.x < 0 or next.x >= width) {
			direction = -direction;
			return;
		}
		if (next == player) {
			hits++;
			direction = -direction; // It is startled and turns round.
			pool.play_stationary("hit.wav", false);
			return;
		}
		position = next;
		pool.update_sounds_3d("lower.robot.", position);
	}
}
robot cleaner;

bool is_free(vector p) {
	if (p.x < 0 or p.x >= width or p.y < 0 or p.y >= depth) return false;
	return p.x != wall_x or p.y == door_y;
}

void create_leaks() {
	while (leaks.length() < 3) {
		vector p(random(0, width - 1), random(0, depth - 1), random(0, 1) * floor_height);
		if (!is_free(p) or leaks.find(p) > -1 or p.y == door_y) continue; // Row 4 belongs to the ladder, the door and the robot.
		string owner = floor_owner(p.z) + "leak." + leaks.length() + ".";
		add_sound("drip.wav", p, owner, 0, 85 + leaks.length() * 20); // Each one has a pitch of its own.
		leaks.insert_last(p);
		leak_owners.insert_last(owner);
	}
}

// Everything on the other floor is muted by the ceiling.
void update_ceiling() {
	pool.set_sounds_amp("lower.", 0, player.z == 0 ? 1.0 : 0.4);
	pool.set_sounds_amp("upper.", 0, player.z > 0 ? 1.0 : 0.4);
}

void walk(int direction) {
	step_timer.restart();
	vector target = move(player.x, player.y, player.z, facing, direction);
	target = vector(round(target.x, 0), round(target.y, 0), player.z);
	if (!is_free(target) or target == cleaner.position) {
		pool.play_3d("wall.wav", player, target, calculate_theta(facing), false);
		return;
	}
	player = target;
	pool.play_stationary("step.wav", false);
	if (player.x == ladder.x and player.y == ladder.y) speak("Ladder");
	else if (player.x == wall_x) speak("Door");
}

void climb(bool up) {
	if (player.x != ladder.x or player.y != ladder.y) {
		speak("There is no ladder here.");
		return;
	}
	double target = up ? floor_height : 0;
	if (player.z == target) {
		speak(up ? "You are already on the upper floor." : "You are already on the lower floor.");
		return;
	}
	player.z = target;
	pool.play_stationary("ladder.wav", false);
	update_ceiling();
	speak(up ? "Upper floor" : "Lower floor");
}

void repair() {
	for (uint i = 0; i < leaks.length(); i++) {
		if (get_3d_distance(player, leaks[i]) > 1.5) continue;
		pool.destroy_sounds(leak_owners[i]);
		leaks.remove_at(i);
		leak_owners.remove_at(i);
		pool.play_stationary("fixed.wav", false);
		speak(leaks.length() + " left");
		return;
	}
	speak("Nothing is leaking here.");
}

string hint() {
	uint nearest = 0;
	for (uint i = 1; i < leaks.length(); i++) {
		if (get_3d_distance(player, leaks[i]) < get_3d_distance(player, leaks[nearest])) nearest = i;
	}
	vector leak = leaks[nearest];
	double angle = calculate_x_y_angle(player.x, player.y, leak.x, leak.y, facing);
	return calculate_x_y_string3d(angle, player.z, leak.z);
}

void main() {
	show_window("The leaking cellar");
	pool.max_distance = 35;
	pool.behind_pitch_decrease = 5;
	create_leaks();
	cleaner.create();
	update_ceiling();
	speak("Three pipes are leaking. Find them.");
	timer game_timer;
	while (leaks.length() > 0 and hits < 3) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_pressed(KEY_LEFT)) turn(turnleft(facing, 90));
		if (key_pressed(KEY_RIGHT)) turn(turnright(facing, 90));
		if (step_timer.elapsed >= 300) {
			if (key_down(KEY_UP)) walk(0);
			else if (key_down(KEY_DOWN)) walk(180);
		}
		if (key_pressed(KEY_PAGEUP)) climb(true);
		if (key_pressed(KEY_PAGEDOWN)) climb(false);
		if (key_pressed(KEY_SPACE)) repair();
		if (key_pressed(KEY_H) and leaks.length() > 0) speak(hint());
		if (key_pressed(KEY_C)) speak(player.x + ", " + player.y + (player.z > 0 ? ", upper floor, " : ", lower floor, ") + dir_to_string(int(facing)));
		cleaner.update();
		pool.update_listener_3d(player, calculate_theta(facing));
	}
	int seconds = game_timer.elapsed / 1000;
	pool.destroy_all();
	if (hits >= 3) alert("The end", "The robot has bumped into you three times. You go home.");
	else alert("Done", "All pipes are tight again after " + seconds + " seconds.");
}

void turn(double new_facing) {
	facing = new_facing;
	speak(dir_to_string(int(facing)));
}
```

Let us look at what is new.

**One function for all objects.** `add_sound` is the only place that calls the long method. If you want to try different settings for the whole world, you only change this function.

**Height.** The z coordinate points up. The upper floor is 4 units above the lower one, although in the game it is just "the other floor". If the distance were 1, you could hardly hear the difference. The numbers in your game don't have to be metres. They have to sound right.

**The muted ceiling.** The owner of each sound begins with the floor it belongs to, "upper." or "lower.". So one call of `set_sounds_amp` is enough to make all sounds of a floor quieter. The amp is a factor for the amplitude: 1 is unchanged and 0.4 about 8 decibels quieter. It is stored with the sound and comes in addition to its start volume and distance. Calls to `set_sounds_amp` only reach sounds that already exist, so `main` calls `update_ceiling` once everything has been created.

**Different pitches.** All leaks use the same file, but with pitches of 85, 105 and 125. Three identical sounds would melt into one, and the player couldn't tell how many leaks are left.

**The wall is heard where it is.** As in the room of step 3, the bump comes from in front or from behind, depending on whether you walk forward or backward.

**The hint.** `calculate_x_y_angle` returns the direction of the leak as the player hears it, and `calculate_x_y_string3d` turns it into words such as "above, straight off to the left". A key like this helps players who can't hear directions well, those who are deaf in one ear, and everybody who plays without headphones.

Ideas for you: more floors, a stream with a range that makes noise when you wade through it, a second robot, or a time limit. Each of these is only a few lines, because the pool does the work.

## Side-scrollers: when y means up

In a side-scroller, x is left and right and y is the height. If you pass such a y to the pool, a bird above the player would be heard in front of them. Write this line at the beginning of `main`, before a pool is created or used:

`sound_pool_default_y_elevation = true;`

From then on the pool treats y as height and z as depth. As pools are often global variables, which are created before `main` begins, it is good to know that the update methods also read this setting. There is a property `y_is_elevation` in the pool itself, but the methods that update the listener overwrite it with the global setting each time, unless you pass false for the last argument of `update_listener_3d`. So use the global one.

## Getting the settings right

How far a sound can be heard is a part of the rules of your game. If all sounds carry far, the player hears twenty at once and can't make out any of them. If they don't carry far enough, the player walks through emptiness.

* `volume_step` determines how quickly sounds become quieter. The default is 1, with which a sound loses about 16 decibels in 10 tiles, and at 35 tiles hardly anything is left. For small rooms, try 1.5 or 2. For wide landscapes, 0.5.
* `update_sound_positioning_values` changes this for a single sound. A ticking bomb may have a volume step of 2, a waterfall 0.3.
* However low the volume step is, a sound becomes silent at 50 units, a limit of the sound object itself. For a bell that is heard across the whole map, write `pool.items[slot].handle.max_distance = 200;` after you have played it, and leave the `max_distance` of the pool at 0.
* `max_distance` of the pool isn't meant to shape the sound. It saves memory and processing time. Set it to a distance at which the sounds are practically silent anyway, between 30 and 40 with the default volume step. If it is too low, sounds are suddenly cut off.
* `pan_step` can be lowered to make directions less extreme. With HRTF, 1 is already the maximum.

A sound takes over these settings at the moment it is played. If you change a property of the pool afterwards, nothing happens to the sounds that already exist.

The distance that `max_distance` refers to is the sum of the distances on each axis. A sound 20 tiles to the east and 20 to the north is 40 tiles away for this purpose, although in a straight line it is 28.

If you offer the choice between headphones and loudspeakers in your options, set the `hrtf` property accordingly, and create the sounds of the current map again afterwards.

## Large maps

A pool has 100 slots unless you ask for more. Every looping sound takes one, also when it is out of range and closed. Count the looping sounds of your largest map, add some 50 for footsteps, shots and the like, and pass the sum when you create the pool: `sound_pool pool(300);`.

You can use several pools. This is useful if a part of your game should be handled separately. With a pool for the world and one for the menus, `world.pause_all()` pauses the game while the sounds of the menu go on. `world.destroy_all()` clears the map without cutting off the music.

A looping sound that comes back into range is loaded again and begins from the start. For a machine or a river this doesn't matter. A radio that plays a long programme would start again each time. Put such a sound into a pool without `max_distance`, or play it as a `sound` object of your own.

## Finding errors

You can't look at a sound, but you can ask the pool about it. This function returns a list of everything that is in use. Bind it to a key during development, and copy the text to the clipboard or write it to a file:

```NVGT
#include "sound_pool.nvgt"

string describe(sound_pool@ pool) {
	string report;
	for (uint i = 0; i < pool.items.length(); i++) {
		sound_pool_item@ item = pool.items[i];
		if (!pool.sound_is_active(i)) continue;
		report += i + ": " + item.filename;
		if (item.stationary) report += ", stationary";
		else report += " at " + item.x + ", " + item.y + ", " + item.z;
		if (!item.owner.empty()) report += ", owner " + item.owner;
		report += pool.sound_is_playing(i) ? ", playing\n" : ", silent\n";
	}
	return report.empty() ? "The pool is empty." : report;
}

void main() {
	show_window("Pool report");
	sound_pool pool;
	pool.max_distance = 20;
	pool.play_2d("machine.wav", 0, 0, 5, 5, true);
	pool.set_sound_owner(pool.play_2d("motor.wav", 0, 0, 50, 0, true), "robot.1."); // Too far away.
	info_box("Pool", "Sounds in use", describe(pool));
}
```

### Common mistakes

* **Everything is heard from the wrong direction after turning.** Somewhere you passed degrees instead of radians. Search for `update_listener` and `play_` and check that `calculate_theta` is there each time.
* **Sounds jump to the north for a moment when a new one is played.** The version of `play_2d` without a rotation was used in a game with rotation. Pass the rotation to every play method. Leaving it out of `update_listener_2d` has a lasting effect: the player then always faces north.
* **Everything is far too quiet or silent.** Your code also moves the listener of the sound engine, with `sound_set_listener_position` or `set_listener_position`. The pool calculates the position of the player on its own and places the sounds around the point 0, 0, 0. If the listener of the engine is somewhere else, the position counts twice. Use either one or the other, never both.
* **A wrong sound stops or moves.** A slot number was used after its sound had ended. Set the variable to -1 after `destroy_sound`, and pass true for persistent if you need the number of a one-shot sound later.
* **After some time no new sounds are heard.** All slots are taken. In most cases, sounds are created in the game loop again and again, or persistent sounds are never destroyed. The report shows which file fills the pool.
* **An object doesn't stop sounding.** Looping sounds never end by themselves. When an enemy dies or an object is removed, call `destroy_sounds` with its owner. When the map changes, call `destroy_all`.
* **A sound in the pool ignores the volume that I set.** You changed `pool.items[slot].handle.volume`. This is lost when the sound is loaded again. Use `update_sound_start_values`. Changes to the pitch or position through the handle are even overwritten at the next update.
* **`play_2d` returns -2.** This is not an error. The sound doesn't loop and is too far away, so it wasn't played.
* **The order of the arguments.** In all play methods the listener comes first and the sound second. If you swap them, left and right as well as front and back are reversed.

## The pool, mixers, or the engine directly?

The sound pool comes from BGT and does its work with the means of that time: it moves all sounds around a listener who never moves. The sound system of NVGT can do more. It knows a listener with a position and a direction itself, and it can place each `sound` and each `mixer` in the world. The Audio and 3D Spatialization Tutorial explains this from the ground up.

### A pool with mixers

The two aren't opposites. A pool can send its sounds into a mixer, and that gives you two things that every larger game needs: separate volumes for the options menu, and effects for a whole group of sounds.

```NVGT
#include "sound_pool.nvgt"
#include "speech.nvgt"

void main() {
	show_window("Mixers");
	mixer world, ui;
	sound_pool pool;
	@pool.mixer = world; // Everything in the pool goes here unless another mixer is given.
	pool.play_2d("water.wav", 0, 0, 4, 4, true);
	pool.play_2d("machine.wav", 0, 0, -6, 2, true);
	audio_low_pass_filter muffle(600, 4);
	bool under_water = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_PAGEDOWN)) world.volume -= 2;
		if (key_pressed(KEY_PAGEUP) and world.volume < 0) world.volume += 2;
		if (key_pressed(KEY_RETURN)) pool.play_stationary_extended("fixed.wav", false, 0, 0, 0, 100, false, ui); // Not affected by the volume or the filter.
		if (key_pressed(KEY_SPACE)) {
			under_water = !under_water;
			if (under_water) world.effects_chain.add_node(muffle);
			else world.effects_chain.remove_node(muffle);
			speak(under_water ? "Under water" : "On the surface");
		}
		pool.update_listener_2d(0, 0);
	}
}
```

Don't give a position to a mixer that receives sounds from a pool. The pool has already placed each of them.

### The engine directly

This is the turning program of step 5 without a pool:

```NVGT
#include "rotation.nvgt"

sound machine, dripping;

bool place(sound@ s, string filename, vector position) {
	if (!s.load(filename)) return false;
	s.hrtf = true;
	s.set_position_3d(position); // Once. It never has to be calculated again.
	return s.play_looped();
}

void main() {
	show_window("Without a pool");
	if (!place(machine, "machine.wav", vector(0, 8, 0)) or !place(dripping, "drip.wav", vector(8, 0, 0))) {
		alert("Error", "Run make_sounds.nvgt in this folder first.");
		return;
	}
	vector player(0, 0, 0);
	double facing = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) facing = turnleft(facing, 45);
		if (key_pressed(KEY_RIGHT)) facing = turnright(facing, 45);
		if (key_pressed(KEY_UP)) player = move(player.x, player.y, facing);
		double theta = calculate_theta(facing);
		sound_default_engine.set_listener_position(0, player);
		sound_default_engine.set_listener_direction(0, sin(theta), cos(theta), 0);
	}
}
```

You tell each sound where it is, and the engine where the player is. In return you look after the objects yourself: a sound ends when the last variable that refers to it disappears.

Which one should you choose?

* Use the **pool** if you port a game from BGT, if your world consists of tiles, if you have many one-shot sounds and a large number of looping ones, or if you want to get going quickly. Owners, ranges and closing distant sounds are already there.
* Use **the engine with a mixer for each object** if things move smoothly in fractions of a unit, if an object makes many sounds at once, if walls should block sounds with the nvgt_phonon plugin, or if you need cones, the Doppler effect, or a reverb that depends on distance. The `sound_environment` of the plugin positions sounds with the listener of the engine and therefore doesn't work together with a pool.
* If you begin with the pool and outgrow it, you don't have to rewrite everything. Hide the sounds behind functions such as `add_sound` in our game. Then only those have to change.

## Where to go from here

* The First Person Map Tutorial, The Flooded Mine, uses the same technique for a complete game with an enemy that hunts the player.
* The Side Scroller Tutorial, Rooftop Run, shows a game in which y is the height.
* The reference of the Legacy Sound Manager describes each method of the pool.
* The reference of rotation.nvgt lists further functions for directions and distances.

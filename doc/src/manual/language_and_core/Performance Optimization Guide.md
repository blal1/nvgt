# Performance Optimization Guide
Your game works, but as it grows, something changes. Footsteps come a moment too late, music stutters when an enemy appears, or the fan of the laptop starts to roar. This guide shows how to find out what is slow and how to fix the causes that are most common in audio games.

The order of work is always the same: measure, find the one place that costs the most, change it, and measure again. Guessing rarely works. A line that looks expensive may take no time worth mentioning, while an innocent one runs 50000 times per frame.

The numbers in this guide were measured on one laptop with an AMD Ryzen AI 5 340 processor and Windows 11. On your computer they will differ, so what matters is the difference between two ways of doing something. The programs that print results use `#pragma console`, so run them with the command line version of NVGT, for example `nvgt test.nvgt`.

## How fast is fast enough?
The main loop of a typical game does its work and then calls `wait(5)`. One turn of this loop is called a frame. If the work takes 1 millisecond, the game reacts to a key within a few milliseconds. If it takes 100 milliseconds, every key press can be noticed that much later, and sounds that should be moved or started have to wait as well.

There are two kinds of slowness, and they have different causes:
* Every frame is a little too slow. Then something that runs in each frame does too much work, such as comparing every object with every other object.
* Most frames are fast, but some take very long. The player hears this as hiccups. Typical causes are loading a sound, reading or writing a file, creating a map, or a request to the internet.

## Measuring time
The `timer` object counts milliseconds:

```NVGT
#pragma console

void main() {
	timer t;
	int sum = 0;
	for (int i = 0; i < 1000000; i++) sum += i;
	println("The loop took " + t.elapsed + " ms");
}
```

For something short, a millisecond is too coarse. Either repeat the work a thousand times and measure all of it together, or use `microticks()`, which returns a time in microseconds, thousandths of a millisecond.

Measure more than once. The first run is often slower, and other programs also use the processor.

### Finding slow frames
An average hides hiccups, so also keep the worst value. This class measures the work of each frame, without the `wait`, and counts the frames that exceed a limit:

```NVGT
#pragma console
class frame_meter {
	uint frames = 0;
	uint slow_frames = 0;
	double total_ms = 0;
	double worst_ms = 0;
	double limit_ms;
	private uint64 started = 0;

	frame_meter(double limit_ms = 10) {
		this.limit_ms = limit_ms;
	}
	void begin() {
		started = microticks();
	}
	void end() {
		double ms = (microticks() - started) / 1000.0;
		frames++;
		total_ms += ms;
		if (ms > worst_ms) worst_ms = ms;
		if (ms > limit_ms) slow_frames++;
	}
	string report() {
		if (frames == 0) return "Nothing was measured.";
		return frames + " frames, average " + round(total_ms / frames, 2) + " ms, worst " + round(worst_ms, 2) + " ms, " + slow_frames + " over " + limit_ms + " ms.";
	}
}

void do_work(int amount) {
	int sum = 0;
	for (int i = 0; i < amount; i++) sum += i;
}

void main() {
	frame_meter meter;
	for (int frame = 1; frame <= 200; frame++) {
		meter.begin();
		do_work(1000);
		if (frame % 50 == 0) do_work(500000); // Every now and then, something expensive happens.
		meter.end();
		wait(5);
	}
	println(meter.report());
}
```

On the laptop mentioned above it printed "200 frames, average 0.83 ms, worst 47.88 ms, 4 over 10 ms." The average looks perfect, and yet the player would notice 4 hiccups.

To use the class in a game, call `begin` at the start of the main loop and `end` right before `wait`, and let a key speak or copy the report. Then play. If the slow frames always come at the same moment, for example when a door opens, you already know where to look.

## The profiler
The profiler tells you which function the time is spent in. Switch it on, let the game run for a while, and look at the result:

```NVGT
#pragma console

int distance_checks = 0;

void check_distances() {
	for (int i = 0; i < 20000; i++) distance_checks++;
}

void move_enemies() {
	for (int i = 0; i < 2000; i++) distance_checks++;
	check_distances();
}

void main() {
	start_profiling();
	for (int frame = 0; frame < 100; frame++) {
		move_enemies();
		wait(5);
	}
	string profile = generate_profile();
	stop_profiling();
	println(profile);
}
```

The text begins with the number of functions that were called and the total time, here 3 functions and 1033 milliseconds. Then comes a line for each function, with the slowest first:
* `void main(): 504ms (48.790%)`
* `void check_distances(): 476ms (46.079%)`
* `void move_enemies(): 51ms (4.937%)`

To read it correctly, you need to know the following:
* The time of a function doesn't include the script functions that it calls. move_enemies calls check_distances, but the time of check_distances only appears in its own line.
* The time of engine functions is added to the script function that called them. This is why main is at the top here: it called `wait(5)` 100 times. This is no problem, since waiting is what a game should do most of the time.
* A function at the top is either slow itself or called very often. The profiler doesn't tell which. If you don't know, count the calls with a variable.
* Times are whole milliseconds. A function with 0ms was called, but isn't worth optimizing.
* The profiler slows your script down. A loop that took 273 ms without it took 1018 ms with it. Compare the functions with each other, and use a timer for real times.

`reset_profiler()` clears the results so far. Call it when loading is finished to see only the game itself, or start the profiler just before the part that interests you. In a game with a window you will want to save the text, for example with `file_put_contents("profile.txt", generate_profile());`.

## The main loop

### Always call wait
Each loop that runs for longer than a moment must call `wait`, usually with 5. Without it, the loop runs as fast as it can and keeps a processor core busy all the time, which drains the battery. More importantly, `wait` is where a game with a window receives its key presses and other messages from the system. Without it, the window stops responding.

A larger number saves more energy, but makes the game react later. In menus and pause screens, 10 or 20 is still fine.

### Move by time, not by frames
The length of a frame isn't constant: it is the time for the work, plus 5 milliseconds, plus whatever the system adds. If you move something by a fixed amount per frame, it moves more slowly on a slower computer, or whenever much is going on. Measure how much time has passed instead:

```NVGT
void main() {
	show_window("Time based movement");
	float x = 0;
	const float speed = 4; // Steps per second.
	timer frame_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		float seconds = frame_timer.elapsed / 1000.0f;
		frame_timer.restart();
		if (seconds > 0.1f) seconds = 0.1f; // After a long pause, don't jump through walls.
		if (key_down(KEY_RIGHT)) x += speed * seconds;
		if (key_down(KEY_LEFT)) x -= speed * seconds;
		if (key_pressed(KEY_C)) screen_reader_speak("Position " + round(x, 1));
	}
}
```

If a character makes one step every 300 milliseconds, a timer for the steps is enough: check whether `elapsed` has reached 300, move, and restart it.

### Not everything has to happen in every frame
The player's movement and the position of the sounds should be updated in each frame. An enemy's decision where to go next can be made 5 times per second without anyone noticing. Give each enemy its own timer:

```NVGT
class enemy {
	timer thinking;
	int decisions = 0;

	void update() {
		if (thinking.elapsed < 200) return;
		thinking.restart();
		decisions++; // Expensive decisions, such as finding a path, belong here.
	}
}
```

If you create all enemies at once, start their timers with different values, for example `thinking.force(random(0, 200));` in the constructor. Otherwise they all think in the same frame.

## Loading sounds
Loading a sound is one of the most expensive things that an audio game does. The file must be read, perhaps decrypted, and decoded. NVGT decodes it in the background, but opening the file happens during the call, and the sound isn't ready until enough of it has been decoded. For a wave file of 30 seconds, it took around 200 milliseconds until `load_complete` was true.

NVGT has a remedy: as long as a sound with a file is loaded, a further sound object that loads the same file uses the same decoded data. The second `load` of the same 30 second file took less than a tenth of a millisecond. The two objects are still independent and can have different positions, volumes and pitches. When the last one is closed or destroyed, the data is removed from memory, and the next `load` starts from the beginning.

The file must have the same name and come from the same pack or from the disk in both cases, and both sounds must belong to the same audio engine, which is the case unless you create your own.

So the trick is to load the sounds that you will need when the level starts and to keep them:

```NVGT
#include "sound_pool.nvgt"

sound@[] preloaded;

bool preload(string filename) {
	sound s;
	if (!s.load(filename)) return false;
	preloaded.insert_last(s);
	return true;
}

void main() {
	string[] needed = {"step1.ogg", "step2.ogg", "door.ogg", "robot.ogg"};
	for (uint i = 0; i < needed.length(); i++) {
		if (!preload(needed[i])) alert("Missing sound", needed[i]);
	}
	show_window("Preloading");
	sound_pool pool;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) pool.play_stationary("step" + random(1, 2) + ".ogg", false);
	}
	preloaded.resize(0); // The level is over, so the memory can be released.
}
```

This helps the `sound_pool` in particular, because it loads the file each time you play something. You don't need to change any other code: the pool finds the data that is already there.

Preloading costs memory. Decoded sound is much larger than an ogg file: a minute in stereo at 48000 hertz takes about 23 megabytes if each sample is stored as a 32 bit number, and half of that with 16 bits. Preload short sounds and what is used often, not an hour of music.

### Streams
`sound.stream` reads and decodes the file while it plays, so a long file needs little memory. NVGT never decides this by itself: `load` always decodes the whole file, however long it is. Use `stream` for music, long ambiences and speech, of which only a few play at the same time. Each stream has to do its own reading and decoding for as long as it plays, and streams of the same file don't share anything. Use `load` for effects.

## Sounds that nobody hears
Each playing sound costs time, also if it is far away. In a large map with hundreds of sound sources, only play those near the player. The `sound_pool` does this for you if you set `max_distance`:

```NVGT
#include "sound_pool.nvgt"

void main() {
	sound_pool pool;
	pool.max_distance = 40;
	int waterfall = pool.play_2d("waterfall.ogg", 0, 0, 100, 0, true); // It is 100 away, so it isn't loaded yet.
	alert("Waterfall", "The slot is " + waterfall);
}
```

A looping sound that is further away than this is closed, and loaded again when the player comes back, so preload it. A sound that doesn't loop isn't played at all if it starts outside of the distance, in which case the function returns -2. The value 0, which is the default, means no limit.

## Arrays
When an array is full, adding an element makes NVGT allocate new memory with room for half as many elements again, and copy everything over. Since this happens less and less often, adding elements at the end is cheap, no matter how many there are. If you know how many elements will come, you can still save these copies by reserving the memory first. The array remains empty:

```NVGT
#pragma console

void main() {
	const int count = 100000;
	timer t;

	int[] list;
	for (int i = 0; i < count; i++) list.insert_last(i);
	println("Without reserve: " + t.elapsed + " ms");

	int[] reserved_list;
	t.restart();
	reserved_list.reserve(count);
	for (int i = 0; i < count; i++) reserved_list.insert_last(i);
	println("With reserve: " + t.elapsed + " ms");
}
```

Both ways take only a few milliseconds, so in most programs the difference doesn't matter. It is different with `resize`, which makes exactly the room that was asked for. Don't add elements one by one with `list.resize(list.length() + 1)`. Removing elements keeps the memory, so an array that has once been large needs no new memory when it is filled again.

Inserting or removing at the beginning or in the middle moves all elements behind that position. Where the order isn't important, a fast way to remove an element is to copy the last one into its place and to remove the last one:

```NVGT
void remove_fast(int[]@ list, uint index) {
	list[index] = list[-1];
	list.remove_last();
}
```

## Searching
`array.find` compares one element after the other. A dictionary goes to the right entry almost directly, no matter how many there are:

```NVGT
#pragma console

void main() {
	string[] names;
	dictionary positions;
	for (int i = 0; i < 1000; i++) {
		names.insert_last("item" + i);
		positions["item" + i] = i;
	}

	timer t;
	int found = 0;
	for (int i = 0; i < 100; i++) {
		if (names.find("item999") > -1) found++;
	}
	println("Array: " + t.elapsed + " ms for " + found + " searches");

	t.restart();
	found = 0;
	for (int i = 0; i < 100; i++) {
		if (positions.exists("item999")) found++;
	}
	println("Dictionary: " + t.elapsed + " ms for " + found + " searches");
}
```

Here the array took 244 milliseconds for 100 searches, the dictionary less than one. Use a dictionary when you look things up by name, for example items or rooms.

When you only need to tell a few kinds of things apart, use an enum instead of a string. One million comparisons took about 155 milliseconds with strings and 80 with an enum, nearly all of which was the loop itself. That is a real difference in a function that runs thousands of times per frame, and none in a menu. An enum has a second advantage: a typing mistake in its name is reported by the compiler.

## Only check what is nearby
The most effective optimization is usually to do less. Suppose there are 2000 creatures on a map and you want to know which ones hear an explosion. Checking all of them is simple, but if each creature also looks for its neighbors, this makes 4 million checks.

The remedy is to divide the map into cells and to keep a list of the creatures in each cell. Then only the cells around a position have to be checked:

```NVGT
#pragma console

class creature {
	float x, y;
	creature() {
		x = random(0, 999);
		y = random(0, 999);
	}
}

const int cell_size = 50;
const int cells_per_side = 20; // 20 cells of 50 make up the 1000 by 1000 map.

creature@[] creatures;
creature@[][] cells(cells_per_side * cells_per_side);

int cell_of(float position) {
	return clamp(int(position) / cell_size, 0, cells_per_side - 1);
}

bool is_near(creature@ c, float x, float y, float range) {
	float dx = c.x - x;
	float dy = c.y - y;
	return dx * dx + dy * dy <= range * range; // Comparing the squares saves a square root.
}

int count_all(float x, float y, float range) {
	int found = 0;
	for (uint i = 0; i < creatures.length(); i++) {
		if (is_near(creatures[i], x, y, range)) found++;
	}
	return found;
}

int count_in_cells(float x, float y, float range) {
	int found = 0;
	for (int row = cell_of(y - range); row <= cell_of(y + range); row++) {
		for (int column = cell_of(x - range); column <= cell_of(x + range); column++) {
			creature@[]@ cell = cells[row * cells_per_side + column];
			for (uint i = 0; i < cell.length(); i++) {
				if (is_near(cell[i], x, y, range)) found++;
			}
		}
	}
	return found;
}

void main() {
	for (int i = 0; i < 2000; i++) {
		creature c;
		creatures.insert_last(c);
		cells[cell_of(c.y) * cells_per_side + cell_of(c.x)].insert_last(c);
	}
	timer t;
	int found = 0;
	for (int i = 0; i < 200; i++) found += count_all(500, 500, 40);
	println("Checking every creature: " + t.elapsed + " ms, found " + found);
	t.restart();
	found = 0;
	for (int i = 0; i < 200; i++) found += count_in_cells(500, 500, 40);
	println("Checking only the cells nearby: " + t.elapsed + " ms, found " + found);
}
```

It took 254 milliseconds to check every creature 200 times, and 3 milliseconds with the cells. Both ways find the same creatures.

When a creature moves, compare its old cell with the new one, and if they differ, remove it from the one list and add it to the other. As a rule of thumb, cells should be about as large as the distance over which you usually search.

Before you build something like this, look at the simple means. Do the cheap check first, such as whether the enemy is alive, and leave a loop with `break` or `return` as soon as the result is known.

## Long work
Some work can't be made fast: reading a large map, or creating a dungeon. The player shouldn't believe that the game has crashed. Do a part of it in each frame and report the progress in between:

```NVGT
#pragma console

class loader {
	string[] waiting;
	uint total = 0;

	void add(string filename) {
		waiting.insert_last(filename);
		total++;
	}
	bool get_done() property {
		return waiting.is_empty();
	}
	int get_percent() property {
		return total == 0 ? 100 : (total - waiting.length()) * 100 / total;
	}
	// Works for about the given number of milliseconds, then returns.
	void work(int milliseconds) {
		timer t;
		while (!done and t.elapsed < milliseconds) {
			string filename = waiting[-1];
			waiting.remove_last();
			process(filename);
		}
	}
	void process(string filename) {
		wait(3); // Stands for the real work, such as reading a map.
	}
}

void main() {
	loader l;
	for (int i = 1; i <= 100; i++) l.add("map" + i + ".txt");
	int announced = 0;
	while (!l.done) {
		l.work(10);
		wait(5); // Here your game would also check keys and update its sounds.
		if (l.percent >= announced + 25) {
			announced = l.percent / 25 * 25;
			println(announced + " percent");
		}
	}
}
```

The same idea works for coroutines, which can pause in the middle of a function, and for threads, which run at the same time as the rest of the game. Both are explained in the Concurrency Tutorial. Data from the internet should always be fetched in this way, since a server may take many seconds to answer.

Files are fast if you write them in one piece. Writing 100000 short lines with one call of `file.write` each took about 900 milliseconds. Putting them together in a string first and writing it once took 130.

## Garbage collection
Most objects are destroyed as soon as nothing refers to them any more, and you don't need to do anything. Only objects that refer to each other in a circle are left for the garbage collector, for example a player with a handle to a weapon that has a handle to its player. While your game has a window, `wait` does a small part of this work each time.

If your game creates many such objects, they can pile up faster than they are collected. Call `garbage_collect()` where a pause doesn't matter, such as after a level or before the main menu. It does all of the work at once: for 200000 objects in circles it took 432 milliseconds, so don't call it during the game. It is even better to avoid circles by using `weakref`. See Memory Management Information for both.

## Exercise
This program writes a log in which the newest line comes first. It becomes slower with each line. Why, and what would you change?

```NVGT
#pragma console

string[] log_lines;

void add_line(string text) {
	log_lines.insert_at(0, text);
}

void main() {
	timer t;
	for (int i = 0; i < 100000; i++) add_line("Event " + i);
	println(t.elapsed + " ms");
	println("Newest: " + log_lines[0]);
}
```

### Solution
Each new line is inserted at the beginning, so all lines that are already there must be moved. It is better to add new lines at the end and to read the array backwards, from the last element to the first:

```NVGT
#pragma console

string[] log_lines;

void add_line(string text) {
	log_lines.insert_last(text);
}

void main() {
	timer t;
	for (int i = 0; i < 100000; i++) add_line("Event " + i);
	println(t.elapsed + " ms");
	println("Newest: " + log_lines[-1]);
}
```

## Checklist
1. Measure first, with a timer around the work of a frame, and with the profiler to find the function.
2. Is `wait` called in every loop that lasts longer than a moment?
3. Are the sounds that a level needs loaded before it begins, and kept?
4. Are only long sounds streamed, and only a few of them at once?
5. Is `max_distance` of the sound pool set?
6. Does anything run in each frame that could run a few times per second?
7. Is every object compared with every other one?
8. Are large arrays searched often, or filled from the beginning?
9. Are files and internet requests kept out of the main loop?
10. Measure again. If a change didn't help, undo it, because simple code is easier to maintain.

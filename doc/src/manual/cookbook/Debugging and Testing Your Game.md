# Debugging and Testing Your Game

Every game has mistakes in it while it is being written. What makes the difference is how long it takes to find them, and whether you or your players find them first. This page shows how to do both parts of the work: looking for a mistake methodically, and arranging a game so that the computer can test much of it for you, without a window and without a sound.

You should know functions, classes and arrays before you start. If you have a message from NVGT and only want to know what it means, look it up in Error Messages Explained.

Most programs on this page begin with `#pragma console`. They print their results in a terminal, where you can read them again, search them and copy them. Run them with `nvgt` followed by the name of the file.

## Finding a mistake

### Make it happen again
You can't correct what you can't observe, so the first task is to find the shortest series of steps that always leads to the problem. "The game crashes sometimes" is not something to work with. "The game crashes when I pick up a second key while the inventory is open" nearly tells you where to look.

If the problem depends on chance, remove the chance. A random generator that is created with a seed gives the same numbers every time, as explained below in the part about simulation. If it depends on where the player is, add a key to the game that takes you there. If it only occurs on level 7, make the game start there while you work on it. A mistake that takes five seconds to reach will be found much sooner than one that takes five minutes.

### Read the message first
When a script stops with an exception, NVGT says what happened, in which function, in which file and on which line, followed by the call stack: the list of functions that had called each other to get there. Read this before changing anything. The line in the message is where the program noticed the problem. The reason may be further down in the list, in the function that passed on a wrong value.

### Ask one question at a time
Without a message, compare what you believe with what really happens. Suppose that a door doesn't open. Several things must be true for it to open: the key press arrives, the player is beside the door, the player has the key, and the sound of the door can be played. One of these is false. Check them one after the other, starting in the middle: if the player does have the key at that point, everything before it was fine, and you have halved the search with one question.

Change one thing at a time, and undo a change that didn't help. After five changes at once, you don't know which one mattered, and you may have added a new mistake.

When something worked yesterday, look at what you have changed since. A version control program such as git shows it to you. Without one, at least keep a dated copy of your scripts whenever the game works.

### Reduce it
If you still don't see it, copy the suspicious part into a new small script, and remove from it all that isn't needed for the problem. Either you find the mistake on the way, or you end up with twenty lines that you can show to somebody else. This is also the best thing to send when you ask for help or think that you have found a mistake in NVGT itself.

## Looking inside a running game

### Printing values
The quickest tool is a line that prints something. In a console script or a game that you started from a terminal, use `println`:

```nvgt
#pragma console
int damage_after_armor(int damage, int armor) {
	int result = damage - armor / 100 * damage;
	println("damage " + damage + ", armor " + armor + ", result " + result);
	return result;
}
void main() {
	damage_after_armor(40, 50);
}
```

The armor should halve the damage, but the program prints "damage 40, armor 50, result 40". The values that come in are right and the result is wrong, so the mistake is in this one calculation: 50 divided by 100 is 0 for integers. `damage * armor / 100` gives 20.

Always print a name with the value, as here. A list of bare numbers means nothing ten minutes later.

### A key that tells you everything
In an audio game, printing isn't always practical, because you are in the window of the game and not in the terminal. Add a key that speaks the state of the game:

```nvgt
#include "speech.nvgt"

int x = 10, y = 4, health = 80;

void debug_keys() {
	if (SCRIPT_COMPILED) return; // Only while running from source.
	if (key_pressed(KEY_F9)) speak("Position " + x + ", " + y + ". Health " + health + ".");
	if (key_pressed(KEY_F10)) health = 1;
}

void main() {
	show_window("Debug keys");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		debug_keys();
	}
}
```

F10 shows another use: put the game into a state that would be tedious to reach by playing. `SCRIPT_COMPILED` is false when the script runs from source, so your players never get these keys.

### A log
Some problems only occur after a while, or depend on the order in which things happen. For these, let the game write a diary:

```nvgt
#pragma console

string log_filename = "debug.log";
timer log_clock;

void log(const string&in text) {
	file_put_contents(log_filename, log_clock.elapsed + ": " + text + "\r\n", true);
}

void main() {
	file_delete(log_filename); // A new log for each session.
	log("Level 1 loaded");
	wait(20);
	log("Player hit by goblin, health 80");
	print(file_get_contents(log_filename));
}
```

Each line begins with the milliseconds since the game started. The last argument of `file_put_contents` means that the text is added to the end of the file. As the file is closed after each line, nothing is lost if the game crashes right afterwards, and the last line tells you how far it came.

Log what happens, such as a level that was loaded, a weapon that was fired or a connection that was lost. Don't log in every round of the main loop: the file would grow by hundreds of lines a second, writing it would slow the game down, and you would never find the interesting line.

The includes logger.nvgt and log_kit.nvgt offer ready-made logs with dates and headers. Note that logger.nvgt shows a message box if it can't write the file.

### Assertions
An assertion is a sentence about your game that must be true: the health is never negative, an enemy in the list is never null, a map has at least one exit. Write it into the code:

```nvgt
#pragma console
class bag {
	int coins = 5;
	void pay(int price) {
		assert(price >= 0, "the price is " + price);
		assert(price <= coins, "price " + price + ", but only " + coins + " coins");
		coins -= price;
	}
}
void main() {
	bag b;
	b.pay(3);
	println("Coins: " + b.coins);
	try {
		b.pay(3);
	} catch {
		println(get_exception_info());
	}
}
```

It prints "Coins: 2" and then "Assertion violation: price 3, but only 2 coins". Without the assertion, the player would have a debt of one coin, and you would perhaps notice an hour later in a shop on another level. The assertion stops the game at the moment of the mistake, with a call stack that shows who tried to pay.

Use assertions for your own mistakes, not for what players or the world can do. A missing file, a name that is too long or a lost connection are normal events that need an ordinary `if` and a friendly message. Assertions work in compiled games too, so a false one ends the game for the player.

### The debugger
The debugger stops a script wherever you want, shows all variables and executes the code step by step, without adding lines to it. Start it with `nvgt -d mygame.nvgt`. Debugging Scripts explains all of its commands with an example. It also describes how to use the debugger from Visual Studio Code and other editors.

It is the best choice when you don't know which values to print, or when you want to follow how a complicated function takes its decisions. For something that happens rarely, put the breakpoint into a condition of the script: `if (health < 0) debug_break();`. This does nothing when the script isn't being debugged.

It is less suitable for things that depend on time, because timers and sounds go on while the script is stopped. Use a log for these.

### When the game is slow rather than wrong
Don't guess which part is slow. The profiler measures how much time is spent in each function:

```nvgt
#pragma console
int find_nearest(int[]@ positions, int me) {
	int nearest = -1, best = 1000000;
	for (uint i = 0; i < positions.length(); i++) {
		int distance = abs(positions[i] - me);
		if (distance < best) {
			best = distance;
			nearest = i;
		}
	}
	return nearest;
}
void update_enemies() {
	int[] positions(2000);
	for (uint i = 0; i < positions.length(); i++) positions[i] = random(0, 10000);
	for (int i = 0; i < 50; i++) find_nearest(positions, i);
}
void main() {
	start_profiling();
	for (int frame = 0; frame < 10; frame++) update_enemies();
	string report = generate_profile();
	stop_profiling();
	println(report);
}
```

The function at the top of the report took the most time. The Performance Optimization Guide explains how to read the numbers and what to do next.

## Writing a game that can be tested
A computer can't tell whether a sound is frightening. It can very well tell whether a sword costs the right amount of gold, whether a saved game contains everything that it should, and whether a monster can walk through a wall. It can check all of this in a second, each time you change something. The condition is that these rules can run on their own.

This function is hard to test. It mixes a rule with a key, a clock, chance and a sound:

```
void update() {
	if (key_pressed(KEY_SPACE) and reload_timer.elapsed > 800) {
		reload_timer.restart();
		if (random(1, 100) <= 70) {
			enemy_health -= 10;
			sound_play("hit.ogg");
		}
	}
}
```

To test the reload time, somebody would have to press the space bar. Four habits solve this:

* Put the rules in classes that don't read keys, don't play sounds and don't speak. They return what happened, and another part of the game turns it into sound.
* Give them the time as an argument, rather than letting them read a timer. A test can then make an hour pass in no time.
* Give them a random generator, so that a test can use one with a fixed seed.
* Put them in a file of their own, which both the game and the tests include.

Here is the same rule, in a file called weapon.nvgt:

```nvgt
// weapon.nvgt: the rules of weapons, without keys, sounds or speech.
enum shot_result { SHOT_NOT_READY, SHOT_EMPTY, SHOT_MISS, SHOT_HIT }

class weapon {
	int ammo = 6;
	int accuracy = 70; // Chance to hit, from 0 to 100.
	int reload_time = 800; // Milliseconds between two shots.
	int waiting = 0; // Milliseconds until the next shot is possible.

	void update(int ms) {
		waiting -= ms;
		if (waiting < 0) waiting = 0;
	}

	shot_result fire(random_pcg@ rng) {
		if (waiting > 0) return SHOT_NOT_READY;
		if (ammo == 0) return SHOT_EMPTY;
		ammo--;
		waiting = reload_time;
		return rng.range(1, 100) <= accuracy ? SHOT_HIT : SHOT_MISS;
	}
}
```

The main loop of the game calls `update` with the milliseconds since the last round, calls `fire` when the space bar is pressed, and plays one of four sounds depending on the result. That part is so simple that it hardly needs a test.

## Automated tests
A test is a function that uses a piece of your game and asserts that the result is right. This is a complete test program, which you save as tests.nvgt beside weapon.nvgt:

```
#pragma console
#include "weapon.nvgt"

funcdef void test_function();
int passed = 0, failed = 0;

void run_test(const string&in name, test_function@ test) {
	try {
		test();
		passed++;
	} catch {
		failed++;
		println("FAILED " + name + ": " + get_exception_info() + ", line " + get_exception_line());
	}
}

void test_firing_uses_ammo() {
	weapon w;
	random_pcg rng(1);
	w.fire(rng);
	assert(w.ammo == 5, "ammo is " + w.ammo);
}

void test_reload_time() {
	weapon w;
	random_pcg rng(1);
	w.fire(rng);
	w.update(799);
	assert(w.fire(rng) == SHOT_NOT_READY, "fired too early");
	assert(w.ammo == 5, "a refused shot must not use ammo");
	w.update(1);
	assert(w.fire(rng) != SHOT_NOT_READY, "should be ready after 800 ms");
}

void test_empty_weapon() {
	weapon w;
	w.ammo = 0;
	random_pcg rng(1);
	assert(w.fire(rng) == SHOT_EMPTY);
	assert(w.ammo == 0, "ammo is " + w.ammo);
}

void test_accuracy_limits() {
	random_pcg rng(1);
	for (int i = 0; i < 1000; i++) {
		weapon never, always;
		never.accuracy = 0;
		always.accuracy = 100;
		assert(never.fire(rng) == SHOT_MISS);
		assert(always.fire(rng) == SHOT_HIT);
	}
}

int main() {
	run_test("firing uses ammo", test_firing_uses_ammo);
	run_test("reload time", test_reload_time);
	run_test("empty weapon", test_empty_weapon);
	run_test("accuracy limits", test_accuracy_limits);
	println(passed + " passed, " + failed + " failed");
	return failed == 0 ? 0 : 1;
}
```

Run it with `nvgt tests.nvgt`. It prints "4 passed, 0 failed". Now change `waiting > 0` to `waiting > 1` in weapon.nvgt, as if you had made a typing error, and run it again. It prints "FAILED reload time: Assertion violation: fired too early", with the line of the assertion, and you know what is broken before you have even started the game.

How it works:

* `run_test` receives a function through a handle of the type `test_function`. A false assertion throws an exception, which the `try` block catches, so one test that fails doesn't prevent the others from running.
* Each test creates its own objects. Tests that share global variables depend on their order, and then one mistake makes ten tests fail.
* `main` returns 1 if something failed. This becomes the exit code of the program, which a build script can check before it compiles a release.

What is worth testing:

* The limits: 0, 1, the last one, one too many. Most mistakes are there. Compare the 799 and the 1 above with a test that simply waits for 1000 milliseconds, which wouldn't have found the typing error.
* What must not happen: a refused shot uses no ammunition, a full bag accepts nothing.
* Saving and loading: save, load into a new object, and compare the two.
* Every mistake that you have corrected. Write the test first, see it fail, then correct the mistake. It can't come back unnoticed after that.

You don't need a test for everything. Begin with the rules that would annoy your players the most if they broke, which are usually saved games, prices and progress.

## Simulation: let the computer play
Tests check situations that you have thought of. A simulation finds those that you haven't. If the rules of your game can run without a window, a simple player made of a few lines of code can play thousands of rounds in a few seconds.

```nvgt
#pragma console

class fighter {
	int health, strength, armor;
	fighter(int health, int strength, int armor) {
		this.health = health;
		this.strength = strength;
		this.armor = armor;
	}
	void attack(fighter@ target, random_pcg@ rng) {
		int damage = rng.range(1, strength) - target.armor;
		if (damage < 0) damage = 0;
		target.health -= damage;
	}
}

// Returns the number of rounds. It is positive if the player won and negative if the monster did.
int fight(uint seed) {
	random_pcg rng(seed);
	fighter player(50, 12, 2), monster(40, 14, 3);
	for (int round = 1; round <= 1000; round++) {
		player.attack(monster, rng);
		if (monster.health <= 0) return round;
		monster.attack(player, rng);
		if (player.health <= 0) return -round;
	}
	throw("the fight with seed " + seed + " never ends");
	return 0;
}

void main() {
	const int fights = 5000;
	int wins = 0, rounds = 0, longest = 0;
	uint longest_seed = 0;
	for (int seed = 1; seed <= fights; seed++) {
		int result = fight(seed);
		if (result > 0) wins++;
		int length = abs(result);
		rounds += length;
		if (length > longest) {
			longest = length;
			longest_seed = seed;
		}
	}
	println("The player wins " + round(wins * 100.0 / fights, 1) + " percent of the fights.");
	println("A fight lasts " + round(double(rounds) / fights, 1) + " rounds on average.");
	println("The longest one has " + longest + " rounds, with seed " + longest_seed + ".");
}
```

It needs less than a second and prints that the player wins 37.7 percent of the fights, that a fight lasts 9 rounds on average, and that the longest one has 17 rounds, with seed 2044.

Such a program answers questions that would take days of playing: is the monster too strong, does one more point of armor matter, can a fight last so long that it becomes boring? Change a number and run it again. Try an armor of 14 for the player and 12 for the monster: nobody can hurt anybody any more, and the exception reports a fight that never ends. A player would have reported a frozen game.

The seed is the important detail. It decides all the random numbers of a fight, so `fight(17)` is the same fight each time. When one of 5000 fights goes wrong, you know its number and can replay just that one, with a log or in the debugger. `random()` can't do this, as it is seeded differently each time the program starts.

The same idea works for a whole game. Let the simulated player choose random actions, call the update functions of your classes with 5 milliseconds at a time, and check after each step what must always be true: nobody is outside of the map, the score never goes down, no list grows without limit. A player that presses random keys isn't clever, but it does what no careful person would do, and this is exactly where the mistakes are.

## What only a person can test
Listen to the game yourself for all that concerns sound: whether two sounds can be told apart, whether speech comes too often, whether the direction of an enemy is clear. Then let others play, and watch or listen without helping them. Where they hesitate, something is unclear, even if it is correct.

Before a release, test the compiled program as well, since some things only go wrong there. Copy it to an empty folder, or better to another computer, so that it can't use files of your project that you forgot to include. Compiling Your Project for Distribution has a list of what to check.

## Reports from players
A player usually writes "it crashed". If an exception isn't caught, NVGT shows a message that can be copied, but few people send it. A game that writes the details into a file gives you much more:

```nvgt
string game_version = "1.2";
string[] recent_events;

// Remembers the last 20 things that happened.
void remember(const string&in text) {
	recent_events.insert_last(text);
	if (recent_events.length() > 20) recent_events.remove_at(0);
}

string crash_report() {
	string text = "Version " + game_version + ", NVGT " + NVGT_VERSION + "\r\n";
	text += "System: " + PLATFORM_DISPLAY_NAME + " " + PLATFORM_VERSION + ", " + PLATFORM_ARCHITECTURE + "\r\n";
	text += "Error: " + get_exception_info() + "\r\n";
	text += "In: " + get_exception_function() + ", line " + get_exception_line() + "\r\n";
	text += last_exception_call_stack + "\r\n";
	text += "Recent events:\r\n" + join(recent_events, "\r\n") + "\r\n";
	return text;
}

void game() {
	remember("Level 3 loaded");
	remember("Picked up the lamp");
	int[] doors;
	doors[0] = 1; // The mistake.
}

void main() {
	try {
		game();
	} catch {
		string report = crash_report();
		string filename = DIRECTORY_PREFERENCES("", "My Game") + "crash.txt";
		bool saved = file_put_contents(filename, report);
		alert("My Game has to close", "Sorry, something went wrong." + (saved ? " Please send me the file " + filename : ""));
		exit(1);
	}
}
```

All that belongs to the game is called from `game`, so any exception that nobody else catches arrives in `main`. The report is made at once, inside the `catch` block, because these functions describe the last exception, and a new one would replace it. The list of recent events often explains more than the error itself: you see what the player did just before.

Keep the following in mind:

* In a game compiled in release mode, the report contains the names of the functions, but no file and the line 0. Give your testers a version compiled with `-C`, which keeps both.
* Exceptions in other threads don't come to `main`. Put a `try` block in the function of the thread too.
* Write the file to a directory where the game is allowed to write. The directory of the game often isn't.
* Don't send a report over the internet without asking the player. Names of directories often contain the name of a person.
* Raise the version number at each release, or you will search for mistakes that you have already corrected.

When a player reports a problem without a file, ask four things: which version, what they did just before, what they expected, and what happened instead. The third question matters, because sometimes the game is right and its explanation is missing.

## A short checklist
1. Can you make the problem happen again, and in how few steps?
2. What exactly does the message say, and which function comes next in the call stack?
3. What do you believe to be true at this point, and have you checked it with a print, a log or the debugger?
4. Did a test fail before your correction, and does it pass now?
5. Do all other tests still pass?

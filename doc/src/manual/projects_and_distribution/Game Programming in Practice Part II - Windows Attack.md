# Game Programming in Practice Part II: Windows Attack

> Adapted for NVGT from Part II of the classic BGT *Game Programming in Practice* tutorial series, updated for NVGT's `show_window`, `sound_pool.nvgt`, and cross-platform audio engine.

## 1. Introduction

Welcome to the second installment of *Game Programming in Practice*, a series of tutorials in which you learn about core NVGT concepts by seeing how they are used. As you follow these tutorials you create actual games while the syntax, structure, and techniques of NVGT programming become second nature to you.

Let us take this opportunity to remind you that errors are an integral part of programming. They happen to the best of us, and rather than seeing them as frustrating stumbling blocks, you will do much better considering them as opportunities to test and improve your debugging and logical skills.

Finally, remember to take frequent breaks. Stepping back from a problem for a while and returning to it refreshed often makes all the difference.

With these formalities stored safely in the back of your mind, let us get going!

## 2. The Name of the Game

In this tutorial you will create a game called **Windows Attack**. If you have ever had trouble with computer viruses in the past, you will be delighted to know that this game finally lets you take sweet revenge.

Here is the basic idea:

> You are an antivirus program which must target and destroy approaching computer viruses before they reach and infiltrate the system!

Let us flesh out this basic idea until it becomes a real game.

Computer viruses fall toward your system from above, making noise as they approach. Your job is to target a virus with the left and right arrow keys until its sound is centered in your stereo field, then hit the space bar to trigger your deadly digital destruction device of doom. If you shoot in time, you score points. However, if a virus makes it all the way down, it damages your system. Your system can only take so much damage before it crashes with the dreaded Blue Screen of Death, ending the game.

## 3. Sound Design

### Exercise

Based on the game's description in section 2, come up with a list of required sounds.

**Solution:**

* A start sound (`start.wav`)
* The sound a virus makes while falling (`virus_fall.wav`)
* The sound a virus makes when landing (`virus_land.wav`)
* The sound a virus makes when it is destroyed (`virus_hit.wav`)
* The sound of your deadly digital destruction device of doom (`gun.wav`)
* An end sound (`game_over.wav`)

You can record, synthesize, or download any collection of sounds you like (NVGT supports `.wav`, `.ogg`, `.mp3`, and `.flac`). Create a new, empty folder for this project, place your sound files inside it using the filenames above, and create a new source file named `windows_attack.nvgt`.

## 4. Game State

Every game has a **game state**—all the information required to represent and continue the game at any given moment. For chess, the game state consists of the positions of every piece on the board and whose turn it is. For Uno, it consists of each player's hand, the draw and discard piles, scores, and whose turn it is.

### Exercise

From the description of Windows Attack in section 2, identify the game state.

**Solution:**

* The player's horizontal position on the board
* All viruses currently on the board, along with the height of each virus
* The player's current score
* The player's remaining number of lives

Let us translate this into NVGT code:

```nvgt
// Game state
int player_position; // Current horizontal position of player
virus@[] board; // Locations without viruses contain null
int lives; // Game over if this falls to zero during play
int score; // Current score
```

Pause briefly to inspect the line:

```nvgt
virus@[] board; // Locations without viruses contain null
```

Reading the type `virus@[]` from right to left makes it crystal clear: the brackets `[]` mean it is an array, the `@` sign means it holds **handles** (references to objects rather than inline values, so empty slots can hold `null`), and `virus` is the class those handles refer to. We will define the `virus` class in section 8.

It is a great habit to write a dedicated `initialize()` function that resets the entire game state so that every new game begins in a clean, predictable state:

```nvgt
const int board_size = 21;
const int initial_lives = 3;

void initialize() {
	player_position = (board_size - 1) / 2; // Center of board
	board.resize(board_size);
	for (int i = 0; i < board_size; i++) {
		@board[i] = null;
	}
	lives = initial_lives;
	score = 0;
}
```

Even though handle elements default to `null` on first creation, explicitly clearing every slot guarantees that if you later add a "play again" loop, no leftover viruses from the previous round remain on the board. Similarly, defining named constants (`board_size`, `initial_lives`) lets you tune gameplay parameters in one place rather than hunting through magic numbers scattered across your code.

## 5. The Sound Pool

In Part I (*Memory Train*), you managed every `sound` object manually because there were only six fixed sounds. In an action game where many viruses can fall, land, and explode at arbitrary coordinates simultaneously, tracking individual `sound` objects manually quickly becomes tedious.

NVGT bundles the **`sound_pool`** helper class (`#include "sound_pool.nvgt"`), which manages a reusable pool of `sound` objects and automatically positions them in 1D, 2D, or 3D relative to the listener (the player).

> **Note:** For new 3D audio projects you can also use NVGT's native miniaudio spatialization (`sound::set_position`, `sound_set_listener_position`, and HRTF via `sound::set_hrtf`), covered in the **Audio and 3D Spatialization Tutorial**. `sound_pool` remains bundled in NVGT and works great for quick 2D/3D positional prototyping and BGT-style games.

### Exercise

Consult the **Legacy Sound Manager (`sound_pool.nvgt`)** entry in the Bundled Includes API reference to familiarize yourself with `play_stationary`, `play_2d`, `update_listener_2d`, `update_sound_2d`, `destroy_sound`, and `destroy_all`.

When you ask `sound_pool` to play a sound (for example via `play_2d`), it returns an integer called a **sound slot**. Think of a sound slot like a ticket number: whenever you want to update that sound's position or stop and destroy it later, you hand that same slot number back to the sound pool.

## 6. The Game Loop

With the game state initialized, we need a **game loop** (often called a driver loop) that runs until `lives` drops to `0`. On every iteration it polls player input, advances all viruses five times per second (`200 ms`), spawns a new virus every three seconds (`3000 ms`), and calls `wait(5)` to pump OS events and avoid pegging the CPU:

```nvgt
sound_pool pool;

void game_loop() {
	timer virus_act_timer;
	timer virus_spawn_timer;
	while (lives > 0) { // Loop until the game is over
		player_act(); // Check player movement, shooting, or quit
		if (virus_act_timer.elapsed >= 200) { // Viruses move 5 times a second
			viruses_act();
			virus_act_timer.restart();
		}
		if (virus_spawn_timer.elapsed >= 3000) { // New virus every 3 seconds
			virus_spawn();
			virus_spawn_timer.restart();
		}
		wait(5); // Pump events and be nice to other apps
	}
}
```

## 7. Auxiliary Functions

Our game loop calls four helper functions: `player_act()`, `shoot()`, `viruses_act()`, and `virus_spawn()`.

First, `player_act()` lets the player step left or right along the board, fire with Space, or abort with Escape, and then updates the `sound_pool` listener position to match `player_position`:

```nvgt
void player_act() {
	if (key_pressed(KEY_LEFT) and player_position > 0) {
		player_position--;
	} else if (key_pressed(KEY_RIGHT) and player_position < (board_size - 1)) {
		player_position++;
	}
	if (key_pressed(KEY_SPACE)) { // Shoot
		shoot();
	}
	if (key_pressed(KEY_ESCAPE)) { // Exit game
		lives = 0; // End the game loop
	}
	pool.update_listener_2d(player_position, 0);
}

void shoot() {
	if (@board[player_position] is null) { // Missed
		pool.play_stationary("gun.wav", false); // Centered, not looping
	} else { // Hit
		board[player_position].die(); // Tell the virus it has been destroyed
		score++; // Player gets a point
		@board[player_position] = null; // Clear this column
	}
}
```

Next, `viruses_act()` loops over every column on the board and calls `act()` on each active virus:

```nvgt
void viruses_act() {
	for (int i = 0; i < board_size; i++) {
		if (@board[i] !is null) {
			board[i].act();
		}
	}
}
```

Finally, `virus_spawn()` picks a random column and spawns a new `virus` there if the column is currently unoccupied:

```nvgt
void virus_spawn() {
	int location = random(0, board_size - 1);
	if (@board[location] is null) { // Only spawn in a vacant column
		virus newbie(location);
		@board[location] = @newbie;
	}
}
```

## 8. The `virus` Class

Each virus knows its column (`location`), its current altitude above ground (`height`), and the sound pool slot of its looping falling sound (`falling_sound`).

* Its **constructor** initializes `location`, sets `height = 20`, and starts looping `virus_fall.wav` at `(location, height)`.
* `act()` lowers `height` by `1`. If `height <= 0`, the virus has hit the system: it destroys the falling loop, plays `virus_land.wav` at `(location, 0)`, decrements `lives`, and clears its slot on `board`. Otherwise, it updates the falling sound's 2D coordinates.
* `die()` destroys the falling loop and plays `virus_hit.wav` at the virus's current position.

```nvgt
class virus {
	int height; // Height above ground; when this reaches 0 the virus lands
	int falling_sound; // Sound pool slot for the falling sound loop
	int location; // Column of this virus on the board

	virus(int location) {
		this.location = location;
		height = 20;
		falling_sound = pool.play_2d("virus_fall.wav", player_position, 0, location, height, true);
	}

	void act() {
		height--;
		if (height <= 0) { // Virus has landed
			pool.destroy_sound(falling_sound);
			pool.play_2d("virus_land.wav", player_position, 0, location, 0, false);
			lives--;
			@board[location] = null;
		} else {
			pool.update_sound_2d(falling_sound, location, height);
		}
	}

	void die() {
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_hit.wav", player_position, 0, location, height, false);
	}
}
```

## 9. The `main` Function and Complete Script

All that remains is the `main` function and `#include "sound_pool.nvgt"` at the top of `windows_attack.nvgt`. Here is the complete, ready-to-run NVGT script:

```nvgt
#include "sound_pool.nvgt"

// Constants
const int board_size = 21;
const int initial_lives = 3;

// Game state
int player_position; // Current horizontal position of player
virus@[] board; // Locations without viruses contain null
int lives; // Game over if this falls to zero during play
int score; // Current score
sound_pool pool;

class virus {
	int height;
	int falling_sound;
	int location;

	virus(int location) {
		this.location = location;
		height = 20;
		falling_sound = pool.play_2d("virus_fall.wav", player_position, 0, location, height, true);
	}

	void act() {
		height--;
		if (height <= 0) {
			pool.destroy_sound(falling_sound);
			pool.play_2d("virus_land.wav", player_position, 0, location, 0, false);
			lives--;
			@board[location] = null;
		} else {
			pool.update_sound_2d(falling_sound, location, height);
		}
	}

	void die() {
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_hit.wav", player_position, 0, location, height, false);
	}
}

void initialize() {
	player_position = (board_size - 1) / 2; // Center of board
	board.resize(board_size);
	for (int i = 0; i < board_size; i++) {
		@board[i] = null;
	}
	lives = initial_lives;
	score = 0;
}

void game_loop() {
	timer virus_act_timer;
	timer virus_spawn_timer;
	while (lives > 0) {
		player_act();
		if (virus_act_timer.elapsed >= 200) {
			viruses_act();
			virus_act_timer.restart();
		}
		if (virus_spawn_timer.elapsed >= 3000) {
			virus_spawn();
			virus_spawn_timer.restart();
		}
		wait(5);
	}
}

void player_act() {
	if (key_pressed(KEY_LEFT) and player_position > 0) {
		player_position--;
	} else if (key_pressed(KEY_RIGHT) and player_position < (board_size - 1)) {
		player_position++;
	}
	if (key_pressed(KEY_SPACE)) {
		shoot();
	}
	if (key_pressed(KEY_ESCAPE)) {
		lives = 0;
	}
	pool.update_listener_2d(player_position, 0);
}

void shoot() {
	if (@board[player_position] is null) {
		pool.play_stationary("gun.wav", false);
	} else {
		board[player_position].die();
		score++;
		@board[player_position] = null;
	}
}

void viruses_act() {
	for (int i = 0; i < board_size; i++) {
		if (@board[i] !is null) {
			board[i].act();
		}
	}
}

void virus_spawn() {
	int location = random(0, board_size - 1);
	if (@board[location] is null) {
		virus newbie(location);
		@board[location] = @newbie;
	}
}

void main() {
	show_window("Windows Attack");
	sound start_sound;
	start_sound.load("start.wav");
	tts_voice voice;
	voice.speak("Welcome to Windows Attack!");
	start_sound.play_wait();
	initialize();
	game_loop();
	pool.destroy_all();
	sound game_over_sound;
	game_over_sound.load("game_over.wav");
	game_over_sound.play_wait();
	voice.speak_wait("Game over! Your score was " + score + ".");
}
```

## 10. Exercises

1. **Assemble and play:** Save `windows_attack.nvgt` alongside the six sound files and run `nvgt windows_attack.nvgt`.
2. **Play again:** Instead of exiting immediately after game over, ask the player (using `question()` or a `menu` from `menu.nvgt`) whether they want to play another round, and loop back to `initialize()` if they say yes.
3. **Difficulty levels:** Add multiple difficulty levels that tune virus fall speed, spawn interval, and initial lives.
4. **Superviruses:** Spawn a supervirus once per minute. A supervirus requires three shots to destroy (add an `int hp` member to `virus`, or create a subclass!), and destroying one awards the player an extra life.

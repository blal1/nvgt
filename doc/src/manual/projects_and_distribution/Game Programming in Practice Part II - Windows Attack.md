# Game Programming in Practice Part II: Windows Attack

This is the second of three tutorials in which you build a complete game. It assumes that you know what Part I explains: functions, variables, arrays, objects, timers and key presses. New topics are games in which several things happen at once, classes of your own, and sounds with a position.

## 1. Introduction

In Memory Train, only one thing happened at a time. Either the computer was playing or the player was. An action game doesn't wait for anyone. In this tutorial you will learn a way to organize such a game that you can use for nearly all of them.

You will also run into errors. That is normal, and not a sign that you are doing something wrong. Read the message, look at the line it names, and also at the line before it, since a missing semicolon is often noticed only on the next line. If that doesn't help, take a break. Many bugs are found on the way to the kitchen.

## 2. The Name of the Game

The game is called **Windows Attack**, and this is the idea:

> You are an antivirus program, and you have to shoot down viruses before they reach the system.

Let us work out the rules:

* Viruses appear high above the system, at a random place from left to right, and fall. While they fall they make a noise.
* The player moves left and right with the arrow keys. When a virus is exactly above the player, it is heard in the center.
* The space bar shoots straight up. A virus above the player is destroyed, no matter how high it is, and the player gets a point.
* A virus that reaches the ground damages the system. After the third one, the game is over.
* A new virus appears every three seconds, whether or not the others are gone.

The last rule is what makes the game interesting. A virus takes four seconds to fall, so there can be two of them at the same time, and the player has to decide which one to go for first.

## 3. Sound Design

### Exercise

List the sounds the game needs.

**Solution:**

* The start of the game: `start.wav`
* A falling virus: `virus_fall.wav`. It is repeated for as long as the virus falls, so it should be short, and it should be easy to locate.
* A virus reaching the ground: `virus_land.wav`
* A virus being destroyed: `virus_hit.wav`
* A shot: `gun.wav`
* The end of the game: `game_over.wav`

Create a new folder for the game. If you have no sounds, save this script there as `make_sounds.nvgt` and run it once. It writes a placeholder for each of them:

```NVGT
// Writes the placeholder sounds for Windows Attack into the current folder.
// Each sound slides from one pitch to another: bend is in semitones, down if negative.
void sweep(string filename, double frequency, int bend, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.freq_bend_ms(frequency, bend, length, 0, length);
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	sweep("start.wav", 220, 24, 900, 4, -8);
	sweep("virus_fall.wav", 700, -5, 250, 2, -14); // Loops while a virus falls.
	sweep("virus_land.wav", 160, -24, 800, 1, -6);
	sweep("virus_hit.wav", 900, 19, 300, 2, -8);
	sweep("gun.wav", 1200, -30, 180, 1, -10);
	sweep("game_over.wav", 440, -24, 1800, 4, -6);
	alert("Done", "The sounds are ready.");
}
```

## 4. Game State

The **game state** is everything you would have to write down to stop a game now and continue it tomorrow. In chess, it is the position of every piece and whose turn it is. Finding the game state is a good first step for any game, because it tells you which variables you need.

### Exercise

What is the game state of Windows Attack?

**Solution:**

* The position of the player
* The position and height of every virus
* The number of lives left
* The score

As code:

```NVGT
// Game state
int player_position; // Column of the player
virus@[] board; // One slot per column, null where there is no virus
int lives; // The game is over when this reaches zero
int score;
```

We divide the space above the system into columns and use an array with one element per column. The type `virus@[]` is easiest to read from right to left: an array of handles to objects of the class `virus`, which we will write in section 8. A handle can also refer to nothing at all, which is written as `null`. That is how we mark an empty column.

An array like this allows only one virus in each column. That is a decision about the rules as well: two viruses in the same column could not be told apart by ear.

The values that control how the game plays go to the top of the script as constants. If the game turns out to be too hard, you will know where to look, and a name such as `fall_time` says more than the number 200 somewhere in the middle of a function.

```NVGT
// Settings
const int board_size = 21;
const int initial_lives = 3;
const int start_height = 20;
const int fall_time = 200; // Milliseconds between two steps of a virus.
const int spawn_time = 3000; // Milliseconds between two new viruses.
```

One function puts everything into its starting position:

```NVGT
void initialize() {
	player_position = (board_size - 1) / 2; // Center of the board
	board.resize(board_size);
	for (int i = 0; i < board_size; i++) {
		@board[i] = null;
	}
	lives = initial_lives;
	score = 0;
	pool.hrtf = false; // Simple panning, see section 5
	pool.pan_step = 2;
	pool.volume_step = 0.5;
}
```

There is a reason not to rely on the variables being fresh when the script starts. As soon as you let the player start a second round, there will be old viruses and an old score to get rid of.

The last three lines concern the sound pool, which is the subject of the next section.

## 5. The Sound Pool

Memory Train had six sounds, each with its own `sound` object. Here we don't know in advance how many sounds will be playing. Several viruses can fall while another one explodes, and all of these sounds have a position that changes when the player moves.

The include `sound_pool.nvgt` contains a class that takes care of this. You tell a `sound_pool` where the listener is and where a sound is, and it creates the sound object, works out the direction and volume, and cleans up when the sound is over.

### Exercise

Look up the class `sound_pool` in the reference, in the section on the Legacy Sound Manager. Read about the methods `play_stationary`, `play_2d`, `update_listener_2d`, `update_sound_2d`, `destroy_sound` and `destroy_all`.

This script is a small test of the most important ones. It places a virus somewhere in front of you. Move with the left and right arrow keys until you think it is in the center, and press space to find out whether you were right:

```NVGT
#include "sound_pool.nvgt"

const int board_size = 21;

void main() {
	show_window("Aim test");
	sound_pool pool;
	pool.hrtf = false;
	pool.pan_step = 2;
	pool.volume_step = 0.5;
	int player_position = 10;
	int target = random(0, board_size - 1);
	int slot = pool.play_2d("virus_fall.wav", player_position, 0, target, 5, true);
	if (slot < 0) {
		alert("Aim test", "The sound could not be played. Is virus_fall.wav in this folder?");
		return;
	}
	while (!key_pressed(KEY_SPACE)) {
		wait(5);
		if (key_pressed(KEY_LEFT) and player_position > 0) {
			player_position--;
		}
		if (key_pressed(KEY_RIGHT) and player_position < board_size - 1) {
			player_position++;
		}
		pool.update_listener_2d(player_position, 0);
	}
	pool.destroy_all();
	alert("Aim test", player_position == target ? "A hit!" : "You missed by " + abs(target - player_position) + ".");
}
```

`play_2d` takes the file name, the position of the listener (x, y), the position of the sound (x, y), and whether to loop the sound. In our game, x is the column and y is the height.

It returns a number, called a **slot**. It is like a ticket from a cloakroom: hand it back to the pool to say which sound you mean. The slot is negative if the sound could not be played.

When the player moves, one call to `update_listener_2d` corrects all sounds in the pool.

Three properties control how positions are turned into sound. By default, a sound pool uses HRTF, which imitates how our ears hear direction and works well for games in which sounds surround the player. In this game the only question is whether something is to the left, to the right or in the center, and that is easier to judge with plain stereo panning. So we set `hrtf` to false. `pan_step` controls how strongly a sound moves to the side, and `volume_step` how quickly it gets quieter with distance. The defaults are 1. We raise the first, so that a difference of one column can be heard, and lower the second, so that a new virus is audible from the top.

> **BGT note:** `pan_step` and `volume_step` have the same names as in BGT, but the values mean something different. Find new ones by ear when you port a game.

## 6. The Game Loop

How can several things happen at once if a script carries out one instruction after another? By doing a tiny bit of everything, over and over again, so quickly that nobody notices. The function that does this is called the **game loop**:

```NVGT
void game_loop() {
	timer virus_act_timer;
	timer virus_spawn_timer;
	while (lives > 0) {
		wait(5);
		player_act();
		if (lives <= 0) {
			break; // The player pressed escape
		}
		if (virus_act_timer.elapsed >= fall_time) {
			virus_act_timer.restart();
			viruses_act();
		}
		if (virus_spawn_timer.elapsed >= spawn_time) {
			virus_spawn_timer.restart();
			virus_spawn();
		}
	}
}
```

Each time around, the loop looks at the keyboard. Then it checks two timers. If a fifth of a second has passed, all viruses move. If three seconds have passed, a new one appears. Usually none of this is due, and the loop goes around again after a very short wait.

Note what is missing: nothing in here waits for a sound to finish or for a key to be pressed. If one function took a second to do its work, all of the viruses would hang in the air for a second. So the most important rule for an action game is that everything called from the game loop must return quickly.

Escape sets the number of lives to zero, as we will see in a moment. The `break` makes sure that no virus moves after that.

## 7. Auxiliary Functions

First, the player:

```NVGT
void player_act() {
	if (key_pressed(KEY_LEFT) and player_position > 0) {
		player_position--;
	}
	if (key_pressed(KEY_RIGHT) and player_position < board_size - 1) {
		player_position++;
	}
	pool.update_listener_2d(player_position, 0);
	if (key_pressed(KEY_SPACE)) {
		shoot();
	}
	if (key_pressed(KEY_ESCAPE)) {
		lives = 0; // Ends the game loop
	}
}

void shoot() {
	pool.play_stationary("gun.wav", false); // Centered, not looping
	if (@board[player_position] != null) {
		board[player_position].die();
		@board[player_position] = null;
		score++;
	}
}
```

The conditions `player_position > 0` and `player_position < board_size - 1` keep the player on the board. They also protect us from an error: `board[-1]` doesn't exist, and trying to use it would stop the script.

The listener is updated before the shot is dealt with, so the sound of a hit is played from where the player is now.

Every shot makes the sound of the gun, and a hit adds the sound of the exploding virus. This way the player always gets an answer to pressing the space bar, and can tell a hit from a miss. After a hit, the column is set to `null`. Nothing refers to the virus any more, and NVGT removes the object.

Next, the viruses. This function moves each of them one step:

```NVGT
void viruses_act() {
	for (int i = 0; i < board_size; i++) {
		if (@board[i] == null or board[i].act()) {
			continue; // Nothing here, or still falling
		}
		@board[i] = null;
		if (lives > 0) { // Two viruses can land at the same moment
			lives--;
		}
		voice.speak_interrupt(lives + (lives == 1 ? " life left." : " lives left."));
	}
}
```

The method `act` returns false when the virus has landed. In that case the virus is removed and the player loses a life. Saying how many are left is important: a sighted player would see it on the screen, but ours can only know what they are told.

`continue` skips the rest of the loop's body and goes on with the next column. The condition in front of it relies on the fact that `or` doesn't look at its right side if the left side is already true. Without that, `board[i].act()` would be called for an empty column, and using a null handle is an error that stops the script.

Finally, the function that adds a new virus:

```NVGT
void virus_spawn() {
	int location = random(0, board_size - 1);
	if (@board[location] == null) {
		@board[location] = virus(location);
	}
}
```

If there is already a virus in the chosen column, we simply don't add one, and the player gets a short break.

`virus(location)` creates a new object. The `@` on the left says that we want to change which object the slot refers to. Without it, NVGT would try to copy the new virus into the one already there, and there isn't one.

## 8. The `virus` Class

So far you have only used classes made by others. Now you will write one. A class describes what all objects of a kind have in common: which data they hold, and what they can do.

```NVGT
class virus {
	int height; // Height above ground. The virus lands when this reaches zero
	int location; // Column of the virus on the board
	int falling_sound; // Sound pool slot of the looping sound

	virus(int location) {
		this.location = location;
		height = start_height;
		falling_sound = pool.play_2d("virus_fall.wav", player_position, 0, location, height, true);
	}

	// Moves one step down. Returns false once the virus has landed
	bool act() {
		height--;
		if (height > 0) {
			pool.update_sound_2d(falling_sound, location, height);
			return true;
		}
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_land.wav", player_position, 0, location, 0, false);
		return false;
	}

	void die() {
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_hit.wav", player_position, 0, location, height, false);
	}
}
```

Every virus has its own `height`, `location` and `falling_sound`. These are the class's properties. The functions inside the class are its methods, and when one of them says `height`, it means the height of the virus it was called for.

The method with the same name as the class is the **constructor**. It runs when an object is created, and prepares it. Its argument has the same name as the property `location`, so we write `this.location` to say that we mean the property.

`act` lets the virus fall by one step. If it is still in the air, its sound is moved to the new position. Otherwise the falling sound is replaced with that of the landing.

Looping sounds deserve special care. The sound pool cleans up a normal sound when it has finished, but a looping sound never finishes. If you forget to destroy one, it goes on playing after its virus is gone. That is why both `act` and `die` call `destroy_sound`.

Compare the class with `viruses_act`. The virus knows how to fall and what it sounds like. It knows nothing about lives or the score. If each part of a program only deals with its own business, you can change one of them without breaking the others.

## 9. The `main` Function and Complete Script

The main function plays the start sound, prepares the game, runs the loop, and announces the score. Here it is as part of the complete script. Save it as `windows_attack.nvgt` in the folder with the sounds:

```NVGT
#include "sound_pool.nvgt"

// Settings
const int board_size = 21;
const int initial_lives = 3;
const int start_height = 20;
const int fall_time = 200; // Milliseconds between two steps of a virus.
const int spawn_time = 3000; // Milliseconds between two new viruses.

// Game state
int player_position; // Column of the player
virus@[] board; // One slot per column, null where there is no virus
int lives; // The game is over when this reaches zero
int score;

sound_pool pool;
tts_voice voice;

class virus {
	int height; // Height above ground. The virus lands when this reaches zero
	int location; // Column of the virus on the board
	int falling_sound; // Sound pool slot of the looping sound

	virus(int location) {
		this.location = location;
		height = start_height;
		falling_sound = pool.play_2d("virus_fall.wav", player_position, 0, location, height, true);
	}

	// Moves one step down. Returns false once the virus has landed
	bool act() {
		height--;
		if (height > 0) {
			pool.update_sound_2d(falling_sound, location, height);
			return true;
		}
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_land.wav", player_position, 0, location, 0, false);
		return false;
	}

	void die() {
		pool.destroy_sound(falling_sound);
		pool.play_2d("virus_hit.wav", player_position, 0, location, height, false);
	}
}

void initialize() {
	player_position = (board_size - 1) / 2; // Center of the board
	board.resize(board_size);
	for (int i = 0; i < board_size; i++) {
		@board[i] = null;
	}
	lives = initial_lives;
	score = 0;
	pool.hrtf = false; // Simple panning, see section 5
	pool.pan_step = 2;
	pool.volume_step = 0.5;
}

void game_loop() {
	timer virus_act_timer;
	timer virus_spawn_timer;
	while (lives > 0) {
		wait(5);
		player_act();
		if (lives <= 0) {
			break; // The player pressed escape
		}
		if (virus_act_timer.elapsed >= fall_time) {
			virus_act_timer.restart();
			viruses_act();
		}
		if (virus_spawn_timer.elapsed >= spawn_time) {
			virus_spawn_timer.restart();
			virus_spawn();
		}
	}
}

void player_act() {
	if (key_pressed(KEY_LEFT) and player_position > 0) {
		player_position--;
	}
	if (key_pressed(KEY_RIGHT) and player_position < board_size - 1) {
		player_position++;
	}
	pool.update_listener_2d(player_position, 0);
	if (key_pressed(KEY_SPACE)) {
		shoot();
	}
	if (key_pressed(KEY_ESCAPE)) {
		lives = 0; // Ends the game loop
	}
}

void shoot() {
	pool.play_stationary("gun.wav", false); // Centered, not looping
	if (@board[player_position] != null) {
		board[player_position].die();
		@board[player_position] = null;
		score++;
	}
}

void viruses_act() {
	for (int i = 0; i < board_size; i++) {
		if (@board[i] == null or board[i].act()) {
			continue; // Nothing here, or still falling
		}
		@board[i] = null;
		if (lives > 0) { // Two viruses can land at the same moment
			lives--;
		}
		voice.speak_interrupt(lives + (lives == 1 ? " life left." : " lives left."));
	}
}

void virus_spawn() {
	int location = random(0, board_size - 1);
	if (@board[location] == null) {
		@board[location] = virus(location);
	}
}

void main() {
	show_window("Windows Attack");
	sound start_sound;
	start_sound.load("start.wav");
	voice.speak("Welcome to Windows Attack! Left and right arrows to aim, space to shoot.");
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

`pool.destroy_all()` silences the viruses that are still in the air when the game ends.

The instructions are spoken while the start sound plays, using `speak` rather than `speak_wait`. In the game itself, `speak_interrupt` is used for the lives, because only the latest number matters.

## 10. Exercises

1. **Play again:** After the game is over, ask whether the player wants another round. All the pieces are there. You only need a loop in `main`.
2. **Getting harder:** Let viruses fall faster as the score goes up. `fall_time` can't be a constant any more, and `initialize` will have to reset it.
3. **Difficulty levels:** Use a menu, as in Part I, to choose between settings for speed, the time between viruses, and lives.
4. **Limited ammunition:** At the moment nothing stops the player from pressing space all the time while moving across the board. Make a miss cost something. How will the player find out how many shots are left?
5. **Superviruses:** Once a minute, let a virus appear that needs three hits. Destroying it earns an extra life. It should sound different from the start, and each hit should be heard. Give the class a property for the number of hits left, and let `die` report whether the virus is really gone.
6. **Pause:** Add a key that pauses the game. Think about the timers: if the game is paused for ten seconds, what do they say when it continues? The `timer` class has the methods `pause` and `resume`.

In Part III, The Amulet of Quang, you will build the parts of an adventure game.

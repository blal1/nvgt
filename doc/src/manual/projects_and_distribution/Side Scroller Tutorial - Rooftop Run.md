# Side Scroller Tutorial: Rooftop Run

In a side scroller, the player runs along a line from left to right, jumps over gaps and lands on platforms. This tutorial builds one from the ground up. You should know the language and have written a small game before, such as Windows Attack from the Game Programming in Practice series.

The folder `extra/samples` of the NVGT source repository contains a larger version of the game, as `platformer.nvgt`. It has five levels, needs no sound files, and section 9 explains what is different in it. You can play it before you read on.

## 1. The Game

The player runs across the roofs of a city. Between the roofs there are gaps, and some roofs are higher than others. Robots patrol up and down. Touching one costs a life, but jumping on top of one destroys it. Coins are waiting along the way, and a melody marks the goal at the far right.

The keys:

* Left and right arrows: run
* Space or up arrow: jump
* S: score, lives and position
* Escape: quit

### What does the player need to hear?

A sighted player sees the gap coming and judges its width at a glance. We have to find a sound for everything that a decision depends on:

* **Where is the next gap?** Wind blows in each gap, so it can be heard from a distance. In addition, a warning sounds shortly before the player reaches an edge. That is the moment to jump.
* **How high am I?** Footsteps, jumps and landings have a higher pitch the higher the roof is.
* **Am I on the ground?** Jumping and landing have different sounds, and there are no footsteps in the air.
* **Where are robots and coins, and which way are robots going?** Each makes a looping sound at its position.
* **Which way is the goal?** It has a sound, too.

It helps to write such a list before you start to code. If something kills the player without having been audible first, the game is unfair.

### Sounds

Create a folder for the game. This script writes a placeholder for each of the sounds. Save it as `make_sounds.nvgt` and run it once:

```NVGT
// Writes the placeholder sounds for Rooftop Run into the current folder.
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
	write("step.wav", {140}, 50, 4, -8);
	write("edge.wav", {1000, 1000}, 30, 2, -14);
	write("jump.wav", {300, 400, 550}, 40, 4, -8);
	write("land.wav", {120, 80}, 50, 4, -4);
	write("fall.wav", {700, 600, 500, 400, 300, 200, 100}, 90, 3, -8);
	write("wind.wav", {190, 205, 215, 200, 185}, 200, 1, -20); // Looped.
	write("coin.wav", {1319, 1568, 0, 0, 0}, 100, 3, -14); // Looped.
	write("pickup.wav", {1047, 1319, 1568}, 60, 3, -8);
	write("robot.wav", {150, 0, 180, 0}, 80, 2, -14); // Looped.
	write("stomp.wav", {500, 250, 120}, 60, 1, -6);
	write("hurt.wav", {200, 150, 100}, 90, 2, -8);
	write("goal.wav", {523, 659, 784, 0, 0, 0}, 140, 4, -8); // Looped.
	alert("Done", "The sounds are ready.");
}
```

## 2. Jumping

A jump looks like this: the player shoots up quickly, gets slower, seems to stand still for a moment, and falls faster and faster. All of that follows from one rule: **gravity changes the speed, and the speed changes the height.**

So we need two variables. `vertical_speed` says how fast the player is moving upward, or downward if it is negative. A jump sets it to 12 units per second. From then on, gravity takes away 25 units per second in every second.

This small program does nothing else. Press space to jump:

```NVGT
const float step_time = 0.01; // The world moves in steps of a hundredth of a second.
const float jump_speed = 12; // Upward speed at the start of a jump.
const float gravity = 25; // How much upward speed is lost per second.

void main() {
	show_window("Jump test");
	float height = 0;
	float vertical_speed = 0;
	bool in_the_air = false;
	timer clock;
	float time_to_simulate = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE) and !in_the_air) {
			in_the_air = true;
			vertical_speed = jump_speed;
			sound_play("jump.wav");
		}
		time_to_simulate += clock.elapsed / 1000.0;
		clock.restart();
		while (time_to_simulate >= step_time) {
			time_to_simulate -= step_time;
			if (in_the_air) {
				vertical_speed -= gravity * step_time;
				height += vertical_speed * step_time;
				if (height <= 0) {
					height = 0;
					in_the_air = false;
					sound_play("land.wav");
				}
			}
		}
	}
}
```

### Why small steps of time?

The computer runs through the main loop at irregular intervals. If the movement were calculated once for each time around, with whatever time has passed, a jump would come out slightly different on each computer, and on a slow one the player might fall right through a roof.

Instead, we move the world in steps of exactly a hundredth of a second. `time_to_simulate` is an account. The time that has really passed is paid in, and each step costs 0.01. If a lot of time has passed, several steps are carried out. If little has passed, there may be none. Every jump is now the same on every computer.

### How far can the player jump?

You need to know this before you design a level. With these numbers:

* The highest point is 12 * 12 / (2 * 25), which is about 2.9 units.
* The player is in the air for 2 * 12 / 25, which is 0.96 seconds.
* At a running speed of 6 units per second, that is a distance of almost 5.8 units.
* Landing on a roof that is 2 units higher shortens the flight to about 0.75 seconds, or 4.5 units.

Our gaps are 3 or 4 units wide. The difference is how early the player may jump: 1.5 units before the edge or more. This is why the edge warning comes 1.5 units before the edge. Whoever jumps right after hearing it will make it.

## 3. The Roofs

A roof has a left end, a right end and a height:

```NVGT
class platform {
	float left, right, height;

	platform(float left, float right, float height) {
		this.left = left;
		this.right = right;
		this.height = height;
	}
}
```

When may the player land on one? Three things have to be true: they are moving down, they are between the left and the right end, and in this step they pass the height of the roof from above to below. The function `fly` moves the player in the air and checks this:

```NVGT
void fly() {
	float old_y = player_y;
	vertical_speed -= gravity * step_time;
	player_y += vertical_speed * step_time;
	if (vertical_speed > 0) {
		return; // On the way up, nothing is in the way.
	}
	for (uint i = 0; i < platforms.length(); i++) {
		platform@ p = platforms[i];
		if (player_x >= p.left and player_x <= p.right and old_y >= p.height and player_y <= p.height) {
			player_y = p.height;
			vertical_speed = 0;
			@ground = p;
			@last_ground = p;
			walked = 0;
			play_player_sound("land.wav");
			return;
		}
	}
	if (player_y < -8) {
		sound_play("fall.wav");
		lose_life("You fell.");
	}
}
```

`old_y` is the height before the step. Comparing the heights before and after is safer than asking whether the player is close to the roof, because nobody can slip through between two steps.

Since we return early while the player is going up, roofs can be jumped through from below. In a game that is played by ear this is a kindness: bumping your head on something you can't hear isn't fun.

The variable `ground` is a handle to the roof the player is standing on. While they are in the air, it is null. So one variable tells us both whether there is ground and which one it is.

## 4. Running

```NVGT
void move_player() {
	int direction = 0;
	if (key_down(KEY_RIGHT)) {
		direction = 1;
	} else if (key_down(KEY_LEFT)) {
		direction = -1;
	}
	float distance = direction * run_speed * step_time;
	player_x = clamp(player_x + distance, 0.0, 130.0);

	if (@ground != null) {
		run_on_ground(direction, distance);
	} else {
		fly();
	}
}

void run_on_ground(int direction, float distance) {
	if (player_x < ground.left or player_x > ground.right) {
		@ground = null; // Ran over the edge.
		vertical_speed = 0;
		return;
	}
	walked += abs(distance);
	if (walked >= stride) {
		walked = 0;
		play_player_sound("step.wav");
	}
	// Warn once when the player runs toward an edge.
	float remaining = direction > 0 ? ground.right - player_x : player_x - ground.left;
	if (direction == 0 or remaining > edge_warning) {
		edge_announced = false;
	} else if (!edge_announced) {
		edge_announced = true;
		sound_play("edge.wav");
	}
}
```

The function has two parts, because on the ground different things matter than in the air. On the ground, there are footsteps and edges. If the player runs past the end of the roof, `ground` becomes null, and in the next step they begin to fall.

`edge_announced` makes sure that the warning is played only once. It is reset when the player stands still or moves away from the edge. Look at the variable `remaining`: only the edge in front of the player counts.

A footstep is due every 1.5 units. `play_player_sound` plays it with a pitch that depends on the height:

```NVGT
void play_player_sound(string filename) {
	sound@ s = sound_play(filename);
	if (@s != null) {
		s.pitch = 100 + player_y * 10;
	}
}
```

`sound_play` returns a handle to the sound it has started, or null if the file couldn't be loaded. A pitch of 100 is normal.

## 5. Things That Make Noise

Wind, coins, robots and the goal have a position and a looping sound in common:

```NVGT
class thing {
	float x, y;
	sound noise;
	bool gone = false;

	thing(float x, float y, string filename) {
		this.x = x;
		this.y = y;
		load_or_quit(noise, filename);
		place();
		noise.play_looped();
	}

	// Moves the sound to where the thing is. The height goes into z.
	void place() {
		noise.set_position_3d(x, 0, y);
	}

	bool touches_player() {
		return abs(x - player_x) < 0.8 and abs(y - player_y) < 1;
	}
}
```

The x coordinate of the game becomes the x coordinate of the sound, from left to right. The height becomes its z coordinate, because in NVGT's sound system z points up. The y coordinate, which is forward, is always 0.

`main` calls `set_sound_global_hrtf(false)`. On a line, all that matters is left, right and distance, and plain stereo expresses these more clearly than HRTF.

A robot is a thing that moves, so it inherits from `thing` and adds what is new:

```NVGT
class robot : thing {
	float left, right; // It walks back and forth between these.
	float speed = 2;

	robot(float left, float right, float height) {
		super(right, height, "robot.wav");
		this.left = left;
		this.right = right;
	}

	void move() {
		x += speed * step_time;
		if (x <= left) {
			speed = abs(speed);
		} else if (x >= right) {
			speed = -abs(speed);
		}
		place();
	}
}
```

At either end of its beat, it turns around. We set the sign of the speed according to the end it has reached, rather than simply reversing it. If it were reversed twice in a row, the robot would get stuck.

## 6. Collisions

```NVGT
void move_robots() {
	for (int i = int(robots.length()) - 1; i >= 0; i--) {
		robots[i].move();
		if (!robots[i].touches_player()) {
			continue;
		}
		if (@ground == null and vertical_speed < 0 and player_y > robots[i].y) {
			robots.remove_at(i); // The player came down on top of it.
			score += 25;
			sound_play("stomp.wav");
			vertical_speed = jump_speed / 2; // Bounce off.
		} else {
			sound_play("hurt.wav");
			lose_life("A robot got you.");
			return;
		}
	}
}
```

When the player touches a robot, the question is who wins. If the player is in the air, on the way down, and higher than the robot, they have landed on it. The robot is destroyed, and the player bounces off with half the speed of a jump. That sounds and feels better than just falling on. In all other cases, the player loses a life.

After losing a life, the player starts again on the roof where they last stood. Sending them back to the beginning would make them play the part they already know again and again. `start_on` puts them near the left end, so don't let a robot patrol there.

## 7. The Level

```NVGT
void create_level() {
	platforms.resize(0);
	winds.resize(0);
	coins.resize(0);
	robots.resize(0);

	add_platform(0, 20, 0); // A safe place to get used to the controls.
	add_coin(8, 0);
	add_coin(14, 2); // Can only be reached with a jump.

	add_platform(23, 45, 0);
	add_robot(32, 42, 0);
	add_coin(28, 0);

	add_platform(48, 62, 2); // Higher than the one before.
	add_coin(55, 2);

	add_platform(66, 90, 0);
	add_robot(72, 78, 0);
	add_robot(80, 88, 0);
	add_coin(79, 0);

	add_platform(93, 100, 2);
	add_platform(103, 112, 4);
	add_coin(106, 4);

	add_platform(116, 130, 0);
	add_robot(120, 125, 0);
	@goal = thing(129, 0, "goal.wav");
}
```

The level is a list of roofs, from left to right. `add_platform` compares each with the one before and puts wind into the gap, so it is impossible to forget.

Notice the order in which things appear. The first roof has nothing dangerous on it, and a coin which can only be reached by jumping. The first gap is narrow. The first robot has a lot of space around it. Only then are the elements combined: a higher roof, two robots in a row, two climbs one after the other. Each new element is introduced on its own, where a mistake doesn't matter much. This is a good rule for any level in any game.

## 8. The Complete Program

Save this as `rooftop_run.nvgt` in the folder with the sounds:

```NVGT
#include "speech.nvgt"

// Settings. Distances are in units, times in seconds.
const float step_time = 0.01; // The world moves in steps of a hundredth of a second.
const float run_speed = 6;
const float jump_speed = 12; // Upward speed at the start of a jump.
const float gravity = 25; // How much upward speed is lost per second.
const float edge_warning = 1.5; // Distance to an edge at which the warning is played.
const float stride = 1.5; // Distance between two footsteps.
const int initial_lives = 5;

// A roof. The player can stand on it, and jump up through it from below.
class platform {
	float left, right, height;

	platform(float left, float right, float height) {
		this.left = left;
		this.right = right;
		this.height = height;
	}
}

// Something that is heard in the world.
class thing {
	float x, y;
	sound noise;
	bool gone = false;

	thing(float x, float y, string filename) {
		this.x = x;
		this.y = y;
		load_or_quit(noise, filename);
		place();
		noise.play_looped();
	}

	// Moves the sound to where the thing is. The height goes into z.
	void place() {
		noise.set_position_3d(x, 0, y);
	}

	bool touches_player() {
		return abs(x - player_x) < 0.8 and abs(y - player_y) < 1;
	}
}

class robot : thing {
	float left, right; // It walks back and forth between these.
	float speed = 2;

	robot(float left, float right, float height) {
		super(right, height, "robot.wav");
		this.left = left;
		this.right = right;
	}

	void move() {
		x += speed * step_time;
		if (x <= left) {
			speed = abs(speed);
		} else if (x >= right) {
			speed = -abs(speed);
		}
		place();
	}
}

// The world.
platform@[] platforms;
thing@[] winds; // One for every gap.
thing@[] coins;
robot@[] robots;
thing@ goal;

// The player.
float player_x, player_y;
float vertical_speed;
platform@ ground; // The roof the player is standing on, null in the air.
platform@ last_ground; // Where to start again after losing a life.
float walked; // The distance since the last footstep.
bool edge_announced;
int lives;
int score;

void load_or_quit(sound@ s, string filename) {
	if (!s.load(filename)) {
		alert("Rooftop Run", "The sound file " + filename + " could not be loaded.");
		exit();
	}
}

void add_platform(float left, float right, float height) {
	if (platforms.length() > 0) {
		platform@ previous = platforms[platforms.length() - 1];
		if (left > previous.right) { // There is a gap in between.
			winds.insert_last(thing((previous.right + left) / 2, 0, "wind.wav"));
		}
	}
	platforms.insert_last(platform(left, right, height));
}

void add_coin(float x, float y) {
	coins.insert_last(thing(x, y, "coin.wav"));
}

void add_robot(float left, float right, float height) {
	robots.insert_last(robot(left, right, height));
}

void create_level() {
	platforms.resize(0);
	winds.resize(0);
	coins.resize(0);
	robots.resize(0);

	add_platform(0, 20, 0); // A safe place to get used to the controls.
	add_coin(8, 0);
	add_coin(14, 2); // Can only be reached with a jump.

	add_platform(23, 45, 0);
	add_robot(32, 42, 0);
	add_coin(28, 0);

	add_platform(48, 62, 2); // Higher than the one before.
	add_coin(55, 2);

	add_platform(66, 90, 0);
	add_robot(72, 78, 0);
	add_robot(80, 88, 0);
	add_coin(79, 0);

	add_platform(93, 100, 2);
	add_platform(103, 112, 4);
	add_coin(106, 4);

	add_platform(116, 130, 0);
	add_robot(120, 125, 0);
	@goal = thing(129, 0, "goal.wav");
}

void start_on(platform@ p) {
	player_x = p.left + 1;
	player_y = p.height;
	vertical_speed = 0;
	@ground = p;
	@last_ground = p;
	walked = 0;
	edge_announced = false;
}

// Plays a sound at the player's position. It is higher the further up the player is.
void play_player_sound(string filename) {
	sound@ s = sound_play(filename);
	if (@s != null) {
		s.pitch = 100 + player_y * 10;
	}
}

// Moves the player by one step of time.
void move_player() {
	int direction = 0;
	if (key_down(KEY_RIGHT)) {
		direction = 1;
	} else if (key_down(KEY_LEFT)) {
		direction = -1;
	}
	float distance = direction * run_speed * step_time;
	player_x = clamp(player_x + distance, 0.0, 130.0);

	if (@ground != null) {
		run_on_ground(direction, distance);
	} else {
		fly();
	}
}

void run_on_ground(int direction, float distance) {
	if (player_x < ground.left or player_x > ground.right) {
		@ground = null; // Ran over the edge.
		vertical_speed = 0;
		return;
	}
	walked += abs(distance);
	if (walked >= stride) {
		walked = 0;
		play_player_sound("step.wav");
	}
	// Warn once when the player runs toward an edge.
	float remaining = direction > 0 ? ground.right - player_x : player_x - ground.left;
	if (direction == 0 or remaining > edge_warning) {
		edge_announced = false;
	} else if (!edge_announced) {
		edge_announced = true;
		sound_play("edge.wav");
	}
}

void fly() {
	float old_y = player_y;
	vertical_speed -= gravity * step_time;
	player_y += vertical_speed * step_time;
	if (vertical_speed > 0) {
		return; // On the way up, nothing is in the way.
	}
	for (uint i = 0; i < platforms.length(); i++) {
		platform@ p = platforms[i];
		if (player_x >= p.left and player_x <= p.right and old_y >= p.height and player_y <= p.height) {
			player_y = p.height;
			vertical_speed = 0;
			@ground = p;
			@last_ground = p;
			walked = 0;
			play_player_sound("land.wav");
			return;
		}
	}
	if (player_y < -8) {
		sound_play("fall.wav");
		lose_life("You fell.");
	}
}

void jump() {
	if (@ground == null) {
		return; // There is nothing to push off from.
	}
	@ground = null;
	vertical_speed = jump_speed;
	play_player_sound("jump.wav");
}

void lose_life(string reason) {
	lives--;
	speak(reason + " " + lives + (lives == 1 ? " life left." : " lives left."));
	start_on(last_ground);
}

void check_coins() {
	for (int i = int(coins.length()) - 1; i >= 0; i--) {
		if (coins[i].touches_player()) {
			coins.remove_at(i);
			score += 10;
			sound_play("pickup.wav");
		}
	}
}

void move_robots() {
	for (int i = int(robots.length()) - 1; i >= 0; i--) {
		robots[i].move();
		if (!robots[i].touches_player()) {
			continue;
		}
		if (@ground == null and vertical_speed < 0 and player_y > robots[i].y) {
			robots.remove_at(i); // The player came down on top of it.
			score += 25;
			sound_play("stomp.wav");
			vertical_speed = jump_speed / 2; // Bounce off.
		} else {
			sound_play("hurt.wav");
			lose_life("A robot got you.");
			return;
		}
	}
}

// Returns true if the player reached the goal.
bool play() {
	lives = initial_lives;
	score = 0;
	create_level();
	start_on(platforms[0]);
	speak("Run to the right. The melody marks the goal.");
	timer clock;
	float time_to_simulate = 0;
	while (lives > 0 and !goal.touches_player()) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return false;
		}
		if (key_pressed(KEY_SPACE) or key_pressed(KEY_UP)) {
			jump();
		}
		if (key_pressed(KEY_S)) {
			speak(score + " points, " + lives + " lives, " + int(player_x) + " of 130.");
		}
		time_to_simulate += clock.elapsed / 1000.0;
		clock.restart();
		if (time_to_simulate > 0.2) {
			time_to_simulate = 0.2; // Don't try to catch up after a long delay.
		}
		while (time_to_simulate >= step_time and lives > 0) {
			time_to_simulate -= step_time;
			move_player();
			move_robots();
			check_coins();
		}
		sound_set_listener_position(player_x, 0, player_y);
	}
	return lives > 0;
}

// Stops all sounds of the level.
void silence() {
	winds.resize(0);
	coins.resize(0);
	robots.resize(0);
	@goal = null;
}

void main() {
	show_window("Rooftop Run");
	set_sound_global_hrtf(false); // Plain stereo is easier to judge on a line.
	do {
		bool won = play();
		silence();
		if (won) {
			score += lives * 20;
			alert("Rooftop Run", "You made it! Your score is " + score + ".");
		} else {
			alert("Rooftop Run", "Game over. Your score is " + score + ".");
		}
	} while (question("Rooftop Run", "Do you want to play again?") == 1);
}
```

A few remarks on parts we haven't talked about:

* In `play`, the listener is moved after the steps of time, once each time around the loop. That is often enough for the ear.
* `time_to_simulate` is limited to 0.2 seconds. If the computer is busy for a while, for example because the player has switched to another window, the game doesn't try to make up for all that time at once.
* Loops that remove something from an array run from the end to the beginning. Otherwise, the element after the removed one would be skipped.
* `silence` empties the arrays. When nothing refers to a thing any more, it is destroyed together with its sound.

## 9. The Larger Version

The program `platformer.nvgt` in `extra/samples` is built on the same rules, but it is a whole game. It has a menu, instructions, a list of its sounds to listen to, five levels that open one after the other, moving platforms and lifts, steam pipes, checkpoints, and a file with the best times. These are the ideas that you won't find in the program above.

### The rules know nothing about sounds

In our program, `lose_life` speaks and `jump` plays a sound. In the larger one, the class `world` only puts an event into a list, such as `LANDED` or `ROBOT_NEAR`, with the place where it happened. Another part of the program reads this list and plays the sounds. That is more work at first, but the rules can now run without a window and without a sound, which makes the test at the end of this section possible.

### Platforms that move

A moving platform waits for a moment at each end of its way. When it arrives on the left, or a lift arrives at the bottom, a falling bell sounds, and that is the moment to jump on. A rising bell on the other side means that it is time to jump off. So nobody has to guess distances by the hum of the platform. The warning at an edge is another one, too, if a moving platform is involved. It means stop, and not jump.

The function `fly` has to consider that the height of the platform changes as well. The player has landed if they were above the old height of the platform and aren't above its new one:

```NVGT
if (r.is_below(x) and old_y >= r.old_height and y <= r.height)
```

### Forgiving the player

A player who hears a warning needs about a quarter of a second to press a key. The larger game warns earlier than ours, at 2.2 units instead of 1.5, and it is generous in two more ways that the player doesn't notice:

* A jump still works for 0.12 seconds after the player has run over an edge.
* If the player presses the jump key up to 0.12 seconds before landing, the jump is made as soon as they land.

After losing a life, the player can't be hurt for two seconds, and continues at the last checkpoint.

### A test that plays by ear

`nvgt platformer.nvgt -- test` plays all levels in a few seconds. The class `ear_player` knows neither the level nor its own position. It reacts to the warnings and bells, and hears from which side a pipe hisses and how loud it is. It also reacts late, from 0.15 to 0.3 seconds after each sound. If it can't finish a level, a sound is missing, comes too late, or the level is unfair. Another test runs to the right without listening, and must fail.

Whenever you change a level or a number, run this test. It finds a gap that is too wide at once, while you might need an hour to find out whether the gap or your own timing is to blame.

## 10. Exercises

1. **Tuning:** Change `gravity` and `jump_speed`, and work out how far the player can jump now. Which gaps would become impossible?
2. **Shorter jumps:** Let the player control the height of the jump. If the jump key is released on the way up, reduce `vertical_speed`.
3. **Moving platforms:** Create a class that inherits from `platform` and moves back and forth. The player has to move along with it while standing on it. How will they hear it coming? The class `roof` of the larger version is one solution.
4. **More levels:** Let `create_level` take the number of the level. Reaching the goal leads to the next one.
5. **A level file:** Store levels in text files, with one element per line, such as `platform 0 20 0`. Then you can build levels without changing the program.

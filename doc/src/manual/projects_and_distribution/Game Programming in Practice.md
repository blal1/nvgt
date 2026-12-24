# Game Programming in Practice

This page walks through a complete 3D audio game that is divided into several files. It is aimed at readers who know the language and have written a small game or two, for example by following the three tutorials Memory Train, Windows Attack and The Amulet of Quang.

## Introduction

The game is called **Sound Survivor**. The player has been dropped into an open field for three minutes. Crystals and medkits are lying around, each making its own sound, and drones appear and close in on the player. Crystals give points, medkits restore health. A drone that reaches the player causes damage until it is shot. At the end, the remaining health is added to the score.

### What You Will Learn

* How to divide a game into files
* How to move things smoothly, at a speed that doesn't depend on the computer
* How to place sounds around a player who can turn
* How to use inheritance for the different things in a world
* How to pause without upsetting any timers
* How to keep a list of high scores
* How to save a game in progress and load it again

### Prerequisites

You should be comfortable with functions, arrays, classes and handles. The Audio and 3D Spatialization Tutorial explains the sound features used here in more detail. You will need headphones to play the game.

## Part I: Core Loop, Player Movement, and 3D Audio

### Project Setup

Create a folder for the project. It will contain these scripts:

* `main.nvgt`: the main menu. This is the one you run.
* `game.nvgt`: the game loop and the rules
* `player.nvgt`: walking, turning and shooting
* `entity.nvgt`: crystals, medkits and drones
* `scores.nvgt`: the list of high scores
* `savegame.nvgt`: saving and loading
* `make_sounds.nvgt`: writes placeholder sounds. It isn't part of the game.

The game can only run once all of them exist, because they refer to each other. The order in which functions are defined doesn't matter in NVGT, and neither does the file: `#include` acts as if the other file's text were part of the script. If a file is included twice, the second time is ignored.

Start with the sounds. Save this as `make_sounds.nvgt` and run it once:

```NVGT
// Writes the placeholder sounds for Sound Survivor into the current folder.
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
	write("footstep.wav", {90}, 60, 4, -8);
	write("wall.wav", {70, 60}, 60, 2, -12);
	write("crystal.wav", {880, 1175, 0, 0}, 150, 3, -12); // Looped.
	write("medkit.wav", {523, 523, 0, 0, 0}, 120, 4, -10); // Looped.
	write("drone.wav", {110, 117}, 90, 1, -12); // Looped.
	write("pickup.wav", {784, 988, 1319}, 70, 3, -8);
	write("shot.wav", {1500, 1100, 800, 500}, 30, 2, -14);
	write("drone_hit.wav", {300, 220}, 70, 1, -8);
	write("drone_destroyed.wav", {400, 300, 200, 100, 60}, 90, 1, -6);
	write("hurt.wav", {200, 150, 100}, 90, 2, -8);
	alert("Done", "The sounds are ready.");
}
```

There are three looping sounds, for crystals, medkits and drones. The player finds their way by them, so they have to be easy to tell apart even when several are playing. Ours differ in pitch, rhythm and tone color. When you replace them with recordings, choose sounds with plenty of high frequencies: a dull rumble is hard to locate.

### The Main Entry Point

**main.nvgt:**

```NVGT
#include "menu.nvgt" // Also provides speak().
#include "game.nvgt"
#include "scores.nvgt"
#include "savegame.nvgt"

void main() {
	show_window("Sound Survivor");
	set_sound_global_hrtf(true); // Sounds in front and behind are told apart.
	load_scores();
	speak("Welcome to Sound Survivor. Headphones are recommended.");
	while (true) {
		menu m;
		m.intro_text = "Main menu";
		m.wrap = true;
		m.add_item("New game", "new");
		if (save_exists()) {
			m.add_item("Continue saved game", "continue");
		}
		m.add_item("High scores", "scores");
		m.add_item("Instructions", "help");
		m.add_item("Exit", "exit");
		m.run();
		string choice = m.selected_item_id;
		if (choice == "new") {
			new_game();
			play();
		} else if (choice == "continue") {
			if (load_game()) {
				play();
			} else {
				alert("Sound Survivor", "The saved game could not be loaded.");
			}
		} else if (choice == "scores") {
			show_scores();
		} else if (choice == "help") {
			show_instructions();
		} else {
			break; // Exit, or the escape key.
		}
	}
}

void show_instructions() {
	alert("Instructions", "Stay alive for three minutes and collect as much as you can.\n"
		+ "Up and down arrows: walk forward and backward.\n"
		+ "Left and right arrows: turn.\n"
		+ "Space: shoot at a drone in front of you.\n"
		+ "C: position and direction. H: health. T: remaining time. S: score.\n"
		+ "P or escape: pause.\n"
		+ "Walk into crystals for points and into medkits for health.");
}
```

The menu is created again each time around, because its contents can change: "Continue saved game" is only there if there is something to continue. That would mix up the numbers returned by `run`, so each item has an ID as well, and we look at `selected_item_id`. If the player presses escape, it is empty.

`set_sound_global_hrtf(true)` is called before any sound is placed. HRTF imitates the way our ears hear direction. Without it, a sound in front of the player and one behind would be the same.

### The Game State

**game.nvgt:**

```NVGT
#include "player.nvgt"
#include "entity.nvgt"

const float world_size = 60; // The world is a square with sides of this length.
const float time_limit = 180; // In seconds.

int score;
float game_time; // Seconds played so far, without pauses.
float next_item; // The game time at which the next item appears.
float next_drone; // The same for the next drone.
bool game_running;
bool game_paused; // Set when the player leaves with "save and quit".

void new_game() {
	score = 0;
	game_time = 0;
	next_item = 5;
	next_drone = 6;
	entities.resize(0);
	reset_player();
	for (int i = 0; i < 4; i++) {
		entities.insert_last(crystal(random_position(10)));
	}
}

// Runs a game that new_game or load_game has set up.
void play() {
	game_running = true;
	game_paused = false;
	speak("Go!");
	timer frame_timer;
	while (game_running) {
		wait(5);
		float delta = frame_timer.elapsed / 1000.0; // Seconds since the last frame.
		frame_timer.restart();
		if (delta > 0.1) {
			delta = 0.1; // Never move too far at once, even if the computer was busy.
		}
		game_time += delta;
		update_player(delta);
		update_entities(delta);
		spawn_entities();
		report_status();
		if (player_health <= 0) {
			speak("You have been destroyed.");
			game_running = false;
		} else if (game_time >= time_limit) {
			score += player_health; // A bonus for getting through in good shape.
			speak("Time is up. You survived! Health bonus: " + player_health + ".");
			game_running = false;
		} else if (key_pressed(KEY_P) or key_pressed(KEY_ESCAPE)) {
			pause_game();
			frame_timer.restart(); // The time spent in the menu doesn't count.
		}
	}
	entities.resize(0); // Silences everything.
	if (!game_paused) {
		finish_game();
	}
}

void finish_game() {
	delete_save();
	string message = "Your score is " + score + ".";
	int place = add_score(score);
	if (place > 0) {
		message += " That is number " + place + " on the list of high scores.";
	}
	speak(message, false); // Wait for the previous message.
}

void spawn_entities() {
	if (game_time >= next_item) {
		if (random(1, 4) == 1) {
			entities.insert_last(medkit(random_position(10)));
		} else {
			entities.insert_last(crystal(random_position(10)));
		}
		next_item = game_time + 5;
	}
	if (game_time >= next_drone) {
		entities.insert_last(drone(random_position(20)));
		next_drone = game_time + 9 - 5 * game_time / time_limit; // From 9 down to 4 seconds.
	}
}

// Returns a random position with at least the given distance to the player.
vector random_position(float minimum_distance) {
	vector result;
	do {
		result = vector(random(1, int(world_size) - 1), random(1, int(world_size) - 1), 0);
	} while ((result - player_position).length() < minimum_distance);
	return result;
}

void report_status() {
	if (key_pressed(KEY_T)) {
		speak(int(time_limit - game_time) + " seconds left.");
	}
	if (key_pressed(KEY_S)) {
		speak(score + " points.");
	}
	if (key_pressed(KEY_H)) {
		speak("Health " + player_health + ".");
	}
	if (key_pressed(KEY_C)) {
		speak(int(player_position.x) + ", " + int(player_position.y) + ", facing " + facing_name() + ".");
	}
}

void pause_game() {
	for (uint i = 0; i < entities.length(); i++) {
		entities[i].hum.pause();
	}
	menu m;
	m.intro_text = "Paused";
	m.add_item("Go on", "continue");
	m.add_item("Save and quit", "save");
	m.add_item("Give up", "quit");
	m.run();
	if (m.selected_item_id == "save") {
		if (save_game()) {
			game_running = false;
			game_paused = true;
			return;
		}
		alert("Sound Survivor", "The game could not be saved.");
	} else if (m.selected_item_id == "quit") {
		game_running = false;
		return;
	}
	for (uint i = 0; i < entities.length(); i++) {
		entities[i].hum.play_looped();
	}
}
```

The heart of this file is the loop in `play`. In Windows Attack, a virus moved a whole step five times a second. Here everything moves a tiny bit in every frame, which is one pass through the loop. How much is a tiny bit? That depends on how long the last frame took, and this differs between computers, and from one moment to the next. So we measure it. `delta` is the time since the last frame in seconds, and a speed in units per second multiplied by `delta` is the distance to move. The result is the same speed everywhere.

If the computer is busy for a second, `delta` would be 1, and a drone would suddenly jump. That is why it is limited to a tenth of a second.

`game_time` adds up these small amounts. All decisions about time use it instead of a `timer`, and this makes two things easy. While the game is paused, nothing adds to `game_time`, so there are no timers to stop. And to save a game, we only have to write down a number.

`spawn_entities` decides when something new appears. The time between two drones becomes shorter as the game goes on. `random_position` tries positions until it finds one that is not too close, since it would be unfair to have a drone appear right next to the player.

`speak(message, false)` in `finish_game` lets the previous message finish. Without the second argument, `speak` interrupts it.

### The Player

**player.nvgt:**

```NVGT
const float walk_speed = 5; // Units per second.
const float turn_speed = 150; // Degrees per second.
const float step_length = 2; // A footstep is heard after this distance.
const float shot_range = 15;
const float shot_angle = 20; // How far off a shot may be, in degrees to either side.
const int max_health = 100;

vector player_position;
float player_facing; // In degrees. 0 is north, 90 is east.
int player_health;
float walked; // The distance since the last footstep.
timer shot_timer;

void reset_player() {
	player_position = vector(world_size / 2, world_size / 2, 0);
	player_facing = 0;
	player_health = max_health;
	walked = 0;
}

// Returns a vector of length 1 that points in the given direction.
vector direction_vector(float degrees) {
	float radians = degrees * 3.14159265 / 180;
	return vector(sin(radians), cos(radians), 0);
}

void update_player(float delta) {
	if (key_down(KEY_LEFT)) {
		player_facing -= turn_speed * delta;
	}
	if (key_down(KEY_RIGHT)) {
		player_facing += turn_speed * delta;
	}
	if (player_facing < 0) {
		player_facing += 360;
	}
	if (player_facing >= 360) {
		player_facing -= 360;
	}

	if (key_down(KEY_UP)) {
		walk(walk_speed * delta);
	} else if (key_down(KEY_DOWN)) {
		walk(-walk_speed * delta);
	}
	if (key_pressed(KEY_SPACE) and shot_timer.elapsed >= 400) {
		shot_timer.restart();
		shoot();
	}

	// Tell NVGT where our ears are, and where they are pointing.
	sound_default_engine.set_listener_position(0, player_position);
	sound_default_engine.set_listener_direction(0, direction_vector(player_facing));
}

void walk(float distance) {
	vector target = player_position + direction_vector(player_facing) * distance;
	string noise = "footstep.wav";
	if (target.x < 0 or target.x > world_size or target.y < 0 or target.y > world_size) {
		noise = "wall.wav";
		target.x = clamp(target.x, 0.0, world_size);
		target.y = clamp(target.y, 0.0, world_size);
	}
	player_position = target;
	walked += abs(distance);
	if (walked >= step_length) {
		walked = 0;
		sound_play(noise);
	}
}

void shoot() {
	sound_play("shot.wav");
	// Find the closest drone that is in range and in front of us.
	drone@ target;
	float target_distance = shot_range;
	for (uint i = 0; i < entities.length(); i++) {
		drone@ d = cast<drone@>(entities[i]);
		if (@d == null) {
			continue; // This is not a drone.
		}
		float distance = d.distance_to_player();
		if (distance <= target_distance and abs(angle_to(d.position)) <= shot_angle) {
			@target = d;
			target_distance = distance;
		}
	}
	if (@target != null) {
		target.hit();
	}
}

// How far the player would have to turn to face a position: -180 to 180 degrees, negative is left.
float angle_to(vector target) {
	vector difference = target - player_position;
	float angle = atan2(difference.x, difference.y) * 180 / 3.14159265 - player_facing;
	while (angle > 180) {
		angle -= 360;
	}
	while (angle < -180) {
		angle += 360;
	}
	return angle;
}

void damage_player(int amount) {
	player_health = clamp(player_health - amount, 0, max_health);
	sound_play("hurt.wav");
}

string facing_name() {
	string[] names = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
	return names[int(player_facing / 45 + 0.5) % 8];
}
```

A position is a `vector`, which has the parts x, y and z. x grows toward the east, y toward the north, and z would be the height, which we don't need. Vectors can be added, subtracted and multiplied by a number, and `length()` tells how long they are, so `(a - b).length()` is the distance between two positions.

The direction is an angle: 0 is north, and it grows clockwise. `direction_vector` turns it into a vector of length 1. Multiply that by a distance, add it to the position, and you have a step in that direction. The functions `sin` and `cos` expect radians rather than degrees, hence the conversion.

At the end of `update_player`, the listener is moved and turned in the same way as the player. The 0 is the number of the listener. From this, NVGT works out where each sound has to be heard. We never have to calculate a panning position ourselves.

A footstep is played after a certain distance rather than a certain time. If you later let the player run, the steps will be faster automatically.

`shoot` looks for the closest drone that is near enough and roughly in front of the player. `angle_to` calculates how far the player would have to turn. The two loops in it make sure that the answer takes the shorter way around: facing 350 degrees, a target at 10 degrees is 20 to the right, not 340 to the left.

### Audio Management

There is no file for audio, because two features of NVGT do the work:

* Things in the world that make a continuous sound own a `sound` object. When the thing is removed, so is its sound.
* Short effects are played with `sound_play`. It loads a sound, plays it, and cleans up when it is over. With a second argument, the sound is placed at that position. Without it, it is heard in the center.

## Part II: Entities, Enemies, and Combat

**entity.nvgt:**

```NVGT
entity@[] entities; // Everything in the world except the player.

// What crystals, medkits and drones have in common.
class entity {
	vector position;
	sound hum; // The looping sound that tells the player where it is.
	bool finished = false; // Set to true to have it removed.

	entity(vector position, string filename) {
		this.position = position;
		if (!hum.load(filename)) {
			alert("Sound Survivor", "The sound file " + filename + " could not be loaded.");
			exit();
		}
		hum.set_position_3d(position.x, position.y, position.z);
		hum.play_looped();
	}

	float distance_to_player() {
		return (player_position - position).length();
	}

	// Called in every frame. Each kind of entity has its own version.
	void update(float delta) {
	}

	// A word that identifies the kind of entity in a saved game.
	string get_kind() {
		return "";
	}
}

class crystal : entity {
	crystal(vector position) {
		super(position, "crystal.wav");
	}

	void update(float delta) override {
		if (distance_to_player() < 1.5) {
			score += 10;
			sound_play("pickup.wav");
			finished = true;
		}
	}

	string get_kind() override {
		return "crystal";
	}
}

class medkit : entity {
	medkit(vector position) {
		super(position, "medkit.wav");
	}

	void update(float delta) override {
		if (distance_to_player() < 1.5) {
			player_health = clamp(player_health + 25, 0, max_health);
			sound_play("pickup.wav");
			speak("Health " + player_health + ".");
			finished = true;
		}
	}

	string get_kind() override {
		return "medkit";
	}
}

class drone : entity {
	float speed = 2.5; // Units per second, half as fast as the player.
	int hits_left = 2;
	float cooldown = 0; // Seconds until it can attack again.

	drone(vector position) {
		super(position, "drone.wav");
	}

	void update(float delta) override {
		if (cooldown > 0) {
			cooldown -= delta;
		}
		if (distance_to_player() > 1.5) {
			vector direction = (player_position - position) / distance_to_player();
			position += direction * speed * delta;
			hum.set_position_3d(position.x, position.y, position.z);
		} else if (cooldown <= 0) {
			damage_player(10);
			cooldown = 1;
		}
	}

	void hit() {
		hits_left--;
		if (hits_left > 0) {
			sound_play("drone_hit.wav", position);
		} else {
			sound_play("drone_destroyed.wav", position);
			score += 25;
			finished = true;
		}
	}

	string get_kind() override {
		return "drone";
	}
}

void update_entities(float delta) {
	// From the last to the first, so that removing one doesn't make us skip another.
	for (int i = int(entities.length()) - 1; i >= 0; i--) {
		if (!entities[i].finished) {
			entities[i].update(delta);
		}
		if (entities[i].finished) {
			entities.remove_at(i);
		}
	}
}
```

### Entity Base Class

Crystals, medkits and drones have a lot in common. Each has a position and a looping sound, and each has to be updated in every frame. The class `entity` contains the common part. `class crystal : entity` means that a crystal is an entity: it has everything an entity has, and may add or change things.

`super(...)` calls the constructor of `entity`. `override` marks a method that replaces the one in `entity`. If you misspell its name, NVGT will tell you that there is nothing to replace.

This pays off in `update_entities`. It goes through one array which contains all kinds, and calls `update`. Each object uses its own version. A new kind of entity needs no change here.

### Collectible Items

A crystal checks whether the player is close enough. If so, it gives them points and sets `finished`. It doesn't remove itself from the array, because at that moment the loop in `update_entities` is still busy with it. The loop removes it afterwards. It runs from the end to the beginning, so that the elements that move up to fill the gap are those it has already dealt with.

### Enemies

A drone works out the direction to the player: the difference between the two positions, divided by its length, is a vector of length 1. It moves that way at its speed, and takes its sound along. When it is close enough, it attacks once a second.

At 2.5 units per second, a drone is half as fast as the player. You can always run away from one drone, but while you do, more of them arrive.

### Player Combat

`entities` contains all kinds, and only drones can be shot. In `shoot`, `cast<drone@>(entities[i])` returns a handle to the drone if the entity is one, and null otherwise.

The first hit makes one sound, the second another. Note that there is also a sound for the shot itself, and one for being hurt. Each of these events has to be audible, or the player won't understand what is happening to them.

## Part III: Menus, Scoring, Save/Load, and Polish

### Menu System

You have seen both menus: the main menu in `main.nvgt` and the pause menu in `game.nvgt`. When the player pauses, the humming of all entities is paused too, and `play_looped` lets them go on afterwards.

A word of warning about names: if one of your own files has the same name as one that comes with NVGT, such as `menu.nvgt`, then your file is used instead. Avoid these names.

### High Scores

**scores.nvgt:**

```NVGT
const int score_count = 5; // The length of the list.
int[] high_scores; // The best comes first.

string scores_file() {
	return DIRECTORY_PREFERENCES("NVGT Tutorials", "Sound Survivor") + "scores.txt";
}

// The file contains one score per line.
void load_scores() {
	high_scores.resize(0);
	if (!file_exists(scores_file())) {
		return; // The game is being run for the first time.
	}
	string[] lines = file_get_contents(scores_file()).split("\n");
	for (uint i = 0; i < lines.length(); i++) {
		int value = parse_int(lines[i]);
		if (value > 0) {
			high_scores.insert_last(value);
		}
	}
	high_scores.sort_descending();
}

// Adds a score if it is good enough. Returns its place on the list, or 0.
int add_score(int value) {
	if (value <= 0) {
		return 0;
	}
	uint place = 0;
	while (place < high_scores.length() and high_scores[place] >= value) {
		place++;
	}
	if (place >= uint(score_count)) {
		return 0;
	}
	high_scores.insert_at(place, value);
	if (high_scores.length() > uint(score_count)) {
		high_scores.resize(score_count);
	}
	string text;
	for (uint i = 0; i < high_scores.length(); i++) {
		text += high_scores[i] + "\n";
	}
	file_put_contents(scores_file(), text);
	return place + 1;
}

void show_scores() {
	string text;
	for (uint i = 0; i < high_scores.length(); i++) {
		text += (i + 1) + ": " + high_scores[i] + "\n";
	}
	if (text == "") {
		text = "There are no scores yet.";
	}
	alert("High scores", text);
}
```

The file is a simple list of numbers. It is stored in the folder which the operating system provides for this purpose. `DIRECTORY_PREFERENCES` returns its path and creates it if necessary. Don't write to the folder of the game itself: once it is installed, it may well be write protected.

`load_scores` ignores everything that isn't a positive number. Files can be damaged, and players can edit them, so never rely on their contents.

### Save/Load Game State

**savegame.nvgt:**

```NVGT
const int save_version = 1;

string save_file() {
	return DIRECTORY_PREFERENCES("NVGT Tutorials", "Sound Survivor") + "game.sav";
}

bool save_exists() {
	return file_exists(save_file());
}

void delete_save() {
	if (save_exists()) {
		file_delete(save_file());
	}
}

bool save_game() {
	dictionary data;
	data.set("version", save_version);
	data.set("score", score);
	data.set("time", game_time);
	data.set("next_item", next_item);
	data.set("next_drone", next_drone);
	data.set("x", player_position.x);
	data.set("y", player_position.y);
	data.set("facing", player_facing);
	data.set("health", player_health);
	data.set("entities", int(entities.length()));
	for (uint i = 0; i < entities.length(); i++) {
		string prefix = "entity" + i + "_";
		data.set(prefix + "kind", entities[i].get_kind());
		data.set(prefix + "x", entities[i].position.x);
		data.set(prefix + "y", entities[i].position.y);
		drone@ d = cast<drone@>(entities[i]);
		if (@d != null) {
			data.set(prefix + "hits", d.hits_left);
		}
	}
	return file_put_contents(save_file(), data.serialize());
}

bool load_game() {
	dictionary@ data;
	try {
		@data = deserialize(file_get_contents(save_file()));
	} catch {
		return false; // Damaged.
	}
	int version = 0;
	if (!data.get("version", version) or version != save_version) {
		return false; // Not a saved game, or written by a different version of the game.
	}
	data.get("score", score);
	data.get("time", game_time);
	data.get("next_item", next_item);
	data.get("next_drone", next_drone);
	data.get("x", player_position.x);
	data.get("y", player_position.y);
	player_position.z = 0;
	data.get("facing", player_facing);
	data.get("health", player_health);
	walked = 0;
	entities.resize(0);
	int count = 0;
	data.get("entities", count);
	for (int i = 0; i < count; i++) {
		string prefix = "entity" + i + "_";
		string kind;
		vector position;
		data.get(prefix + "kind", kind);
		data.get(prefix + "x", position.x);
		data.get(prefix + "y", position.y);
		if (kind == "crystal") {
			entities.insert_last(crystal(position));
		} else if (kind == "medkit") {
			entities.insert_last(medkit(position));
		} else if (kind == "drone") {
			drone d(position);
			data.get(prefix + "hits", d.hits_left);
			entities.insert_last(d);
		}
	}
	return true;
}
```

A `dictionary` stores values under names. `serialize` turns it into a string that can be written to a file, and the function `deserialize` turns the string back into a dictionary. The Serialization Tutorial covers this in depth.

The objects themselves can't be stored in this way, since a `sound` can't be written to a file. We store what is needed to create them again: the kind, the position, and for drones the number of hits left. The numbered names, such as `entity3_x`, keep them apart.

`deserialize` throws an exception if the file is damaged, which is why it is called inside a `try` block. If the text is something else entirely, it returns an empty dictionary. The entry `version` tells us two things: that this really is a saved game, and that it was written by a version of the game which stores the same things as this one. If you add something to the game state, raise `save_version`.

A saved game is deleted when the game has been played to the end. Otherwise the player could go back to it again and again.

What is missing from the save? The time until a drone can attack again, and the distance since the last footstep. Both are gone after a second, and nobody will notice.

### Polish and Finishing Touches

Play the game, and look at it with the eyes of someone who has never seen it. Here are some things to work on:

1. **Balance:** All settings are constants or stand at one place in the code. Is a drone too dangerous? Are there enough medkits? Change one value at a time.
2. **Volume:** Add two settings to the main menu, for effects and for the humming, and store them next to the scores.
3. **Warnings:** Let the player know when their health is low, for example by a heartbeat that gets faster.
4. **Aiming help:** Play a quiet click when a drone comes into the line of fire. `angle_to` tells you when that is.
5. **More enemies:** Create a class that inherits from `drone`, is faster, and needs only one hit. What do you have to change to have it saved correctly?
6. **Obstacles:** The field is empty. The first person map tutorial, The Flooded Mine, shows a world with walls, and an enemy that finds its way around them.

## Packaging for Distribution

To give the game to others, compile `main.nvgt`. The included scripts become part of the program, but the sound files don't, so they must be shipped along with it or put into a pack file. The chapter Compiling Your Project for Distribution explains the steps, and the Pack Files and Security Tutorial deals with packs.

Before you publish anything, copy the finished game to a different folder, or better still a different computer, and play it there. That is the quickest way to find a missing file.

## Summary

Sound Survivor has six short files, and each has one responsibility. Some of the techniques are worth remembering for any game of this kind:

* Measure the time between frames, and multiply speeds by it.
* Keep the time of the game in a variable, and let nothing else decide when things happen.
* Put what different things have in common into a base class, and keep them all in one array.
* Mark things for removal, and remove them in a single place.
* Save the facts from which the world can be built again, along with a version number.

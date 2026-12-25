# Serialization Tutorial

When your game ends, everything that is in its variables is lost. If the player should find their level, their inventory or their settings again the next day, the game has to write them to a file, and read them when it starts. Turning the variables of a program into a string that can be stored is called serialization, and turning the string back into variables is called deserialization.

In this tutorial, you will first save a few values, then make this work when the file is missing or damaged, when you release a new version of your game, and when your data is made of your own classes. The last parts present other formats, for settings and for exchanging data with other programs, and a complete small game.

You should already know variables, functions, arrays and classes. All the programs can be copied into a file and run.

## What should be saved?

Begin by making a list of what the game needs in order to continue. Save what can't be found in another way, and nothing more. For example:

* If the game is only saved between two levels, save the number of the level, but not the position of the player, because each level begins in the same place.
* Save the inventory, the score and the quests that are finished, since they depend on what the player did.
* Don't save the sounds that are playing or the objects that load them. Save what is needed to start them again, such as a filename.
* Don't save what can be calculated. If the maximum health depends on the level, the level is enough.

## A first saved game

The easiest way to serialize several values is to put them in a dictionary, which gives a name to each of them. Its serialize method turns everything into one string, and the deserialize function creates a dictionary from such a string.

```NVGT
void main() {
	// Save.
	dictionary data;
	data["name"] = "Alex";
	data["level"] = 3;
	data["health"] = 87.5;
	if (!file_put_contents("first.sav", data.serialize())) {
		alert("Error", "The game could not be saved.");
		return;
	}
	// Load. In a real game, this would happen the next time that the program is run.
	dictionary@ loaded = deserialize(file_get_contents("first.sav"));
	string name;
	int level;
	double health;
	loaded.get("name", name);
	loaded.get("level", level);
	loaded.get("health", health);
	alert("Loaded", name + " is at level " + level + " with " + health + " health.");
	file_delete("first.sav"); // Only because this is an example.
}
```

The get method looks for a name in the dictionary and puts the value in the variable that you give it.

The names are what makes this method comfortable. The order in which you store the values doesn't matter, and you can add new ones later without making the old files unreadable. A name that is misspelled is not an error for the compiler, though, so check that you write exactly the same one when you save and when you load.

The string is not text that you can edit. It contains binary data, so if you use the file class instead of file_put_contents and file_get_contents, open the file with the "wb" and "rb" modes.

Give each file a single dictionary. If you join the strings of two dictionaries, deserialize only returns the first one, whereas BGT merged them. To store several, put them in another dictionary under a name each.

## Values that are missing

What happens if the file doesn't contain a value that you ask for? The get method returns false, and the variable is set to 0, an empty string or null. In particular, a value that you gave to the variable before the call is not kept. This is different from BGT, where the variable didn't change.

So pass the default value to get as the third argument:

```NVGT
void main() {
	dictionary data; // Imagine that this was loaded from a file.
	data["level"] = 3;
	int level, coins;
	data.get("level", level, 1);
	data.get("coins", coins, 100); // There are no coins in the data, so the default is used.
	alert("Values", "Level " + level + ", " + coins + " coins"); // Displays level 3, 100 coins.
}
```

The dget.nvgt include has functions that return the value instead, which is shorter when you load many of them: dgetn for numbers, dgets for strings, dgetb for booleans and dgetsl for arrays of strings. They receive the dictionary, the name and the default value. The rest of this tutorial uses them.

```NVGT
#include "dget.nvgt"

void main() {
	dictionary data;
	data["level"] = 3;
	int level = dgetn(data, "level", 1);
	int coins = dgetn(data, "coins", 100);
	string name = dgets(data, "name", "Unknown");
	alert("Values", name + ", level " + level + ", " + coins + " coins"); // Displays Unknown, level 3, 100 coins.
}
```

## Where to put the file

The examples of this tutorial write in the current directory, so that you can find the files easily. Don't do this in a finished game: the player may have installed it in a place where programs aren't allowed to write.

Use get_preferences_path, which gives you a directory made for this on each system, and creates it if necessary. The path it returns already ends with a separator:

```NVGT
string save_filename() {
	return get_preferences_path("My Company", "My Game") + "game.sav";
}
```

Choose the two names once and for all. If you change them in a later version, the game will look in another directory, and your players will think that their games are lost.

## Files that are missing or damaged

There are four situations that your loading code should handle:

* The file doesn't exist. This is normal the first time that the game is run.
* The file is empty, or it is something else than a saved game. In this case, deserialize returns an empty dictionary. It never returns null.
* The beginning of the file is right but the rest is damaged, for example because the computer was turned off while the file was being written. In this case, deserialize throws an exception. Without a try block, this would stop your game.
* The file can be read, but contains values that make no sense, because the player modified it or because there was a mistake in a previous version of your game.

The following function deals with the first three. It returns null when there is nothing that can be used. The dictionary contains a value named version, which will also be useful in the next section.

```NVGT
#include "dget.nvgt"

dictionary@ load_data(const string&in filename) {
	if (!file_exists(filename)) return null;
	try {
		dictionary@ data = deserialize(file_get_contents(filename));
		if (!data.exists("version")) return null; // This is not one of our files.
		return data;
	} catch {
		return null; // The file is damaged.
	}
}

void main() {
	dictionary data;
	data["version"] = 1;
	data["health"] = 5000;
	string text = data.serialize();
	file_put_contents("good.sav", text);
	file_put_contents("damaged.sav", text.substr(0, text.length() - 5)); // The end is missing.
	file_put_contents("other.sav", "This is not a saved game.");
	string[] files = {"good.sav", "damaged.sav", "other.sav", "missing.sav"};
	for (uint i = 0; i < files.length(); i++) {
		dictionary@ loaded = load_data(files[i]);
		if (@loaded == null) {
			alert(files[i], "This file can't be used.");
			continue;
		}
		// The fourth situation: don't accept impossible values.
		int health = dgetn(loaded, "health", 100);
		if (health < 1 or health > 100) health = 100;
		alert(files[i], "Loaded with " + health + " health.");
	}
	for (uint i = 0; i < files.length(); i++) file_delete(files[i]);
}
```

Values that are used as an index in an array are the most important ones to check, because a wrong one throws an exception much later, in a part of the game that seems to have nothing to do with loading.

When a file can't be used, don't silently begin a new game and save over it. Tell the player, and keep the file, since it may be possible to repair it.

## Saving without losing the previous game

If something goes wrong while the file is being written, the new game is incomplete and the old one is already gone. To avoid this, write the new data in a temporary file, and replace the old file only when this has succeeded.

The file_move function refuses to replace a file, so the old one must be deleted first. If the game stops exactly between the two, the only complete file is the temporary one. That is why the loading code should look there too.

```NVGT
bool save_text(const string&in filename, const string&in text) {
	string temporary = filename + ".tmp";
	if (!file_put_contents(temporary, text)) {
		file_delete(temporary);
		return false; // The previous file is still there.
	}
	if (file_exists(filename) and !file_delete(filename)) return false;
	return file_move(temporary, filename);
}

string load_text(const string&in filename) {
	if (!file_exists(filename) and file_exists(filename + ".tmp")) file_move(filename + ".tmp", filename);
	return file_get_contents(filename); // An empty string if there is no file at all.
}

void main() {
	save_text("safe.sav", "level 1");
	save_text("safe.sav", "level 2");
	alert("Loaded", load_text("safe.sav")); // Displays level 2.
	file_delete("safe.sav");
}
```

## What a dictionary can contain

These values can be serialized:

* Numbers of any type, booleans, enums and strings.
* The vector type.
* Other dictionaries.
* Arrays of any of these.
* json_object, json_array and name_value_collection objects.
* Objects of your own classes, if you prepare them as the next sections show.

Any other value, such as a sound or a timer, is left out without any error. So if something is missing after loading, begin by checking its type.

To get an array or a dictionary back, give the get method a handle, with an @ sign in front of the variable:

```NVGT
void main() {
	string[] inventory = {"lamp", "rope"};
	dictionary sword = {{"name", "Iron sword"}, {"damage", 15}};
	dictionary data;
	data["inventory"] = inventory;
	data["weapon"] = sword;
	data["position"] = vector(10, 5, 0);

	dictionary@ loaded = deserialize(data.serialize());
	string[]@ items;
	if (!loaded.get("inventory", @items)) @items = string[](); // No inventory in the data, so use an empty one.
	alert("Inventory", join(items, ", ")); // Displays lamp, rope.
	dictionary@ weapon;
	if (loaded.get("weapon", @weapon)) {
		int damage;
		weapon.get("damage", damage);
		alert("Damage", damage); // Displays 15.
	}
	vector position;
	if (loaded.get("position", position)) alert("Position", position.x + ", " + position.y); // Displays 10, 5.
}
```

## Saving your own classes

A game usually keeps its data in objects. The easiest way to save them is to write `: auto_serializable` after the name of the class. Then an object can be put in a dictionary like any other value, and all of its properties are saved.

```NVGT
class monster : auto_serializable {
	string name;
	int health = 10;
	monster@ target;
	monster() {}
	monster(const string&in name, int health) {
		this.name = name;
		this.health = health;
	}
}

void main() {
	monster@[] monsters = {monster("wolf", 30), monster("bear", 80)};
	@monsters[0].target = monsters[1];
	@monsters[1].target = monsters[0];
	dictionary data;
	data["monsters"] = monsters;

	dictionary@ loaded = deserialize(data.serialize());
	monster@[]@ result;
	if (loaded.get("monsters", @result)) alert(result[0].name, "attacks the " + result[0].target.name); // The wolf attacks the bear.
}
```

As you can see, objects may refer to each other. Properties that can't be saved, such as sounds, keep the value that the constructor gives them. The same is true of properties that you add in a new version of the game, when an old file is loaded. The documentation of auto_serializable has all the details.

## Deciding what is saved

Sometimes you don't want to save every property, or you want to store the data in another form. In this case, leave out auto_serializable and give the class these two things instead:

1. A method declared as `dictionary@ opCast()`, which returns a dictionary with everything that must be saved.
2. A constructor that takes a `dictionary@`, which does the opposite.

NVGT calls the first one when you serialize, and the second one when you deserialize. It also does so for each element of an array of such objects.

```NVGT
#include "dget.nvgt"

class monster {
	string name;
	int health;
	vector position;
	monster() {} // Needed to create arrays of monsters.
	monster(const string&in name, int health, const vector&in position) {
		this.name = name;
		this.health = health;
		this.position = position;
	}
	// Called when a monster is loaded.
	monster(dictionary@ data) {
		name = dgets(data, "name", "monster");
		health = dgetn(data, "health", 10);
		if (!data.get("position", position)) position = vector(0, 0, 0);
	}
	// Called when a monster is saved.
	dictionary@ opCast() {
		return {{"name", name}, {"health", health}, {"position", position}};
	}
}

void main() {
	monster@[] monsters;
	monsters.insert_last(monster("wolf", 30, vector(4, 0, 0)));
	monsters.insert_last(monster("bear", 80, vector(12, 3, 0)));
	dictionary data;
	data["monsters"] = monsters;

	dictionary@ loaded = deserialize(data.serialize());
	monster@[]@ result;
	if (!loaded.get("monsters", @result)) {
		alert("Error", "There are no monsters in the data.");
		return;
	}
	for (uint i = 0; i < result.length(); i++)
		alert(result[i].name, result[i].health + " health at " + result[i].position.x + ", " + result[i].position.y);
}
```

A few things to know:

* If one of the two parts is missing or has a slightly different declaration, objects of this class are left out like any other value that isn't supported.
* The type of the array must be the same when you save and when you load. An array of handles, `monster@[]`, can't be read as `monster[]`.
* Unlike with auto_serializable, each object is saved separately. If two monsters refer to the same target, each of them will have its own copy of the target after loading. Save an identifier, such as the position of the target in an array, and find the object again after loading.
* Never make two objects contain each other in their data, for example a room that saves its monsters and a monster that saves its room. Each of them would save the other again and again. NVGT stops at 128 levels, and you obtain a file full of useless copies.

## New versions of your game

After you release your game, players have files that were made by the old version. Most changes are easy to deal with: when you add a value, old files don't contain it, and the default value is used. When you stop using a value, it is just ignored.

It is more difficult when the meaning of a value changes. Suppose that version 1 stored the distance in steps, and that version 2 stores it in meters. For this, put a version number in the file, and convert old data right after loading it, so that the rest of the game only knows the current format.

```NVGT
#include "dget.nvgt"

const int SAVE_VERSION = 3;

// Returns false if the data comes from a version of the game that is newer than this one.
bool upgrade(dictionary@ data) {
	int version = dgetn(data, "version", 1);
	if (version > SAVE_VERSION) return false;
	if (version < 2) {
		// Version 2 counts in meters instead of steps.
		data["distance"] = dgetn(data, "distance") * 0.75;
	}
	if (version < 3) {
		// Version 3 allows several weapons instead of one.
		string[] weapons = {dgets(data, "weapon", "fists")};
		data["weapons"] = weapons;
		data.delete("weapon");
	}
	data["version"] = SAVE_VERSION;
	return true;
}

void main() {
	dictionary old_data = {{"version", 1}, {"distance", 200}, {"weapon", "axe"}};
	if (!upgrade(old_data)) {
		alert("Error", "This game was saved with a newer version. Please update your game.");
		return;
	}
	double distance = dgetn(old_data, "distance");
	string[] weapons = dgetsl(old_data, "weapons");
	alert("After the conversion", distance + " meters, weapons: " + join(weapons, ", ")); // Displays 150 meters, weapons: axe.
}
```

Each step converts from one version to the next, so a very old file goes through all of them. Never change a step once it has been released. Keep a few files of each version of your game, and try to load them before each release.

## JSON, for data that people or other programs read

JSON is a text format. It is a good choice if you want to edit the data by hand, for example to describe levels, or to exchange it with a website or a program written in another language. For saved games, dictionaries are more convenient, because JSON has no vectors and doesn't know your classes.

Fill in a json_object or a json_array, then call its stringify method. Its argument is the number of spaces of indentation. Without it, everything is on one line.

```NVGT
void main() {
	json_object level = {{"name", "The forest"}, {"width", 100}};
	json_array enemies = {"wolf", "bear"};
	level["enemies"] = enemies;
	file_put_contents("level.json", level.stringify(4));

	try {
		json_object@ loaded = parse_json(file_get_contents("level.json"));
		string name = loaded["name"];
		int width = loaded["width"];
		bool night = loaded.get("night", false); // A default value, since there is no night in the file.
		alert(name, width + " wide, " + (night ? "at night" : "during the day"));
		json_array@ names = loaded.get_array("enemies");
		if (@names != null) {
			for (uint i = 0; i < names.length(); i++) alert("Enemy " + (i + 1), names[i]);
		}
	} catch {
		alert("The level can't be loaded", get_exception_info());
	}
	file_delete("level.json");
}
```

The try block is necessary with files that people edit. The parse_json function throws an exception if there is a mistake in the text, and so does the conversion of a value that is missing or of the wrong type, such as `int width = loaded["width"];` if the file has no width.

## Settings

For the options of a game, such as the volume or the speed of the speech, the settings.nvgt include does nearly everything for you. It chooses the directory, creates the file and writes each change immediately.

```NVGT
#include "settings.nvgt"

void main() {
	settings config;
	// The company, the product, and false to use the directory made for this and not the current one.
	if (!config.setup("My Company", "My Game", false)) {
		alert("Error", "The settings can't be loaded.");
		return;
	}
	double volume = config.read_number("volume", 80); // 80 is the default value.
	bool music = config.read_bool("music", true);
	string name = config.read_string("name", "Player");
	alert("Settings", name + ", volume " + volume + ", music " + (music ? "on" : "off"));
	config.write_number("volume", volume - 5);
	config.write_bool("music", !music);
	config.write_string("name", "Alex");
	alert("Saved", "Run this program again to see the new values.");
	config.close();
}
```

The settings are stored in a file in the INI format by default. The setup method has a fourth argument, which can be "json" or "nvgt" instead. In BGT, the settings class used the Windows registry, and its last argument was not a path but told whether the settings were for all users.

If you need several sections, or if you want to read an INI file that comes from elsewhere, use the ini.nvgt include directly:

```NVGT
#include "ini.nvgt"

void main() {
	ini config;
	config.create_section("audio"); // A section must exist before you write in it.
	config.create_section("keys");
	config.set_double("audio", "volume", 80);
	config.set_bool("audio", "music", true);
	config.set_string("keys", "jump", "space");
	if (!config.save("config.ini")) alert("Error", config.get_error_text());

	ini loaded;
	if (!loaded.load("config.ini")) {
		int line = loaded.get_error_line();
		alert("Error on line " + line, loaded.get_error_text());
		return;
	}
	alert("Volume", loaded.get_double("audio", "volume", 100)); // Displays 80.
	alert("Jump key", loaded.get_string("keys", "jump", "up")); // Displays space.
	alert("Crouch key", loaded.get_string("keys", "crouch", "down")); // Not in the file, so this displays down.
	file_delete("config.ini");
}
```

The first argument of each method is the name of the section. The file that this creates looks like this:

```
[audio]
volume=80
music=1

[keys]
jump=space
```

## Your own binary format

With a datastream, you decide what each byte means. The result is as small as possible, which can be useful for the messages of an online game or for big maps. But there are no names any more: the values must be read in exactly the same order and with the same types as they were written, and each change of the format makes the old files unreadable unless you take care of it. Prefer dictionaries when size doesn't matter.

```NVGT
void main() {
	// A map where each tile is a number from 0 to 255.
	uint8[] tiles = {0, 0, 1, 1, 2, 0};
	file output;
	if (!output.open("map.bin", "wb")) {
		alert("Error", "The map can't be written.");
		return;
	}
	output.write("MAP1"); // Lets us recognize the file, and its version.
	output.write_uint(tiles.length());
	for (uint i = 0; i < tiles.length(); i++) output.write_uint8(tiles[i]);
	output.close();

	file input;
	if (!input.open("map.bin", "rb")) return;
	if (input.read(4) != "MAP1") {
		alert("Error", "This is not a map.");
		return;
	}
	uint count = input.read_uint();
	if (count > 100000) { // Never trust a size that comes from a file.
		alert("Error", "This map is damaged.");
		return;
	}
	uint8[] loaded;
	for (uint i = 0; i < count; i++) loaded.insert_last(input.read_uint8());
	if (input.fail) alert("Error", "The end of the map is missing.");
	else alert("The map is loaded", loaded.length() + " tiles, and the third one is " + loaded[2]); // Displays 6 tiles, and the third one is 1.
	input.close();
	file_delete("map.bin");
}
```

The fail property becomes true if one of the reads could not be done, so a single check at the end is enough. The Streams section of the reference describes all the types that can be written.

## Preventing players from modifying their games

A string returned by serialize is not encrypted. With a suitable editor, a player can find the number of coins and change it. You can encrypt it with string_aes_encrypt before you write it, as below, or with string_encrypt_authenticated, which also detects modifications:

```NVGT
const string SAVE_KEY = "replace this with a long random text";

string save_to_text(dictionary@ data) {
	return string_aes_encrypt(data.serialize(), SAVE_KEY);
}

dictionary@ load_from_text(const string&in text) {
	try {
		dictionary@ data = deserialize(string_aes_decrypt(text, SAVE_KEY));
		if (!data.exists("version")) return null;
		return data;
	} catch {
		return null;
	}
}

void main() {
	dictionary data = {{"version", 1}, {"coins", 25}};
	string text = save_to_text(data);
	dictionary@ loaded = load_from_text(text);
	if (@loaded != null) {
		int coins;
		loaded.get("coins", coins);
		alert("Coins", coins); // Displays 25.
	}
	if (@load_from_text("something else") == null) alert("Another text", "This can't be loaded.");
}
```

This stops people who are only curious. It doesn't stop somebody who really wants to cheat, because the key is inside your game and can be extracted from it. Nor does it prove that the file was not modified, so keep the same checks as before after you decrypt it. For a game that is played alone, this is enough: the player who cheats only spoils their own game. For scores that are compared online, or for an online game, the server must keep the data and check what it receives. The Pack Files and Security Tutorial says more about this.

## A complete example

This small game puts everything together. The player digs for treasures, and can close the game at any time and continue later. Press space to dig, I to hear the inventory, S to save, and Escape to save and quit.

```NVGT
#include "dget.nvgt"
#include "speech.nvgt"

const int SAVE_VERSION = 1;
const string[] TREASURES = {"an old coin", "a ring", "a rusty key", "a pearl"};

class game_state {
	int depth;
	string[] inventory;
	game_state() {
		depth = 0;
	}
	game_state(dictionary@ data) {
		depth = dgetn(data, "depth", 0);
		if (depth < 0) depth = 0; // Don't accept impossible values.
		inventory = dgetsl(data, "inventory");
	}
	dictionary@ opCast() {
		return {{"depth", depth}, {"inventory", inventory}};
	}
}

bool save_game(game_state@ state, const string&in filename) {
	dictionary data;
	data["version"] = SAVE_VERSION;
	data["state"] = @state;
	string temporary = filename + ".tmp";
	if (!file_put_contents(temporary, data.serialize())) return false;
	if (file_exists(filename) and !file_delete(filename)) return false;
	return file_move(temporary, filename);
}

// Returns null if there is no game to load. The error is empty if this is simply because no game was saved yet.
game_state@ load_game(const string&in filename, string&out error) {
	error = "";
	if (!file_exists(filename) and file_exists(filename + ".tmp")) file_move(filename + ".tmp", filename);
	if (!file_exists(filename)) return null;
	try {
		dictionary@ data = deserialize(file_get_contents(filename));
		if (dgetn(data, "version", 0) > SAVE_VERSION) {
			error = "This game was saved with a newer version of the program.";
			return null;
		}
		game_state@ state;
		if (data.get("state", @state)) return state;
	} catch {}
	error = "The saved game is damaged.";
	return null;
}

void dig(game_state@ state) {
	state.depth++;
	string message = "You are at " + state.depth + " meters.";
	if (random(1, 4) == 1) {
		string treasure = TREASURES[random(0, TREASURES.length() - 1)];
		state.inventory.insert_last(treasure);
		message += " You find " + treasure + "!";
	}
	speak(message);
}

void main() {
	string filename = get_preferences_path("My Company", "Treasure Digger") + "game.sav";
	string error;
	game_state@ state = load_game(filename, error);
	if (!error.empty()) {
		// Don't overwrite a file that could perhaps be repaired without asking.
		if (question("Error", error + " Do you want to start a new game? The saved one will be lost.") != 1) return;
	}
	show_window("Treasure Digger");
	if (@state == null) {
		@state = game_state();
		speak("Welcome! Press space to dig.");
	} else speak("Welcome back! You are at " + state.depth + " meters.");
	while (true) {
		wait(5);
		if (key_pressed(KEY_SPACE)) dig(state);
		if (key_pressed(KEY_I)) {
			if (state.inventory.empty()) speak("You have not found anything yet.");
			else speak("You have " + join(state.inventory, ", ") + ".");
		}
		if (key_pressed(KEY_S)) speak(save_game(state, filename) ? "Game saved." : "The game could not be saved.");
		if (key_pressed(KEY_ESCAPE)) {
			if (save_game(state, filename)) break;
			if (question("Error", "The game could not be saved. Do you want to quit anyway?") == 1) break;
		}
	}
}
```

Here are some ideas to go further:

* Add the date of the last save, and speak it when the game starts.
* Let the player have several games, with one file for each. The find_files function gives you the list.
* Save automatically every few minutes with a timer.

## Which one should you choose?

* A dictionary with serialize: for saved games, and more generally for data that only your game reads.
* JSON: for data that you edit by hand or exchange with other programs.
* The settings include: for the options of a game.
* The ini include: for simple text files with sections.
* A datastream: when size matters, or to read a format defined by somebody else.

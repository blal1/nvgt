# Saved Games (save_game.nvgt)
This include provides the `save_game` class, which stores dictionaries in named slots. It takes care of what is easy to get wrong when writing saves by hand:

* If the computer loses power while the game is being saved, the previous save still exists.
* A damaged file is recognized instead of loading nonsense, and the save before it is used.
* Every save knows the version of its format, so that a new version of the game can convert old saves.

The Serialization Tutorial explains the ideas behind this.

## Example
```NVGT
#include "save_game.nvgt"

// Version 2 of this game introduced gold.
bool add_gold(dictionary@ data) {
	data.set("gold", 100);
	return true;
}

void main() {
	save_game saves("example saves", 2);
	saves.set_migration(1, add_gold);
	dictionary player = {{"health", 80}, {"gold", 25}};
	if (!saves.save("slot 1", player, {{"level", "The harbour"}})) {
		alert("Error", "The game could not be saved.");
		return;
	}
	string[]@ slots = saves.list();
	for (uint i = 0; i < slots.length(); i++) {
		save_game_slot@ slot = saves.get_slot(slots[i]);
		if (@slot != null) alert(slot.name, string(slot.info["level"]) + ", saved in " + slot.time.year);
	}
	dictionary@ loaded = saves.load("slot 1");
	if (@loaded == null) alert("Error", "The game could not be loaded, error " + saves.error);
	else if (saves.used_backup) alert("Warning", "The latest save was damaged, so the one before it was loaded.");
	saves.remove("slot 1");
}
```

## save_game
`save_game(const string&in folder, uint version = 1, const string&in key = "");`

### Arguments:
* const string&in folder: where the files are, usually a folder within `DIRECTORY_PREFERENCES`. It is created with the first save.
* uint version = 1: the version of your data. Increase it when a new version of the game stores something differently.
* const string&in key = "": if this isn't empty, saves are encrypted with `string_encrypt_authenticated`. This takes a moment on purpose, so avoid saving in the middle of the action.

### Methods
* `bool save(const string&in slot, dictionary@ data, dictionary@ info = null);` Saves data in a slot. `info` holds what you want to show in a list of saves, such as the name of the level.
* `dictionary@ load(const string&in slot);` Returns the data after converting it to the present version, or null on failure.
* `save_game_slot@ get_slot(const string&in slot);` Returns information about a save, or null on failure.
* `string[]@ list();` Returns the names of all slots in alphabetical order.
* `bool exists(const string&in slot);` Returns true if the slot contains a save, which could still be damaged.
* `bool remove(const string&in slot);` Deletes a save and its backup.
* `bool is_valid_slot(const string&in slot) const;` Returns true if a name can be used. Slots have up to 100 characters, which can be the letters a to z, digits, spaces, underscores and hyphens, but no space at the beginning or end. Names that Windows reserves, such as con or com1, are refused as well. It is therefore safe to let the player choose a name.
* `void set_migration(uint from, save_game_migration@ migration);` Sets the function that converts data of version `from` to the version after it. When an old save is loaded, all functions that it needs are called one after the other. A version without a function is taken as compatible.

### Properties
* `save_game_error error` (read-only): the result of the last call that used a slot.
* `bool used_backup` (read-only): true if the last call to `load` or `get_slot` had to use the previous save.
* `uint version` (read-only): the version given to the constructor.
* `string folder`, `string key`, `string extension`: can be changed later. `folder` must then end with a slash, which the constructor adds by itself. `extension` is `".sav"` by default.

## save_game_slot
* `string name`: the name of the slot.
* `uint version`: the version of the data in the file.
* `datetime time`: when it was saved, in UTC.
* `dictionary@ info`: what was passed to `save`, or an empty dictionary.

## save_game_migration
`funcdef bool save_game_migration(dictionary@ data);`

Changes the dictionary and returns true, or returns false if the data can't be converted.

## save_game_error
* `SAVE_GAME_OK`: success.
* `SAVE_GAME_BAD_SLOT`: the name of the slot isn't valid.
* `SAVE_GAME_NOT_FOUND`: there is no such save.
* `SAVE_GAME_DAMAGED`: neither the save nor its backup is intact.
* `SAVE_GAME_WRONG_KEY`: the save is intact, but was encrypted with another key.
* `SAVE_GAME_TOO_NEW`: the save was made by a newer version of the game.
* `SAVE_GAME_MIGRATION_FAILED`: a migration returned false.
* `SAVE_GAME_WRITE_FAILED`: the files could not be written, moved or deleted.

## Remarks
The dictionary can contain everything that `dictionary::serialize` supports.

Each slot consists of the file itself and, from the second time it is saved, a `.bak` file with the save before it. A save that is intact but too new or encrypted with another key is never replaced by its backup when loading, and it becomes the backup when the slot is saved again.

For programs that need to recognize the files: each begins with the constant `save_game_header`, which is `NVGTSAVE1` and a line feed. The SHA-256 checksum of the rest follows as 64 hexadecimal digits, and then the data.

The checksum detects damage, not cheating. Use a key if players shouldn't be able to edit their saves easily.

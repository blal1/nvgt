# Data Files and Databases

## About this page
In your first game, everything is written in the script: the sword does 12 damage, the first level is 40 meters long, and the goblin says "Give me your gold!" For three items and one level, that is fine. For a hundred items and thirty levels it isn't. You search for numbers between functions, a friend who wants to design levels has to learn programming, and each small change needs a new version of the program.

The answer is to separate the two things. The script contains the rules, such as "a weapon takes health from an enemy". The contents, such as the list of weapons, are in data files. This page shows how to describe items and levels in JSON, TOML and INI, how to load them safely, how to use the compact format MessagePack, and how to keep players in an SQLite database.

You should know classes, arrays and dictionaries. The programs print their results in the console. Those that need a data file have its contents inside the script, so that you can run them without preparing anything.

For saved games, read the Serialization Tutorial and the page about save_game.nvgt too. A saved game is written and read by the program alone, and there are easier ways for that than designing a file format.

## JSON

### What it looks like
JSON is a text format that nearly every programming language and website can read. A sword could look like this:

```
{
	"name": "Rusty sword",
	"damage": 12,
	"weight": 3.5,
	"magic": false,
	"sounds": ["swing1.ogg", "swing2.ogg"]
}
```

An object stands in braces and contains names with values. An array stands in square brackets and contains values in a certain order. A value is a text in quotes, a number, `true`, `false`, `null`, or again an object or an array. This is the whole format.

Three rules cause nearly all mistakes: names are always in double quotes, there is a comma between two entries but none after the last, and there are no comments.

### Reading it
```nvgt
#pragma console

void main() {
	string text = """{
		"name": "Rusty sword",
		"damage": 12,
		"weight": 3.5,
		"sounds": ["swing1.ogg", "swing2.ogg"]
	}""";
	json_object@ sword = parse_json(text);
	string name = sword["name"];
	int damage = sword["damage"];
	println(name + " does " + damage + " damage.");

	int price = sword.get("price", 10); // There is no price, so we get 10.
	println("It costs " + price + ".");

	json_array@ sounds = sword.get_array("sounds");
	for (uint i = 0; i < sounds.length(); i++) {
		string filename = sounds[i];
		println("Sound: " + filename);
	}
}
```

The text between two groups of three quotes is a long string that may contain line breaks and quotes. We use it here in place of a file. For a real file, write `parse_json(file_get_contents("sword.json"))`.

`parse_json` returns a `var`, a type that can hold anything. By assigning it to a handle of `json_object`, we say that we expect an object. The same happens with the single values: `int damage = sword["damage"];` takes the number out of its box.

The method `get` has a second argument for the value to use if the name is missing. This is more than a convenience. If you add a price to all new items next month, your old files continue to work.

### What can go wrong
A data file is written by people, and people forget commas. If the text isn't valid JSON, `parse_json` throws an exception. If you don't catch it, the player sees an error about line 1 of your script, which helps nobody.

Then there are files that are valid but wrong: the damage is missing, or it is the text "twelve", or it is minus five. A file like this loads without a complaint, and an hour later somebody reports that the goblin gains health when you hit him.

So check a file completely while loading it, and when something is wrong, say where. Don't stop at the first problem. A designer who has made five mistakes wants to hear about five mistakes, not start the game five times.

### Loading a list of items
This program loads three items, two of which have problems.

```nvgt
#pragma console

class item_type {
	string id;
	string name;
	int damage;
	double weight;
}

class item_list {
	item_type@[] items;
	string[] errors;

	bool load(const string&in text) {
		items.resize(0);
		errors.resize(0);
		json_object@ root;
		try {
			@root = parse_json(text);
		} catch {
			errors.insert_last("This is not valid JSON: " + get_exception_info());
			return false;
		}
		if (@root == null) {
			errors.insert_last("The file must contain an object in braces.");
			return false;
		}
		string[]@ ids = root.get_keys();
		for (uint i = 0; i < ids.length(); i++) {
			if (!root.is_object(ids[i])) {
				errors.insert_last(ids[i] + " must be an object in braces.");
				continue;
			}
			json_object@ data = root.get_object(ids[i]);
			item_type item;
			item.id = ids[i];
			item.name = get_text(data, ids[i], "name");
			item.damage = int(get_number(data, ids[i], "damage", 0, 1000));
			item.weight = get_number(data, ids[i], "weight", 0, 200, 1); // The last argument makes it optional.
			items.insert_last(item);
		}
		if (errors.length() > 0) items.resize(0); // Don't work with half a list.
		return errors.length() == 0;
	}

	item_type@ find(const string&in id) {
		for (uint i = 0; i < items.length(); i++) {
			if (items[i].id == id) return items[i];
		}
		return null;
	}

	private string get_text(json_object@ data, const string&in id, const string&in key) {
		var@ value = data.get(key);
		if (@value == null or !value.is_string or string(value).is_empty()) {
			errors.insert_last(id + ": " + key + " is missing or not a text.");
			return "";
		}
		return value;
	}
	private double get_number(json_object@ data, const string&in id, const string&in key, double lowest, double highest, var@ default_value = null) {
		var@ value = data.get(key, default_value);
		if (@value == null or !value.is_numeric or value.is_string or value.is_boolean) {
			errors.insert_last(id + ": " + key + " is missing or not a number.");
			return lowest;
		}
		double number = value;
		if (number < lowest or number > highest) errors.insert_last(id + ": " + key + " is " + number + ", but it must be from " + lowest + " to " + highest + ".");
		return number;
	}
}

void main() {
	item_list list;
	string text = """{
		"dagger": {"name": "Dagger", "damage": 5, "weight": 0.5},
		"club": {"name": "Club", "damage": -8},
		"axe": {"name": "Axe", "damage": "twelve"}
	}""";
	if (!list.load(text)) {
		println("The items could not be loaded.");
		for (uint i = 0; i < list.errors.length(); i++) println(list.errors[i]);
	}
	text = text.replace("-8", "8").replace("\"twelve\"", "12");
	if (list.load(text)) {
		println(list.items.length() + " items loaded.");
		item_type@ club = list.find("club");
		println(club.name + ": " + club.damage + " damage, " + club.weight + " kilograms.");
	}
	list.load("{\"dagger\": {\"name\": \"Dagger\",}}");
	println(list.errors[0]);
}
```

Let's look at the decisions in this class.

Each item has an `id`, such as "club", besides its name. The id is for the program and never changes. The name is for the player and can be corrected or translated. Saved games and levels should always store the id. If you store the name, your saves break on the day you rename the club to "Heavy club".

The JSON data is copied into objects of the class `item_type`. You could keep the `json_object` and read `data["damage"]` during a fight. But then a misspelled name would show up in the middle of the game, rather than at the start. After loading, the rest of your script works with normal properties, and doesn't need to know that JSON exists. If you change to another format one day, only this class changes.

The checks are in two small functions, so each new property costs one line. The range from 0 to 1000 is a rule of your game. Choose it generously, but choose one.

If there was any error, the list is empty and `load` returns false. In the finished game, you show a message and stop. While you develop, you can print all errors and fix them at once.

### A level
A level is a larger object with lists in it. Here is one for a side scroller:

```nvgt
#pragma console

class level_object {
	string type;
	int position;
	int width;
}

class level {
	string title;
	int length;
	level_object[] objects;

	// Throws an exception with an explanation if something is wrong.
	void load(const string&in text) {
		json_object@ root = parse_json(text);
		if (@root == null) throw("The file must contain an object in braces.");
		title = root.get("title", "Untitled");
		length = root.get("length", 0);
		if (length < 1) throw("The level needs a length above 0.");
		string[] known = {"hole", "ladder", "enemy", "coin"};
		json_array@ list = root.get_array("objects");
		if (@list == null) return; // An empty level is allowed.
		for (uint i = 0; i < list.length(); i++) {
			json_object@ data = list.get_object(i);
			string where = "Object " + (i + 1) + ": ";
			if (@data == null) throw(where + "it must be an object in braces.");
			level_object o;
			o.type = data.get("type", "");
			o.position = data.get("at", -1);
			o.width = data.get("width", 1);
			if (known.find(o.type) < 0) throw(where + "unknown type \"" + o.type + "\".");
			if (o.position < 0 or o.position + o.width > length) throw(where + "it is outside of the level.");
			objects.insert_last(o);
		}
	}

	level_object@ object_at(int position) {
		for (uint i = 0; i < objects.length(); i++) {
			if (position >= objects[i].position and position < objects[i].position + objects[i].width) return objects[i];
		}
		return null;
	}
}

void main() {
	string text = """{
		"title": "Over the roofs",
		"length": 20,
		"objects": [
			{"type": "coin", "at": 4},
			{"type": "hole", "at": 8, "width": 3},
			{"type": "enemy", "at": 15}
		]
	}""";
	level l;
	try {
		l.load(text);
	} catch {
		println("The level can't be loaded. " + get_exception_info());
		return;
	}
	println(l.title + ", " + l.length + " meters.");
	for (int x = 0; x < l.length; x++) {
		level_object@ o = l.object_at(x);
		if (@o != null) println("Meter " + x + ": " + o.type);
	}
	level broken;
	try {
		broken.load(text.replace("\"at\": 15", "\"at\": 50"));
	} catch {
		println("The second level can't be loaded. " + get_exception_info());
	}
}
```

This class uses the other style of reporting an error: it calls `throw`, and the caller catches the exception. It reports only the first mistake, but the code is shorter. `throw` leaves `load` from any depth, and the same `catch` also gets the errors of `parse_json`. For small files this is a good choice.

The positions and widths are in meters, the unit of the player, and not in milliseconds or steps. Data files should use the units in which a person thinks.

### Where the files are
While you develop, the data files are in a folder beside your script, for example `data/items.json`. When you publish the game, you have three possibilities:

* Leave them as files, and list them with `#pragma asset`. Players can change them. For a game with levels made by its community, that is what you want.
* Put them into the same pack as the sounds. Then `pack_file` opens them: `get_file` returns a datastream, and its method `read` the text.
* Use `file_get_contents` while developing and the pack in the finished game. Write a function `load_text(filename)` that decides this, and call it everywhere. You then have one place to change.

### Writing JSON
To write, build an object and call `stringify`:

```nvgt
#pragma console

void main() {
	json_object level;
	level["title"] = "Made in the editor";
	level["length"] = 12;
	json_array objects;
	json_object coin;
	coin["type"] = "coin";
	coin["at"] = 4;
	objects.add(coin);
	level["objects"] = objects;
	println(level.stringify(1));
	println(level.stringify());
}
```

The first call indents the lines, which is good for files that a person reads. The second writes everything in one line, which is shorter. The names of an object come out in alphabetical order, whatever order you added them in. If the order matters, use an array.

If you write a level editor, load the file that you just wrote with the same class that the game uses. If it reports an error, your editor has a bug, and you know it before your players do.

If you prefer an object that loads and saves files itself, and that returns false instead of throwing an exception, look at the class `json` in json.nvgt.

## TOML

### For files that people write
JSON is a good format for programs, but not a friendly one for people. A designer who balances a game wants to write a remark such as "was 40, too hard", and has no patience for braces. TOML is made for this:

```
# Balance of the game. Change the numbers and start the game again.
title = "Cave of Echoes"

[player]
health = 100
speed = 2.5  # Meters per second. Was 3, players ran past everything.

[bat]
health = 5
sounds = ["bat1.ogg", "bat2.ogg"]

[boss.phase1]
health = 300
```

A line contains a name, an equal sign and a value. Texts are in quotes. A name in square brackets begins a section. Everything after a number sign is a comment. With a screen reader, such a file is also more pleasant to read than JSON, since every line stands for itself.

The include toml.nvgt reads it:

```nvgt
#pragma console
#include "toml.nvgt"

class balance {
	toml file;
	string[] errors;

	double number(const string&in section, const string&in key, double lowest, double highest) {
		var@ value = file.get(section, key);
		if (@value == null or value.is_string or value.is_boolean or !value.is_numeric) {
			errors.insert_last("[" + section + "] needs a number called " + key + ".");
			return lowest;
		}
		double result = value;
		if (result < lowest or result > highest) errors.insert_last("[" + section + "] " + key + " must be from " + lowest + " to " + highest + ".");
		return result;
	}
}

void main() {
	balance b;
	b.file.loads("""
# Balance of the game.
title = "Cave of Echoes"
[player]
health = 100
speed = 2.5  # Meters per second.
[bat]
helth = 5
sounds = ["bat1.ogg", "bat2.ogg"]
""");
	string title = b.file.get("", "title", "Untitled");
	println(title);
	println("Player: " + b.number("player", "health", 1, 1000) + " health, speed " + b.number("player", "speed", 0.1, 10));
	b.number("bat", "health", 1, 1000);
	json_array@ sounds = b.file.get("bat", "sounds");
	if (@sounds != null) println("The bat has " + sounds.length() + " sounds.");
	for (uint i = 0; i < b.errors.length(); i++) println("Error: " + b.errors[i]);
}
```

The file contains a typing mistake, "helth", and the program finds it, because it asks for a number that isn't there.

This check is necessary. The include doesn't report lines that it can't understand; it leaves them out. `loads` returns true for any text, and `load` only returns false if the file can't be opened. So a missing quote means a missing value. Ask for every value that your game needs when it starts, and not only when the bat appears.

The include reads the part of TOML that a game needs: texts, numbers, true and false, arrays, and sections with points in their names. Dates, tables in braces, double square brackets and texts over several lines are not supported. If you save a file with the include, the comments are gone. So use TOML for files that people write and the game reads, and something else for files that the game writes.

## INI
INI is the oldest of these formats, and is used for settings that a player may edit. It looks like TOML without quotes, and all values are simply text.

If your game only has to remember its volume and its key bindings, use the `settings` object in settings.nvgt. It writes an INI file into the right folder for you. Use the `ini` class itself if the file has sections, or if you want to choose its place.

```nvgt
#pragma console
#include "ini.nvgt"

void main() {
	string filename = "example_options.ini";
	ini options;
	options.create_section("audio");
	options.set_double("audio", "music", 70);
	options.set_bool("audio", "footsteps", true);
	options.create_section("keys");
	options.set_double("keys", "jump", KEY_SPACE);
	if (!options.save_robust(filename)) println(options.get_error_text());

	ini loaded;
	if (!loaded.load(filename)) {
		// Ask for the line first, because get_error_text forgets the error.
		int line = loaded.get_error_line();
		println("Line " + line + ": " + loaded.get_error_text());
	}
	double music = clamp(loaded.get_double("audio", "music", 100), 0, 100);
	double effects = clamp(loaded.get_double("audio", "effects", 100), 0, 100);
	int jump = int(loaded.get_double("keys", "jump", KEY_SPACE));
	println("Music " + music + ", effects " + effects + ", jump key " + get_key_name(jump) + ".");
	file_delete(filename);
}
```

Every section must be created before you put something into it. The third argument of the reading methods is the default value, and `clamp` takes care of a player who writes 5000 as the volume.

`save_robust` first writes a second file and then exchanges the two, so that a power failure at the wrong moment doesn't leave the player with half a file.

## MessagePack

### When text is too long
A JSON file repeats every name in every entry, and writes numbers as text. For a file with 50 items, that doesn't matter at all. For a message that your server sends to a hundred players ten times per second, it does.

MessagePack stores the same kinds of values, but as bytes that only programs can read. The include msgpack.nvgt implements it. Other languages have libraries for it, so a server in another language can take part.

```nvgt
#pragma console
#include "msgpack.nvgt"

// Turns the state of a player into a message.
string pack_player(int id, float x, float y, const string&in action) {
	mp_map m;
	m.set("id", id);
	m.set("x", x);
	m.set("y", y);
	m.set("a", action);
	return mp_dumps(mp_value(m));
}

// Reads a message. Returns false if it is damaged or not what we expect.
bool unpack_player(const string&in data, int&out id, float&out x, float&out y, string&out action) {
	mp_value@ v = mp_loads(data);
	if (@v == null) return false;
	mp_map@ m = v.get_map(false);
	if (@m == null) return false;
	return m.get("id", id) and m.get("x", x) and m.get("y", y) and m.get("a", action);
}

void main() {
	string message = pack_player(17, 4.5, 20, "jump");
	json_object j;
	j["id"] = 17;
	j["x"] = 4.5;
	j["y"] = 20;
	j["a"] = "jump";
	println("MessagePack: " + message.length() + " bytes, JSON: " + j.stringify().length() + " bytes.");
	int id;
	float x, y;
	string action;
	if (unpack_player(message, id, x, y, action)) println("Player " + id + " at " + x + ", " + y + ": " + action);
	if (!unpack_player(message.substr(0, 9), id, x, y, action)) println("A message that was cut off is refused.");
	if (!unpack_player("hello", id, x, y, action)) println("So is a message that is something else.");
}
```

Everything that comes from the network can be wrong, either through an error or because somebody is trying to break your server. `mp_loads` returns null for damaged data and never throws an exception because of it, and the `get` methods return false if a value is missing or has the wrong type. So one chain of `and` is a complete check of the form. Whether the player may be at this place is a question that your server must ask in addition.

If both sides of the connection are NVGT programs, `dictionary.serialize` is an alternative that needs no include.

## SQLite

### When a file isn't enough
A file is read and written as a whole. This is right for a saved game or a level. Now imagine a server with 20,000 player accounts in one JSON file. To change the gold of one player, you must write all 20,000 of them. If the power fails during this, all are lost. To find the ten best players, you must load everybody.

A database solves these problems. SQLite is a database that needs no server program. It is a library that keeps everything in one file, and it is used in phones and browsers all over the world. In NVGT it is a plugin, so your script needs the line `#pragma plugin nvgt_sqlite`.

You talk to a database in a language called SQL. Four commands do most of the work: `INSERT` adds a row, `SELECT` reads rows, `UPDATE` changes them and `DELETE` removes them.

### A first table
A table has columns with fixed names and any number of rows.

```nvgt
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	if (db.open(":memory:") != SQLITE_OK) {
		println("The database can't be opened: " + db.get_last_error_text());
		return;
	}
	db.execute("CREATE TABLE scores (name TEXT NOT NULL, points INTEGER NOT NULL)");
	db.execute("INSERT INTO scores VALUES ('Ana', 120), ('Bo', 300), ('Cem', 210)");
	db.execute("UPDATE scores SET points = points + 100 WHERE name = 'Ana'");

	sqlite3statement@ query = db.prepare("SELECT name, points FROM scores ORDER BY points DESC LIMIT 2");
	while (query.step() == SQLITE_ROW) {
		println(query.column_text(0) + ": " + query.column_int(1));
	}
}
```

The name `:memory:` creates a database that exists only while the program runs. It is ideal for experiments and tests. With a normal file name, the file is created if it doesn't exist.

`execute` runs a command that returns nothing. For questions, `prepare` creates a statement. Each call of `step` moves to the next row and returns `SQLITE_ROW`, until there are no more rows and it returns `SQLITE_DONE`. The `column_` methods read the values of the present row, and count the columns from 0.

Notice who does the work. We didn't write a loop to find the best two players. We said what we wanted, and the database found it.

### Never build SQL from texts of the player
Sooner or later you will want to write this:

```
db.execute("SELECT * FROM players WHERE name = '" + name + "'");
```

If the player is called O'Brien, the quote in the name ends the text too early, and the command is an error. And if somebody chooses the name `x' OR '1'='1`, the condition is true for every row, and they get the first account of the table. This attack is called SQL injection, and it is one of the oldest ways to break into a system.

The cure is simple. Write a question mark in the place of each value, and hand over the values separately with the `bind_` methods. The database then treats them as values, whatever they contain.

```nvgt
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	db.open(":memory:");
	db.execute("CREATE TABLE players (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, gold INTEGER NOT NULL DEFAULT 0)");

	sqlite3statement@ insert = db.prepare("INSERT INTO players (name, gold) VALUES (?, ?)");
	string[] names = {"O'Brien", "x' OR '1'='1", "O'Brien"};
	for (uint i = 0; i < names.length(); i++) {
		insert.bind_text(1, names[i]);
		insert.bind_int(2, 50);
		if (insert.step() == SQLITE_DONE) println(names[i] + " has the number " + db.last_insert_rowid + ".");
		else println(names[i] + " was refused: " + db.get_last_error_text());
		insert.reset(); // Makes the statement ready for the next round.
	}
}
```

The question marks are counted from 1, although the columns of a result are counted from 0. This is how SQLite does it, and everybody mixes it up at least once.

A prepared statement can be used many times. Between two uses, call `reset`.

The third insertion fails, because the column `name` is `UNIQUE`. Let the database protect such rules. If you first look whether the name is free and then insert it, two players who register at the same moment can both succeed.

The column `id` is an `INTEGER PRIMARY KEY`. If you leave it out when inserting, SQLite gives each row its own number. Other tables refer to a player by this number, so a player can change their name without losing anything.

### Transactions: all or nothing
A player buys a sword. Two changes are necessary: take 100 gold and add a sword. If the program stops between them, the gold is gone and there is no sword. A transaction ties them together:

* `BEGIN` starts it.
* `COMMIT` makes all changes since then permanent, in one step.
* `ROLLBACK` takes all of them back.

If the program or the computer stops before `COMMIT`, the database is found in the state before `BEGIN`.

Transactions also make many changes much faster. Without one, every `INSERT` is a transaction of its own and waits until the disk has really written it. If you add a thousand rows, put `BEGIN` before them and `COMMIT` after them.

### Migrations: when the tables change
You publish version 1 of your server. Two months later, version 2 needs a new column for the guild. The databases with all the players exist already, and must be converted without losing anything.

SQLite stores a number for this purpose in each file, `user_version`, which is 0 in a new one. Keep a list of steps. Step 1 leads from version 0 to 1, step 2 from 1 to 2, and so on. When the program starts, it carries out the steps that are missing. A new database gets all steps, one from last year only the last ones, and both have the same tables afterwards.

There is one rule: never change a step that has been published. Always add a new one.

### A complete player database
This class brings everything together: accounts with passwords, an inventory, a shop with a transaction, a high score list and migrations. You can use it as a beginning for your own.

```nvgt
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

class player_database {
	private sqlite3 db;
	string error;

	bool open(const string&in filename) {
		error = "";
		if (db.open(filename) != SQLITE_OK) return fail();
		db.execute("PRAGMA foreign_keys = ON");
		return migrate();
	}
	void close() { db.close(); }

	private bool fail(const string&in text = "") {
		error = text.is_empty() ? db.get_last_error_text() : text;
		return false;
	}
	private bool run(const string&in sql) { return db.execute(sql) == SQLITE_OK or fail(); }

	// The steps from an empty file to the present tables. Never change a step, only add new ones.
	private bool migrate() {
		string[] steps = {
			"""CREATE TABLE players (
				id INTEGER PRIMARY KEY,
				name TEXT NOT NULL UNIQUE COLLATE NOCASE,
				password TEXT NOT NULL,
				gold INTEGER NOT NULL DEFAULT 0 CHECK (gold >= 0),
				created INTEGER NOT NULL
			);
			CREATE TABLE items (
				player INTEGER NOT NULL REFERENCES players(id) ON DELETE CASCADE,
				item TEXT NOT NULL,
				amount INTEGER NOT NULL CHECK (amount > 0),
				PRIMARY KEY (player, item)
			);""",
			"""ALTER TABLE players ADD COLUMN points INTEGER NOT NULL DEFAULT 0;
			CREATE INDEX players_by_points ON players (points);"""
		};
		int version = 0;
		{
			sqlite3statement@ query = db.prepare("PRAGMA user_version");
			if (@query == null or query.step() != SQLITE_ROW) return fail();
			version = query.column_int(0);
		}
		if (version > int(steps.length())) return fail("This database was made by a newer version of the game.");
		for (uint i = version; i < steps.length(); i++) {
			if (!run("BEGIN IMMEDIATE")) return false;
			if (!run(steps[i]) or !run("PRAGMA user_version = " + (i + 1)) or !run("COMMIT")) {
				string reason = error;
				db.execute("ROLLBACK");
				return fail(reason);
			}
		}
		return true;
	}

	// Returns the number of the new player, or 0.
	int64 create_player(const string&in name, const string&in password, int gold) {
		if (name.length() < 2 or name.length() > 30) { fail("A name has 2 to 30 characters."); return 0; }
		if (password.length() < 8) { fail("The password needs at least 8 characters."); return 0; }
		sqlite3statement@ s = db.prepare("INSERT INTO players (name, password, gold, created) VALUES (?, ?, ?, ?)");
		if (@s == null) { fail(); return 0; }
		s.bind_text(1, name);
		s.bind_text(2, password_hash(password));
		s.bind_int(3, gold);
		s.bind_int64(4, TIME_STAMP);
		int result = s.step();
		if (result == SQLITE_DONE) return db.last_insert_rowid;
		fail(result == SQLITE_CONSTRAINT ? "This name is taken." : "");
		return 0;
	}

	// Returns the number of the player, or 0 if the name or the password is wrong.
	int64 login(const string&in name, const string&in password) {
		sqlite3statement@ s = db.prepare("SELECT id, password FROM players WHERE name = ?");
		if (@s == null) { fail(); return 0; }
		s.bind_text(1, name);
		if (s.step() == SQLITE_ROW and password_verify(password, s.column_text(1))) return s.column_int64(0);
		fail("The name or the password is wrong.");
		return 0;
	}

	int64 gold(int64 player) {
		sqlite3statement@ s = db.prepare("SELECT gold FROM players WHERE id = ?");
		if (@s == null) return 0;
		s.bind_int64(1, player);
		return s.step() == SQLITE_ROW ? s.column_int64(0) : 0;
	}

	bool buy(int64 player, const string&in item, int price) {
		if (price < 0) return fail("The price can't be negative.");
		if (!run("BEGIN IMMEDIATE")) return false;
		if (pay(player, price) and add_item(player, item) and run("COMMIT")) return true;
		string reason = error;
		db.execute("ROLLBACK");
		return fail(reason);
	}
	private bool pay(int64 player, int price) {
		sqlite3statement@ s = db.prepare("UPDATE players SET gold = gold - ? WHERE id = ? AND gold >= ?");
		if (@s == null) return fail();
		s.bind_int(1, price);
		s.bind_int64(2, player);
		s.bind_int(3, price);
		if (s.step() != SQLITE_DONE) return fail();
		return db.rows_changed == 1 or fail("Not enough gold.");
	}
	private bool add_item(int64 player, const string&in item) {
		sqlite3statement@ s = db.prepare("INSERT INTO items VALUES (?, ?, 1) ON CONFLICT (player, item) DO UPDATE SET amount = amount + 1");
		if (@s == null) return fail();
		s.bind_int64(1, player);
		s.bind_text(2, item);
		return s.step() == SQLITE_DONE or fail();
	}

	dictionary@ inventory(int64 player) {
		dictionary result;
		sqlite3statement@ s = db.prepare("SELECT item, amount FROM items WHERE player = ?");
		if (@s == null) return result;
		s.bind_int64(1, player);
		while (s.step() == SQLITE_ROW) result.set(s.column_text(0), s.column_int(1));
		return result;
	}

	bool add_points(int64 player, int points) {
		sqlite3statement@ s = db.prepare("UPDATE players SET points = points + ? WHERE id = ?");
		if (@s == null) return fail();
		s.bind_int(1, points);
		s.bind_int64(2, player);
		return s.step() == SQLITE_DONE or fail();
	}

	string[]@ best_players(int count) {
		string[] result;
		sqlite3statement@ s = db.prepare("SELECT name, points FROM players ORDER BY points DESC, name LIMIT ?");
		if (@s == null) return result;
		s.bind_int(1, count);
		while (s.step() == SQLITE_ROW) result.insert_last(s.column_text(0) + ", " + s.column_int64(1) + " points");
		return result;
	}
}

void main() {
	string filename = "example_players.db";
	player_database players;
	if (!players.open(filename)) {
		println("Error: " + players.error);
		return;
	}
	int64 ana = players.create_player("Ana", "correct horse", 150);
	int64 brien = players.create_player("O'Brien", "battery staple", 20);
	if (players.create_player("ANA", "something else", 0) == 0) println("ANA: " + players.error);
	println("Login with a wrong password: " + players.login("Ana", "12345678"));
	println("Login works: " + (players.login("ana", "correct horse") == ana));

	for (int i = 0; i < 2; i++) {
		if (players.buy(ana, "sword", 100)) println("Ana buys a sword and has " + players.gold(ana) + " gold left.");
		else println("Ana can't buy another one: " + players.error + " She still has " + players.gold(ana) + ".");
	}
	players.buy(ana, "apple", 5);
	players.buy(ana, "apple", 5);
	println("Ana has " + int(players.inventory(ana)["apple"]) + " apples.");

	players.add_points(ana, 300);
	players.add_points(brien, 450);
	string[]@ best = players.best_players(10);
	for (uint i = 0; i < best.length(); i++) println((i + 1) + ". " + best[i]);
	players.close();

	// The data is still there when the file is opened again.
	player_database again;
	if (again.open(filename)) println("Ana's gold after opening the file again: " + again.gold(ana));
	again.close();
	file_delete(filename);
}
```

It is a long listing, but its parts are small. Take them one after the other.

**The tables.** `NOT NULL`, `UNIQUE` and `CHECK` are rules that the database enforces. `CHECK (gold >= 0)` means that no mistake in your script can ever give a player negative gold. `COLLATE NOCASE` treats Ana and ANA as the same name, so nobody can pretend to be Ana. It only does this for the letters A to Z without accents. The table `items` has one row for each kind of item of each player. `ON DELETE CASCADE` removes the items if the player is deleted, provided that `PRAGMA foreign_keys` is on, which must be set each time the file is opened.

**The migrations.** The second step adds the points, which version 1 of this imaginary server didn't have, and an index. An index is like the register of a book: it makes it quick to find the players with the most points, and costs a little time with each change. Each step and its new version number are in the same transaction. If a step fails, the file stays as it was.

The query for the version is in braces of its own. The statement is released at the closing brace. A statement that is still in the middle of its rows can prevent other commands, so don't keep one longer than you need it.

**The accounts.** The password itself is never stored. `password_hash` makes a text from which the password can't be calculated, and `password_verify` checks a password against it. If somebody steals the file, they don't have the passwords, which many people use elsewhere too. Both functions take a noticeable time on purpose, to make guessing expensive. On a server with many players, call them in another thread.

`login` gives the same answer for a wrong name and a wrong password. A message such as "there is no such player" would tell a stranger which names exist.

**The shop.** `pay` doesn't first read the gold, then compare and then write. It says in one command: take the gold from this player if there is enough. `rows_changed` tells us whether a row fulfilled the condition. If anything in `buy` fails, `ROLLBACK` takes back all of it.

**The error text.** `ROLLBACK` is a command too, and would replace the last error of the database. This is why `buy` keeps the reason before calling it.

### Good to know
* A database connection belongs to one thread. If you use several threads, each opens its own.
* If two programs or connections write at the same time, one of them can get the result `SQLITE_BUSY`. Execute `PRAGMA busy_timeout = 2000` after opening to let it wait up to two seconds for its turn.
* While a statement is still in use, the file can stay open even after `close`, and Windows then refuses to delete it.
* To make a copy of a database while the server runs, don't copy the file. Execute `VACUUM INTO 'backup.db'`, which writes a complete and consistent copy. The new file must not exist yet.
* Programs such as DB Browser for SQLite open the file for you to look at. Close them before you test, since they can lock it.

If you would rather not write SQL, db_props.nvgt stores the properties of your classes in a database by itself. And if you look for a pack for your sounds, `sqlite_pack` of the same plugin is a pack in the form of a database.

## Which one should I use?
* Items, levels, dialogs, anything made with a tool or by programmers: JSON.
* Numbers for balancing, files that people write by hand and comment: TOML.
* Options of the player: `settings`, or `ini` if you need sections.
* Saved games: `save_game`, or a serialized dictionary.
* Messages over the network: MessagePack, or a serialized dictionary between NVGT programs.
* Accounts, high scores and worlds on a server, or thousands of entries that are searched: SQLite.

If you aren't sure, take JSON. You can look at it with any editor, which is worth a lot while you search for a mistake. Because only your loading class knows the format, you can change it later.

## Mistakes that are easy to make
* The data isn't checked, and a missing value shows up as a silent weapon in the third level. Check everything at the start.
* A file is saved in the folder of the program. In a normal installation on Windows, a game isn't allowed to write there. Use `DIRECTORY_PREFERENCES("your name", "your game")` for everything that the game writes. The examples on this page only use the current folder because they delete their files again.
* A file is overwritten directly. If the program stops in the middle, both the old and the new version are lost. Use `save_robust`, `save_game` or a database.
* A text with accents looks wrong. NVGT expects UTF-8, so choose this encoding in your editor.
* A list in the data and a list in the script must match, such as the types of the objects in the level. Check it while loading, as our level does with `known`.
* The player's name is part of an SQL command. Always use question marks.

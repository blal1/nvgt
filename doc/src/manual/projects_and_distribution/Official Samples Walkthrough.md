# Official Samples Walkthrough

NVGT comes with a set of small sample programs. They are found in the folder `extra/samples` of the NVGT source repository. This page explains what each one does, how it works, and what you can build from it.

## Overview

* **NVGTPlayer** plays an internet radio station.
* **cmd audio player** reads commands from a console while sound plays, using a second thread.
* **coordinate_map_example** stores the tiles of a map in the built in `coordinate_map` class.
* **map_test** describes a map as a small script, using the include `map.nvgt`.
* **dialog_sample** shows a message inside the game window.
* **log_kit_sample** writes messages to a log file.
* **timed_action sample** does something once a second.
* **tabulated_settings** is a settings dialog with several pages.
* **sqlite_pack** stores files in an encrypted database.
* **sound environment example** simulates a room with walls of different materials.

There are also six complete games. They need no sound files, and each has a page of its own in this section:

* **card_game** is a card game against the computer, see Card Game Project.
* **rhythm_game** lets you repeat drum rhythms in time, see Rhythm Game Project.
* **racing_game** is a car race with three opponents, see Racing Game Project.
* **text_adventure** is a story that you control by typing commands, see Text Adventure and Interactive Fiction Project.
* **platformer** is a side scroller with five levels, robots, moving platforms and steam pipes. It is a larger version of the game in Side Scroller Tutorial: Rooftop Run.
* **harbor** is an online world in which players walk around, talk and give each other things. This folder contains the game, its two servers and a test, see Online Game Project - The Harbor. Its readme explains how to start it.

The first five contain tests of their rules, which run without a window: `nvgt card_game.nvgt -- test`. The harbor has a test program of its own.

Some samples use includes from the folder `extra/includes`. These are not part of the includes that every script can use. The samples find them through a relative path such as `../includes/dialog.nvgt`, so keep the two folders next to each other. To use one of these includes in your own project, copy it into the folder of your script and write `#include "dialog.nvgt"`.

---

## NVGTPlayer

**Location:** `extra/samples/NVGTPlayer/player.nvgt`

The program asks for the address of an audio stream and plays it. Space pauses and continues, the up and down arrows change the volume, V reports it, M mutes, and escape quits.

### Loading a stream

```NVGT
void load_url() {
	const string url = input_box("URL", "Enter the direct URL of a stream you would like to load.", "https://nwm.streamguys1.com/ktis-fm");
	speak("Loading " + url + "...");
	if (!player.stream_url(url)) {
		alert("Error", "There was an error loading the specified URL.");
		exit();
	}
	// Set to a hopefully sane volume as declared in last_volume.
	player.volume = last_volume;
	player.play();
}
```

`stream_url` is the counterpart of `load` for sounds on the internet. It returns false if the address can't be opened, and the program then says so and quits. It needs the address of the audio itself. The web page of a radio station won't work.

The volume starts at -40 decibels, which is rather quiet. Nobody knows in advance how loud a station is, and it is better to start too low than too high.

### Reacting to keys

```NVGT
void loop() {
	wait(5);
	
	if (key_pressed(KEY_SPACE)) {
		if (player.playing) player.pause();
		else player.play();
		speak((player.playing?"Playing.":"Paused."));
	}
	if (key_repeating(KEY_UP)) change_volume(1);
	if (key_repeating(KEY_DOWN)) change_volume(-1);
	if (key_pressed(KEY_V)) speak(muted? "Muted" : "" + round(last_volume, 2));
	if (key_pressed(KEY_ESCAPE)) exit();
	if (key_pressed(KEY_M)) {
		muted = !muted;
		player.volume = muted? -100 : last_volume;
		speak(muted? "Muted." : "Unmuted.");
	}
}
```

`key_repeating` is true when a key is pressed, and again at regular intervals while it is held down. That is what you want for a volume control. For pausing and muting, `key_pressed` is the right choice, since holding the key should not switch back and forth.

### Changing the volume

```NVGT
void change_volume(float amount) {
	last_volume = clamp(last_volume + amount, -100.0, 0.0);
	muted = false;
	player.volume = last_volume;
}
```

The volume chosen by the user is kept in `last_volume`, separately from the volume of the sound. While the player is muted, the sound is at -100, but the program still knows where to go back to. `clamp` keeps the value between -100 and 0.

### How to Adapt

* Replace the input box with a menu of stations.
* Remember the last address and volume in a file.
* Turn it into a player for local files. Then you can also use the `position` property and the method `seek` to jump forward and back.

---

## Command-Line Audio Player

**Location:** `extra/samples/cmd audio player (async and console example).nvgt`

This program runs in a console. Type the path of a sound file and press Enter, and it is played. You can type another one while it is playing.

```NVGT
//I wanted to learn about threading, and specificly reading commands from a NVGT console window. So Sam wrote tis little example for me.
#pragma console
sound player;

thread_event has_command, read_command(THREAD_EVENT_MANUAL_RESET);
string command;
void read_commands() {
	while (!read_command.try_wait(5)) {
		string cmd = cin.read_line();
		if (cmd.empty()) continue;
		command = cmd;
		has_command.set();
		read_command.wait();
		read_command.reset();
	}
}

void main() {
	async<void>(read_commands);
	while (true) {
		if (has_command.try_wait(5)) { // Command available! The other thread waits for us to read it.
			parse_command(command);
			read_command.set();
		}
	}
	read_command.set(); // Other thread uses this event to know when to exit the program.
}

void parse_command(string cmd) {
	// In this case, we only play a file.
	if (!file_exists(cmd)) {
		cout << "file doesn't exist\n";
		return;
	}
	if (!player.load(cmd)) {
		cout << "not a valid audio file\n";
		return;
	}
	player.play();
}
```

### Why two threads?

`cin.read_line()` waits until the user has typed a line. A program with a single thread could do nothing else in the meantime. So the reading is done in a second thread, which `async<void>(read_commands)` starts, while the main thread stays free. In this small sample it has nothing else to do, but in a game it would run the game loop.

### How the threads take turns

Both threads use the variable `command`, and they must not do so at the same time. Two events, objects of the class `thread_event`, make sure of that:

1. The reader stores a line in `command`, sets `has_command`, and waits for `read_command`.
2. The main thread notices that `has_command` is set, processes the command, and sets `read_command`.
3. The reader wakes up, resets `read_command`, and waits for the next line.

`has_command` resets itself as soon as one thread has seen it. `read_command` was created with `THREAD_EVENT_MANUAL_RESET`, so it stays set until `reset` is called.

The program has no command for quitting. Press Ctrl+C or close the console. The last line of `main` can't be reached, because the loop above it never ends. It shows how the reader would be told to stop: if `read_command` is set while no command is being processed, the loop in `read_commands` ends.

### How to Adapt

* Add a command `quit` that leaves the loop in `main`.
* Add commands for pausing and for the volume. Split the line at the first space to separate the command from its argument.

The Concurrency Tutorial explains threads and events in detail.

---

## Coordinate Map Example

**Location:** `extra/samples/coordinate_map_example.nvgt`

A `coordinate_map` answers the question "what is at this position?" quickly, even with thousands of areas. It is built into NVGT, and is a good basis if you want to write your own map system. The sample stores one big area of grass and then asks for the tile at 0, 0, 0.

```NVGT
//Assuming a class exists called tile
class tile {
	string type;
	tile(string type) {
		this.type = type;
	}
}
coordinate_map m;
//You want to store handles to this type in your coordinate map, not direct copies of objects. Note the several extra @ characters.

int priority_counter = 0; // Usually this would be the line number being read in a map parser. It's used to control what tiles appear on top of each other.
void add_tile(int minx, int maxx, int miny, int maxy, int minz, int maxz, double rotation, string type)
{
m.add_area(minx, maxx, miny, maxy, minz, maxz, rotation, @tile(type), type, "", "", ++priority_counter, 1<<3);
}
tile@ get_tile(int x, int y, int z)
{
coordinate_map_area@ t = m.get_area(x, y, z, -1, 0, null, 1<<3);
if (@t == null) return null; // No tile here!
tile@ data;
t.primary_data.retrieve(@data);
return data;
}
void main()
{
add_tile(0, 10, 0, 10, 0, 10, 0, "grass");
tile@ r = get_tile(0, 0, 0);
if (@r == null) alert("oops", "no tile at this location");
else alert("result is ", r.type);
}
```

### What the arguments mean

`add_area` receives the borders of the area, its rotation, and then the data you want to store. The first piece of data can be a handle to any object, here a `tile`. It is followed by three strings, of which the sample uses the first for the type.

The last two arguments are the priority and the flags. Where areas overlap, the one with the higher priority is on top. The counter makes sure that this is always the area added last. The flags are bits you can use as you like. Here, `1<<3` marks tiles, and `get_area` is told to look only for areas with this flag. You could use another bit for walls or for zones, and keep them all in the same map.

### Getting your object back

`primary_data` has the type `any`, which can hold anything. `retrieve(@data)` puts the content into your handle, provided that the type is right. Otherwise the handle stays null.

### How to Adapt

* Read the areas from a text file, and use the line number as the priority.
* Give the class `tile` more properties, such as the sound of a footstep or whether it can be walked on.

---

## Map Test

**Location:** `extra/samples/map_test.nvgt`

The include `map.nvgt` offers a complete map system on top of `coordinate_map`. What is special about it is that a map is itself a small script, which can contain loops and random numbers.

```NVGT
// This is a demonstration of the high level map.nvgt include, not to be confused with coordinate_map_example.nvgt which demonstrates NVGT's builtin coordinate map.

#include "../includes/map.nvgt"

// Define a test map.
string map_code = """
	void map() {
		set_description("This is a test map");
		seed(42);
		tile(0, 30, 0, 30, 0, 0, choice({"water", "grass", "concrete"}));
	}
""";

// This shows how you can inherit from the base map class, which is optional. Lets add descriptions.
class my_map : map {
	string description;
}
// Register the set_description function for use in map code.
namespace map_functions {
	void set_description(string description) { cast<my_map@>(map).description = description; }
}

void main() {
	string[] err; // This will contain any errors produced by the map loading.
	my_map@ m = cast<my_map@>(load_map(map_code, true, my_map(), err));
	if (@m == null) {
		alert("fail", join(err, "\r\n"));
		exit();
	}
	alert(m.description, m.get_tile(15, 15, 0));
	string bytecode = compile_map(map_code, false, err);
	if (bytecode.empty()) {
		alert("can't compile map", join(err, "\r\n"));
		return;
	}
	@m = cast<my_map@>(load_map(bytecode, false, my_map(), err));
	if (@m == null) {
		alert("fail", join(err, "\r\n"));
		exit();
	}
	alert(m.description, m.get_tile(15, 15, 0));
}
```

### The map

`map_code` contains the map as text. The function `map` in it is called when the map is loaded. `tile` adds an area with a type. `choice` picks one of several values at random. `seed` sets the starting point for the random numbers, so this map will look the same every time it is loaded.

### Adding your own functions

A map script can use all functions in the namespace `map_functions`. The sample adds `set_description`. To have a place for the description, it creates the class `my_map`, which inherits from `map`, and passes an object of this class to `load_map`.

### Loading and compiling

`load_map` returns null if the map contains an error, and puts the messages into the array `err`. The second argument says whether the first is source code or bytecode. `compile_map` creates bytecode, which can be loaded without compiling the map again, and doesn't show the source to curious players.

### How to Adapt

* Load the maps from files, or from a pack.
* Add functions for whatever your game needs, such as enemies, items or doors.

---

## Dialog Sample

**Location:** `extra/samples/dialog_sample.nvgt`

`alert` opens a window of its own, which takes the player out of the game for a moment. The include `dialog.nvgt` speaks a message inside the game window instead.

```NVGT
#include "../includes/dialog.nvgt"

void main() {
	show_window("dialog tester");
	dlg("please press enter");
	speak("exiting");
	exit();
}
```

`dlg` speaks the text and waits until the player presses Enter. The arrow keys repeat it. The include also provides `sound_dlg`, which takes the name of a sound file as its first argument and plays it along with the text.

Both functions return only when the player has pressed Enter, so everything else in your game stands still while they are waiting.

### How to Adapt

* Call `dlg` several times in a row for a conversation or a short story scene.

---

## Log Kit Sample

**Location:** `extra/samples/log_kit_sample.nvgt`

When a game misbehaves on someone else's computer, a log file is often the only way to find out why. The include `log_kit.nvgt` contains a class that writes one.

```NVGT
#include "speech.nvgt"
#include "../includes/log_kit.nvgt"

log_kit l("test.log", false);

void main() {
	l.log("test");
	l.log_info("Health: 100");
	l.log_warning("health is above 100. health: 150");
	l.log_error("map failed to build");
	l.log_fatal("Server is down.");
	speak("log written, search for test.log. exiting...");
	exit();
}
```

After running it, look for the file `test.log` in the folder of the script. There is one method for each kind of message: `log` for a message without a kind, and `log_info`, `log_warning`, `log_error` and `log_fatal` for others. New messages are added to the end of the file, so it grows with every run. `delete_log` starts afresh.

### How to Adapt

* Create one global log object, and write a message whenever something important happens or goes wrong: a level is loaded, a sound is missing, a connection is lost.
* Don't write passwords or personal data to a log. Players will send it to you, and perhaps to others.

---

## Timed Action Sample

**Location:** `extra/samples/timed_action sample.nvgt`

Games are full of things that happen at regular intervals. With a `timer`, you check `elapsed` and then call `restart`. The class `timed_action` from the include `timed_action.nvgt` combines the two.

```NVGT
#include "speech.nvgt"
#include "../includes/timed_action.nvgt"

void main() {
	show_window("timed action tester");
	timed_action speaker(1000);
	while (true) {
		wait(5);
		if (speaker.trigger()) {
			speak("hi");
		}
		if (key_pressed(KEY_ESCAPE)) {
			speak("exiting...");
			exit();
		}
	}
}
```

The 1000 is the interval in milliseconds. `trigger` returns true once this time has passed, and starts over by itself. The program says "hi" every second until you press escape.

### How to Adapt

* Use one object for each thing that has its own rhythm, for example the steps of each enemy.
* Use it for a weapon that needs time to reload: shoot only if the key is pressed and `trigger` returns true. Check the key first, so that the time isn't used up without a shot.
* `set_interval` changes the time, which lets you speed up a game.

---

## Tabulated Settings Panel

**Location:** `extra/samples/tabulated_settings.nvgt`

This is a settings dialog with the pages "General" and "Gameplay". It is built from several `audio_form` objects, one inside the other.

### One form for each page

```NVGT
	audio_form fc_general;
	fc_general.create_window();
	int f_logostart = fc_general.create_checkbox("Play &logo on startup", logostart);
	int f_menuwrap = fc_general.create_checkbox("Wrap &menus", menuwrap);
	audio_form fc_gameplay;
	fc_gameplay.create_window();
	int f_firespace = fc_gameplay.create_checkbox("Use space instead of control to &fire", firespace);
	int f_radar = fc_gameplay.create_checkbox("Enable the &radar", radar);
```

Each page is a form of its own. The `&` in a caption makes the letter after it a keyboard shortcut, to be used together with Alt.

### The main form

```NVGT
	audio_form f; // The overarching main form.
	f.create_window("Settings", false, true);
	int f_category_list = f.create_tab_panel("&Category"); // The user will select categories from here.
	int f_category_display = f.create_subform("General settings", @fc_general); // Now by default, the main form embeds the general category form right there.
	int f_ok = f.create_button("&Save settings", true);
	int f_cancel = f.create_button("Cancel", false, true);
```

The main form contains the list of pages, the page itself, and two buttons. A subform is a control which shows another form. Save is the default button, which Enter activates, and Cancel is the one for escape.

### Changing pages

```NVGT
		if (@last_category != @selected_category) {
			last_category.f.subform_control_index = -1; // Later improvements to audio form will make this line be handled internally.
			last_category.f.focus_silently(0); // Make sure that if the category is reselected, it is focused on the first control.
			@last_category = @selected_category;
			f.set_subform(f_category_display, @selected_category.f);
			f.set_caption(f_category_display, selected_category.name + " settings");
		}
```

When the user moves to another page in the list, `set_subform` replaces the form that is shown.

### Shortcuts for all pages

```NVGT
		if (f.get_current_focus() == f_category_list and (key_down(KEY_LALT) or key_down(KEY_RALT))) {
			for (uint i = 0; i < categories.length(); i++) {
				if (categories[i].f.check_shortcuts(true)) {
					f.set_list_position(f_category_list, i);
					@last_category = @categories[i];
					f.set_subform(f_category_display, @last_category.f);
					f.set_caption(f_category_display, last_category.name + " settings");
					f.focus(f_category_display);
					break;
				}
			}
		}
```

Normally a shortcut works only for controls that are part of the page being shown. While the focus is on the list of pages, this block looks through all of them, and opens the page that contains the shortcut.

### How to Adapt

* The settings are only stored in variables. Write them to a file when the user saves, and read them when the program starts.
* Add a page for sound with a slider for the volume.

---

## SQLite Pack

**Location:** `extra/samples/sqlite_pack.nvgt`

A pack is a single file that contains many others, such as all the sounds of a game. NVGT has a built in class for this, `pack_file`. The plugin `nvgt_sqlite` offers a second one, which stores the files in an encrypted database.

```NVGT
#pragma plugin nvgt_sqlite

void main() {
sqlite_pack p;
p.open("data.pack", SQLITE_PACK_OPEN_MODE_READ_WRITE | SQLITE_PACK_OPEN_MODE_CREATE, "your_key_here");
p.add_file("readme.md", "readme.md");
p.close();
println("Data added");
p.open("data.pack", SQLITE_PACK_OPEN_MODE_READ_ONLY, "your_key_here");
auto@ stream = p.get_file("readme.md");
string text = stream.read();
stream.close();
p.close();
println("Read text: %0".format(text));
}
```

`#pragma plugin nvgt_sqlite` loads the plugin, without which the class `sqlite_pack` doesn't exist.

The first half creates a pack and adds a file. The two arguments of `add_file` are the path on the disk and the name in the pack. The second half opens the pack again and reads the file. `get_file` returns a stream, and `read` without an argument returns everything in it. The sample needs a file called `readme.md` in the current folder.

To keep it short, the sample doesn't check for errors. In your own program, check the result of `open` and `add_file`, and whether `get_file` returned null.

### How to Adapt

* Write a small script that adds all files your game needs, and run it before each release.
* Don't leave a key as easy to guess as `your_key_here`. The Pack Files and Security Tutorial explains what encryption can do for you and what it can't.

---

## Sound Environment Example

**Location:** `extra/samples/sound environment example.nvgt`

This sample plays a web stream in a space with a wall, and lets you walk and turn to hear how the wall changes the sound. When it starts, it asks for the material of the wall. The ones available are air, generic, brick, concrete, ceramic, gravel, glass, carpet, plaster, wood, metal and rock.

### It needs a plugin

```NVGT
#pragma plugin legacy_sound
#pragma namespace sound upcoming
```

The class `sound_environment` belongs to the older sound system of NVGT, which is now a plugin called `legacy_sound`. It has classes with the same names as those built into NVGT, such as `sound` and `mixer`. The second line moves the built in ones into a namespace called `upcoming`, so that they don't get in the way. Because of this, the sample uses some methods that you won't find in the reference of the built in `sound` class, such as `load_url` and `set_fx`.

For a new game, the plugin `nvgt_phonon` is an alternative that works with the current sound system. The Audio and 3D Spatialization Tutorial has a section about it.

### Setting it up

```NVGT
	@s = env.new_sound();
env.add_material("test",0.4,0.6,0.8,0.3,0.9,0.2,0.9,false);
	s.load_url("http://live.powerhitz.com/00s?aw_0_req.gdpr=true128k (PLS)");
	s.set_mixer(m);
	show_window("FX Test");
//this is the line if you want to change the reverb value
	m.set_fx("$my_reverb:freeverb:0.30:0.60:0.4:0.3:1.0");
	
```

`add_material` defines a material of your own by how much sound it absorbs, scatters and lets through. Sounds are created by the environment rather than on their own, so that it can control them. The sound is routed through a mixer with a reverb effect.

A call to `add_box` then builds the wall out of the chosen material. It reaches from -10 to 10 from left to right, stands at 5 in front of the starting point, and is 10 high.

### Moving around

```NVGT
		// The rotation passed to set_listener is in radians, r is in degrees.
		if (key_repeating(KEY_UP)) {
			env.set_listener(lx, ly, lz += 0.1, calculate_theta(r));
		}
```

`set_listener` takes the position and the direction of the listener. In the loop, `env.update()` recalculates the sound.

The left and right arrows move to the sides, page up and page down move forward and back, and the up and down arrows move up and down. Q and E turn, A and Z change the pitch, F puts everything back, C and D report the position and direction, L switches looping on and off, and space starts and stops the sound.

### How to Adapt

* The address of the stream is written into the code, and web addresses don't last forever. Replace the line with `s.load` and a sound file of your own.
* Build a room from several boxes, and leave a gap for a door.

---

## Common Patterns Across Samples

### Checking for errors

Anything that depends on a file or on the network can fail. The samples check the result and tell the user what went wrong:

```NVGT
	if (!player.stream_url(url)) {
		alert("Error", "There was an error loading the specified URL.");
		exit();
	}
```

### The main loop

Every program with a window has a loop with a call to `wait` in it. The shortest one looks like this:

```NVGT
void main() {
	show_window("My program");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// React to keys and update the game here.
	}
}
```

Without `wait`, the program would not receive any key presses, and would keep the processor busy.

## Next Steps

Apart from the six games, these samples are only a few dozen lines long, and each shows one thing. For complete games with explanations, see the other tutorials in this section.

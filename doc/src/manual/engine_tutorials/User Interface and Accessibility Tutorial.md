# User Interface and Accessibility Tutorial

## Introduction

Most people who play games made with NVGT can't see the screen. Everything that a sighted player would read must therefore be spoken or represented by a sound, and everything must be possible from the keyboard. This tutorial shows how to do that, from speaking one sentence to a complete options dialog that remembers its settings.

You'll learn how to:
* open a game window and read the keyboard, the mouse and gamepads,
* speak through the player's screen reader or a synthetic voice,
* build menus with menu.nvgt,
* build dialogs with form.nvgt,
* ask short questions with ready-made dialogs.

You should already know the basics of the language, such as variables, functions and loops. Every example below is a complete program. Copy it into a file with the extension .nvgt and run it.

Several examples use files that begin with `#include`. Those files come with NVGT and contain code that you can use as if you had written it yourself.

## Game Windows

A program only receives key presses while it has a window and the player is in it. So the first thing that nearly every game does is to open one.

### Creating a Window

```NVGT
void main() {
	show_window("My first game");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
	}
}
```

`show_window` takes the title, which the screen reader speaks when the window appears. You can call it again later to change the title.

The loop is the heart of the program. It goes round until escape is pressed. `wait(5)` pauses for 5 milliseconds in each round, and it's also the moment when NVGT receives new key presses from the system. A loop without `wait` uses a processor core completely and never notices a key.

Your program decides when it ends. In a program that begins with `main`, like all of these, alt+f4 has no effect unless you check for it:

```NVGT
void main() {
	show_window("My first game");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_down(KEY_LALT) and key_pressed(KEY_F4)) exit(); // Ends the program from anywhere.
	}
}
```

The other examples leave this out to stay short. They all end with escape or a button.

### Window Properties

These functions are useful once in a while:
* `is_window_active()` returns true while the player is in the window. Use it to pause the game when they switch to another program.
* `set_window_fullscreen(true)` makes the window fill the screen.
* `hide_window()` hides it and `destroy_window()` removes it.
* `get_window_text()` returns the current title.

This program notices when the player leaves:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Pause test");
	bool paused = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!is_window_active()) paused = true; // The game would stop its sounds and timers here.
		else if (paused) {
			paused = false;
			speak("Welcome back.");
		}
	}
}
```

## Screen Reader Output

### The speak() Function

The include speech.nvgt contains a function called `speak`. It uses the player's screen reader if one is running and otherwise a synthetic voice, and it sends the text to a braille display too. It's all you need in most games.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Speech test");
	speak("Press space to hear your score, or escape to exit.");
	int score = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			score += 10;
			speak("Your score is " + score);
		}
	}
}
```

By default, new speech interrupts what is being said. This is what you want in reaction to a key, since a player who presses keys quickly doesn't want to wait for old messages. For something that should be heard to the end, pass false as the second argument, and it will be spoken after the current message:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Queue");
	speak("You open the chest.");
	speak("It contains 20 gold coins.", false); // Waits for the first sentence.
	speak("A monster jumps out!", false);
	while (!key_pressed(KEY_ESCAPE)) wait(5);
	stop_speech(); // Silence.
}
```

`speak` doesn't wait until the text has been spoken. The program goes on at once while the player listens.

### Basic Screen Reader Functions

`speak` is built on functions that are always available, without any include. You may need them if you want to know more about the screen reader or use it alone:
* `screen_reader_detect()` returns the name of the screen reader, or an empty string if none was found.
* `screen_reader_has_speech()` and `screen_reader_has_braille()` tell what it can do.
* `screen_reader_speak(text, interrupt)` speaks. The second argument is true if you leave it out.
* `screen_reader_braille(text)` shows text on the braille display.
* `screen_reader_output(text, interrupt)` does both.
* `screen_reader_silence()` stops the speech.

```NVGT
void main() {
	show_window("Screen reader test");
	if (!screen_reader_has_speech()) {
		alert("Screen reader test", "No screen reader is running.");
		return;
	}
	screen_reader_output("You are using " + screen_reader_detect() + ". Press escape to exit.");
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```

If you use these functions directly, players without a screen reader hear nothing. That's the reason to prefer `speak`.

## Text-to-Speech (TTS)

A synthetic voice that belongs to the game speaks at its own rate and volume, independently of the screen reader. You need one for players who don't use a screen reader, and it can also give a voice to a character.

### Basic TTS Usage

Voices are objects of the class `tts_voice`:

```NVGT
void main() {
	show_window("Voices");
	tts_voice voice;
	string[]@ names = voice.list_voices();
	if (names.length() == 0) {
		alert("Voices", "No voice is installed.");
		return;
	}
	voice.speak_wait("There are " + names.length() + " voices.");
	for (uint i = 0; i < names.length(); i++) {
		voice.set_voice(i);
		voice.speak_wait("I am " + names[i]);
		if (key_pressed(KEY_ESCAPE)) return;
	}
}
```

`speak_wait` returns when the voice has finished, while `speak` returns at once. Avoid `speak_wait` in the middle of a game, because nothing else happens in the meantime.

### TTS Configuration

A voice has three settings:
* `rate`: the speed, from -10 for very slow to 10 for very fast. 0 is normal.
* `pitch`: from -10 to 10. Not every voice supports this.
* `volume`: from -100 for silent to 0 for the loudest. Note that 0 is the maximum, not silence.

In speech.nvgt there is already a voice, a global variable called `tts`, which `speak` uses when there is no screen reader. Change its settings and everything that your game says will follow. The variable `use_sr` decides whether the screen reader is preferred. In this program the arrow keys change the voice:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Voice settings");
	use_sr = false; // Always use the voice, so that you can hear the changes.
	speak("Left and right change the rate, up and down the volume.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_repeating(KEY_LEFT)) {
			tts.rate = tts.rate - 1;
			speak("Rate " + tts.rate);
		}
		if (key_repeating(KEY_RIGHT)) {
			tts.rate = tts.rate + 1;
			speak("Rate " + tts.rate);
		}
		if (key_repeating(KEY_DOWN)) {
			tts.volume = tts.volume - 5;
			speak("Volume " + tts.volume);
		}
		if (key_repeating(KEY_UP)) {
			tts.volume = tts.volume + 5;
			speak("Volume " + tts.volume);
		}
	}
}
```

Speech.nvgt also contains `tts_config(tts)`, which opens a finished dialog for the voice, its rate and its volume. The volume slider goes from 0 to 100, where 100 is the loudest and stands for a `volume` of 0. The complete example at the end of this tutorial shows how to make a dialog of your own.

### Saving TTS Settings

`tts_dump_config` turns the voice, rate and volume into a string that you can store in a file. `tts_load_config` applies such a string.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Saved voice");
	if (file_exists("voice.txt")) tts_load_config(file_get_contents("voice.txt"), tts);
	use_sr = false;
	speak("This is your voice. Press right arrow to make it faster, left arrow for slower.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int change = 0;
		if (key_repeating(KEY_LEFT)) change = -1;
		if (key_repeating(KEY_RIGHT)) change = 1;
		if (change == 0) continue;
		tts.rate = tts.rate + change;
		speak("Rate " + tts.rate);
	}
	file_put_contents("voice.txt", tts_dump_config(tts)); // Used the next time that the program runs.
}
```

If you pass true as another argument to `tts_dump_config`, the value of `use_sr` is saved and restored as well.

## Input Handling

### Keyboard Input

These functions tell you about a key. The names of the keys all begin with `KEY_`, such as `KEY_A`, `KEY_SPACE` or `KEY_RETURN`.
* `key_pressed(key)`: has the key been pressed? True once for each press.
* `key_down(key)`: is the key being held down right now? True for as long as it is.
* `key_released(key)`: has the key been released? True once.
* `key_up(key)`: is the key not down?
* `key_repeating(key)`: explained in the next section.

Use `key_pressed` for actions such as jumping, and `key_down` for things that last, like walking, and for modifiers such as shift:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Keyboard test");
	speak("Hold right arrow to walk. Hold shift as well to run. Space jumps.");
	int position = 0;
	timer step_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) speak("Jump");
		int step_time = 400; // Milliseconds between two steps.
		if (key_down(KEY_LSHIFT) or key_down(KEY_RSHIFT)) step_time = 200;
		if (key_down(KEY_RIGHT) and step_timer.elapsed >= step_time) {
			step_timer.restart();
			position++;
			speak("" + position); // A real game would play a footstep instead.
		}
	}
}
```

By default, `key_pressed` forgets a key press once it has told you about it. If you ask twice in the same round of the loop, the second answer is false. When you need the answer in several places, store it in a variable:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("One press, two reactions");
	int shots = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		bool fire = key_pressed(KEY_SPACE);
		if (fire) shots++;
		if (fire) speak(shots + " shots");
	}
}
```

To find out what the player types, for example a name, use a form with an input box, which is covered below. It takes care of capital letters, accents, and the clipboard.

### Key Repeating

When you hold a key in a text editor, it's repeated after a short time. `key_repeating` works like that: it's true when the key is pressed, and then again and again while it's held. The speed is the one that the player has chosen in the settings of their system. This suits lists and numbers.

Don't check `key_pressed` for the same key as well. `key_repeating` already includes the first press, and whichever function you call first takes it away from the other.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Key repeating");
	speak("Hold the up or down arrow.");
	int number = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_repeating(KEY_UP)) speak("" + (++number));
		if (key_repeating(KEY_DOWN)) speak("" + (--number));
	}
}
```

If the speed is a part of your game, form.nvgt has a version in which you choose it. The call `key_repeating(KEY_UP, 200, 500)` repeats every 200 milliseconds, after an initial delay of 500. Including speech.nvgt or menu.nvgt is enough to have it, because they include form.nvgt.

### Mouse Input

The mouse isn't of much use for pointing in an audio game, but its movement can turn the player and its buttons can fire. Call `mouse_update()` in each round of the loop. The variables `MOUSE_X` and `MOUSE_Y` then contain the distance that the mouse has moved since the last time, and `MOUSE_Z` that of the wheel. Buttons are numbered: 1 is the left one, 2 the middle and 3 the right.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Mouse test");
	speak("Move the mouse to turn, click to hear where you are facing.");
	float angle = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		mouse_update();
		angle += MOUSE_X * 0.2;
		while (angle < 0) angle += 360;
		while (angle >= 360) angle -= 360;
		if (mouse_pressed(1)) speak(round(angle, 0) + " degrees");
		if (mouse_pressed(3)) {
			angle = 0;
			speak("Facing north");
		}
	}
}
```

There are also `mouse_down`, `mouse_released` and `mouse_up`, which work like the functions for keys. Always offer a way to play with the keyboard alone.

### Gamepad/Joystick Input

A `joystick` object gives access to a gamepad. It connects to the first one that it finds. If `active` is false, there is none.

The left stick is read through the properties `x` and `y`. They go from 0 to 65535, and are at about 32768 when the stick isn't touched. Up and left are the low values. Sticks rarely return exactly to the middle, so ignore small movements.

Buttons are read with `button_pressed`, `button_down`, `button_released` and `button_up`. There are constants for them, like `JOYSTICK_BUTTON_A`. They are named after their position on an Xbox controller, so on other gamepads A is whatever button is at the bottom. The directional pad consists of buttons as well.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Gamepad test");
	joystick pad;
	if (!pad.active) {
		alert("Gamepad test", "Please connect a gamepad and start again.");
		return;
	}
	speak(pad.name + " is ready. Press start to exit.");
	const int middle = 32768, dead_zone = 8000;
	string last_direction = "";
	while (!key_pressed(KEY_ESCAPE) and !pad.button_pressed(JOYSTICK_BUTTON_START)) {
		wait(5);
		string direction = "";
		if (pad.x < middle - dead_zone) direction = "left";
		else if (pad.x > middle + dead_zone) direction = "right";
		else if (pad.y < middle - dead_zone) direction = "up";
		else if (pad.y > middle + dead_zone) direction = "down";
		if (direction != last_direction) {
			if (direction != "") speak(direction);
			last_direction = direction;
		}
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) speak("Button A");
		if (pad.button_pressed(JOYSTICK_CONTROL_DPAD_UP)) speak("Directional pad up");
	}
}
```

Some gamepads and most phones can also measure how they are tilted and turned. See the `get_motion` method of the `joystick` class for gamepads, and the `motion_sensor` class for phones.

For touch screens, see the documentation of touch.nvgt, which can turn gestures into key presses, and of touch_gestures.nvgt, which recognizes more gestures and offers an analog stick and explore by touch.

## The menu Class

A menu is a list of choices through which the player moves with the arrow keys. The include menu.nvgt contains a class that does all the work.

### Basic Menu Usage

Create a menu, add items, and call `run`. It returns when the player has made a choice. The result is the number of the item, beginning with 0 for the first, or -1 if escape was pressed.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("My game");
	menu m;
	m.intro_text = "Main menu. Use the up and down arrow keys, then press enter.";
	m.wrap = true; // Going down from the last item leads to the first.
	m.focus_first_item = true; // Start on the first item.
	m.add_item("Start game");
	m.add_item("Exit");
	int choice = m.run();
	if (choice == 0) alert("My game", "The game would begin here.");
}
```

Set the options before adding the items. If you leave out `focus_first_item`, the player hears the intro and must press an arrow key to reach the first item. Both styles are common.

Besides the arrow keys, the player can press home and end, type the first letters of an item, or press control+f to search. You don't have to do anything for that.

To add sounds, assign filenames to the properties `click_sound`, `select_sound`, `open_sound`, `close_sound`, `edge_sound` and `wrap_sound`.

### Menu with Item IDs

With numbers, your program must change whenever you insert an item in the middle. It's safer to give each item an ID, a short text that the player never hears, and to look at `selected_item_id`. That is an empty string after escape.

A main menu normally comes back when a part of the game is over, so put it in a loop. Setting `automatic_intro` to true makes the menu introduce itself again.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("My game");
	menu m;
	m.intro_text = "Main menu";
	m.focus_first_item = true;
	m.add_item("Start game", "start");
	m.add_item("Read the instructions", "help");
	m.add_item("Exit", "exit");
	while (true) {
		m.automatic_intro = true;
		m.run();
		string choice = m.selected_item_id;
		if (choice == "start") alert("My game", "The game would begin here.");
		else if (choice == "help") info_box("Instructions", "How to play", "Use the arrow keys to move.\r\nPress space to fire.");
		else break; // Exit or escape.
	}
}
```

### Dynamic Menu Updates

Items can change. This menu contains settings that show their value. The player stays on the same item after pressing enter, because the menu keeps its position when it's run again.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("Options");
	string[] levels = {"easy", "normal", "hard"};
	bool music = true;
	int level = 1;
	menu m;
	m.intro_text = "Options";
	m.focus_first_item = true;
	m.add_item("Music: on", "music");
	m.add_item("Difficulty: normal", "difficulty");
	m.add_item("Go back", "back");
	while (true) {
		int item = m.run();
		if (m.selected_item_id == "music") {
			music = !music;
			m.set_item_text(item, "Music: " + (music ? "on" : "off"));
		} else if (m.selected_item_id == "difficulty") {
			level = (level + 1) % levels.length();
			m.set_item_text(item, "Difficulty: " + levels[level]);
		} else break;
		speak(m.get_item_text(item));
	}
}
```

`delete_item` removes an item, and `reset` removes all of them so that you can fill the menu with something else.

### Non-Blocking Menu

While `run` is active, the rest of your program stands still. If something must go on, such as the music, a countdown or a network connection, write the loop yourself and call `monitor`. It returns true for as long as the menu is open.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("Quick decision");
	menu m;
	m.intro_text = "A troll blocks the way! You have 10 seconds.";
	m.add_items({"Fight", "Flee", "Offer cheese"});
	timer countdown;
	bool warned = false;
	while (m.monitor()) {
		wait(5);
		if (countdown.elapsed > 7000 and !warned) {
			warned = true;
			speak("3 seconds left!");
		}
		if (countdown.elapsed > 10000) {
			alert("Too late", "The troll eats you.");
			return;
		}
	}
	if (m.selected_item == 2) alert("Well done", "The troll likes cheese.");
	else alert("Oh no", "The troll is faster than you.");
}
```

## Helper Menus

Menu.nvgt also contains functions for menus that many games need.

### Yes/No Prompt

`yes_no` asks a question and returns true if the player chose yes. The question is also the first item of the menu, so it can be heard again. Escape means no.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("Exit?");
	while (!yes_no("Do you want to leave the game?")) {
		alert("The game goes on", "You decided to stay.");
	}
}
```

`choose_number` lets the player pick a number from a range: `int players = choose_number("How many players?", 2, 8, 4);` begins on 4. It returns -1 after escape.

### Learn Game Sounds Menu

In an audio game, players must know what each sound means. `learn_game_sounds_menu` creates a menu in which they can listen to them. You give it the descriptions and the filenames.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("Learn game sounds");
	name_value_collection sounds;
	sounds.add("Your footsteps", "step1.ogg,step2.ogg"); // One of them is chosen each time.
	sounds.add("A treasure", "treasure.ogg");
	sounds.add("A river", "~river.ogg"); // The tilde means that the sound is looped.
	menu m;
	m.intro_text = "Learn game sounds";
	learn_game_sounds_menu(sounds, "sounds/", m); // The files are in the folder sounds.
}
```

## The audio_form Class

Menus are good for choices. When the player should type something or change several settings at once, use a form. It works like a dialog of the operating system: tab moves between the controls, and each control is announced with its name, type and value. Form.nvgt contains the class `audio_form`.

In a new script, consider audio_ui.nvgt instead. It is the successor of form.nvgt, with controls that are objects. The Audio Forms Tutorial introduces it. This section describes `audio_form`, which you will find in many existing scripts.

### Basic Form with Controls

Using a form takes these steps:
1. Call `create_window` with a title.
2. Create the controls. Each `create` method returns a number, which you store in a variable to refer to the control later.
3. Call `focus` to choose where the player begins.
4. In a loop, call `monitor` and check whether a button has been pressed.
5. Read the values from the controls.

```NVGT
#include "form.nvgt"

void main() {
	show_window("My game");
	audio_form f;
	f.create_window("New character", false);
	int name = f.create_input_box("&Name");
	int magic = f.create_checkbox("Can use &magic");
	int ok = f.create_button("&OK", true); // Enter presses this one.
	int cancel = f.create_button("Cancel", false, true); // Escape presses this one.
	f.focus(name);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return;
		if (f.is_pressed(ok)) {
			if (f.get_text(name) != "") break;
			speak("Please enter a name.");
			f.focus(name);
		}
	}
	string text = f.get_text(name);
	if (f.is_checked(magic)) text += " the wizard";
	alert("Welcome", text);
}
```

The second argument of `create_window` is false because the game window already has a title that shouldn't change.

### Form Control Types

These are the types of controls, with the method that creates each and the ones that you'll need most often:
* Input box: `create_input_box`, then `get_text` and `set_text`.
* Button: `create_button`, then `is_pressed`.
* Checkbox: `create_checkbox`, then `is_checked` and `set_checkbox_mark`.
* List: `create_list` and `add_list_item`, then `get_list_position` and `set_list_position`.
* Tab panel: `create_tab_panel`. This is a horizontal list used to switch between pages, with the same methods as a list.
* Slider: `create_slider`, then `get_slider` and `set_slider`.
* Progress bar: `create_progress_bar`, then `set_progress`.
* Status bar: `create_status_bar`, then `set_text`.
* Link: `create_link`. Space opens the address in the browser.
* Keyboard area: `create_keyboard_area`. It leaves nearly all keys to your program, for a game board for instance.
* Subform: `create_subform`. It contains another form.

The reference page of each method has a complete example.

### Form Navigation

The player uses these keys:
* Tab and shift+tab to move between controls.
* Alt and a letter to jump to a control directly.
* Enter to press the focused button, or the primary button from a list or a single line input box.
* Escape to press the cancel button.
* Space to press a button, toggle a checkbox or check an item of a list.
* The arrow keys inside lists, sliders and text.

### Keyboard Shortcuts (Hotkeys)

An ampersand in a caption, as in `"&Name"`, makes alt plus the following letter a shortcut. The form announces it along with the control.

A shortcut moves the focus, nothing more. It doesn't press a button or toggle a checkbox. The player presses space or enter afterwards.

Give each control of a form a different letter. If two have the same one, only the first can be reached. Buttons that respond to enter and escape don't need a shortcut.

### Input Box Options

`create_input_box` has several optional arguments: the initial text, a character to hide a password, the maximum length, whether the text is read only, and whether it can have several lines. In NVGT you can name an argument to skip those before it:

```NVGT
#include "form.nvgt"

void main() {
	show_window("Input boxes");
	audio_form f;
	f.create_window("Create an account", false);
	int rules = f.create_input_box("&Rules", "Be kind.\nDon't cheat.", read_only: true, multiline: true);
	int name = f.create_input_box("&User name", maximum_length: 20);
	int password = f.create_input_box("&Password", password_mask: "*");
	int age = f.create_input_box("&Age", maximum_length: 3);
	f.set_disallowed_chars(age, "0123456789", true, "Only digits"); // True means that only these are allowed.
	int ok = f.create_button("OK", true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(rules);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return;
		if (f.is_pressed(ok)) break;
	}
	alert("Account", f.get_text(name) + ", " + parse_int(f.get_text(age)) + " years old");
}
```

A read only text with several lines is the best way to present instructions. The player can go through it line by line, spell words and copy it.

### Lists and Tab Panels

Items of a list are numbered from 0, and `get_list_position` tells which one the player is on. If you pass true as the third argument of `create_list`, several items can be checked with space.

A tab panel is meant to divide a large dialog into pages. It only tells you which page the player wants. Showing the right controls is up to you, with `set_state`:

```NVGT
#include "form.nvgt"

void main() {
	show_window("Lists");
	audio_form f;
	f.create_window("Character", false);
	int pages = f.create_tab_panel("&Page");
	f.add_list_item(pages, "Class");
	f.add_list_item(pages, "Equipment");
	int character = f.create_list("&Class"); // On the first page.
	f.add_list_item(character, "Warrior");
	f.add_list_item(character, "Thief");
	int items = f.create_list("E&quipment", 0, true); // On the second page. Several items can be checked.
	f.add_list_item(items, "Torch");
	f.add_list_item(items, "Rope");
	f.add_list_item(items, "Lamp");
	int ok = f.create_button("OK", true, true);
	f.focus(pages);
	int page = -1; // No page is shown yet.
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
		if (f.get_list_position(pages) != page) {
			page = f.get_list_position(pages);
			f.set_state(character, true, page == 0); // The third argument makes a control visible.
			f.set_state(items, true, page == 1);
		}
	}
	string text = f.get_list_item(character, f.get_list_position(character));
	int[]@ checked = f.get_checked_list_items(items);
	for (uint i = 0; i < checked.length(); i++) text += ", " + f.get_list_item(items, checked[i]);
	alert("Character", text);
}
```

### Sliders

A slider is a number that the player changes with the arrow keys. The arguments are the caption, the initial value, the minimum and the maximum, in that order. Then come an optional text to speak after the number and the size of a step.

You can replace numbers by words with `set_slider_text_value`:

```NVGT
#include "form.nvgt"

void main() {
	show_window("Sliders");
	audio_form f;
	f.create_window("Settings", false);
	int volume = f.create_slider("&Volume", 80, 0, 100, " percent", 5);
	int speed = f.create_slider("&Speed", 1, 0, 2);
	f.set_slider_text_value(speed, 0, "Slow");
	f.set_slider_text_value(speed, 1, "Normal");
	f.set_slider_text_value(speed, 2, "Fast");
	int ok = f.create_button("OK", true, true);
	f.focus(volume);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	alert("Settings", "Volume " + f.get_slider(volume) + ", speed " + f.get_slider(speed));
}
```

### Reacting to Changes

Normally it's enough to read the controls when the player presses OK. If something should happen while they change a setting, there are two ways. You can compare the value with the previous one in your loop, as was done with the tab panel above. Or you can let the form call a function of yours each time that something happens, which is called an event callback:

```NVGT
#include "form.nvgt"

int on_event(audio_form@ f, int control, control_event_type event, dictionary@ args) {
	if (event == event_slider) tts.rate = f.get_slider(control); // The next words are spoken at the new rate.
	return 0; // 0 means that the change is accepted, 1 cancels it.
}

void main() {
	show_window("Speech rate");
	use_sr = false;
	audio_form f;
	f.create_window("Speech", false);
	int rate = f.create_slider("&Rate", tts.rate, -10, 10);
	f.set_event_callback(rate, on_event);
	int ok = f.create_button("OK", true, true);
	f.focus(rate);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
}
```

The page about `control_event_type` lists all the events.

## Dialog Functions

For a single message or question you don't need a form. These functions open a dialog of the operating system, which screen readers know well, and wait for the answer:
* `alert(title, text)`: a message.
* `question(title, text)`: returns 1 for yes and 2 for no.
* `message_box(title, text, buttons)`: a message with your own buttons. Returns the number of the button, from 1.
* `input_box(title, text, default_value)`: asks for a line of text. Returns an empty string if the player cancels.
* `info_box(title, label, text)`: a longer text that can be read line by line.
* `open_file_dialog(filters, folder)`, `save_file_dialog(filters, folder)` and `select_folder_dialog(folder)`: let the player choose a file or folder. They return an empty string if the player cancels.

```NVGT
void main() {
	show_window("Dialogs");
	string name = input_box("Name", "What is your name?", "Hero");
	if (name == "") return;
	if (question("Hello " + name, "Do you want to load a text file?") != 1) return;
	string path = open_file_dialog("Text files:txt|All files:*");
	if (path == "") return;
	info_box("File", path, file_get_contents(path));
}
```

If you prefer these dialogs to speak with the voice of your game, include virtual_dialogs.nvgt. It contains `virtual_alert`, `virtual_question` and others that are used in the same way. To ask for several pieces of information in one go, look at input_forms.nvgt, which creates a form from a list of fields.

## Accessibility Best Practices

### Speech Output Guidelines

1. Be brief, and put the important word first. "Health 20" is better than "The amount of your health is now 20".
2. Let answers to keys interrupt, and let messages about the story wait for their turn.
3. Don't speak what a sound can say. A footstep is faster than the word step, and speech covers other sounds.
4. Let the player hear a message again. A key that repeats the last message is easy to add: the variable `speechbuff` of speech.nvgt contains it.
5. Never rely on speech to be finished at a certain time. Every player uses a different rate.

### Menu Design

1. Tell the player in the intro which keys to use, at least in the main menu.
2. Let escape go back everywhere.
3. Put the most common choice first.
4. Say what the result of an action is, for example "Settings saved".

### Game Design

1. Provide keys for information such as health, position and time, so that nothing has to be remembered.
2. Give every object and event its own sound, and offer a menu to learn them.
3. Use the position of sounds to show where things are. The audio tutorial explains how.
4. Let the player adjust the volume of speech, music and effects separately.
5. Don't require more than two or three keys at the same time, since many keyboards can't report them all.
6. Try your game with a screen reader and without one, and with your eyes closed.

## Complete Example: Options Menu

This program brings together most of what you've learned: a main menu, a form with several types of controls, an event callback that lets the player hear changes at once, and settings that are saved in a file.

```NVGT
#include "menu.nvgt"

// The settings, with their default values.
int music_volume = 80;
int effects_volume = 100;
int difficulty = 1;
bool auto_save = true;
string[] difficulties = {"Easy", "Normal", "Hard"};
const string filename = "settings.txt";

void load_settings() {
	if (!file_exists(filename)) return; // Keep the defaults.
	string[]@ values = file_get_contents(filename).split("\n");
	if (values.length() < 5) return;
	music_volume = parse_int(values[0]);
	effects_volume = parse_int(values[1]);
	difficulty = parse_int(values[2]);
	if (difficulty < 0 or difficulty >= int(difficulties.length())) difficulty = 1; // The file may be damaged.
	auto_save = values[3] == "1";
	tts_load_config(values[4], tts);
}

bool save_settings() {
	string text = music_volume + "\n" + effects_volume + "\n" + difficulty + "\n" + (auto_save ? "1" : "0") + "\n";
	return file_put_contents(filename, text + tts_dump_config(tts, true));
}

// Applies the speech rate while the slider is being moved.
int rate_changed(audio_form@ f, int control, control_event_type event, dictionary@ args) {
	if (event == event_slider) tts.rate = f.get_slider(control);
	return 0;
}

void options_dialog() {
	string old_speech = tts_dump_config(tts, true); // To undo the changes if the player cancels.
	audio_form f;
	f.create_window("Options", false);
	int f_music = f.create_slider("&Music volume", music_volume, 0, 100, " percent");
	int f_effects = f.create_slider("&Effects volume", effects_volume, 0, 100, " percent");
	int f_difficulty = f.create_list("&Difficulty");
	for (uint i = 0; i < difficulties.length(); i++) f.add_list_item(f_difficulty, difficulties[i]);
	f.set_list_position(f_difficulty, difficulty);
	int f_auto_save = f.create_checkbox("&Automatic saving", auto_save);
	int f_use_sr = f.create_checkbox("Use a screen &reader if available", use_sr);
	int f_rate = f.create_slider("&Speech rate without a screen reader", tts.rate, -10, 10);
	f.set_event_callback(f_rate, rate_changed);
	int f_save = f.create_button("Save", true);
	int f_defaults = f.create_button("Restore de&faults");
	int f_cancel = f.create_button("Cancel", false, true);
	f.focus(f_music);
	while (true) {
		wait(5);
		f.monitor();
		if (use_sr != f.is_checked(f_use_sr)) use_sr = f.is_checked(f_use_sr); // Heard at once as well.
		if (f.is_pressed(f_defaults)) {
			f.set_slider(f_music, 80);
			f.set_slider(f_effects, 100);
			f.set_list_position(f_difficulty, 1);
			f.set_checkbox_mark(f_auto_save, true);
			f.set_checkbox_mark(f_use_sr, true);
			f.set_slider(f_rate, 0);
			tts.rate = 0; // The callback is only called for changes by the player.
			speak("Defaults restored");
		}
		if (f.is_pressed(f_cancel)) {
			tts_load_config(old_speech, tts);
			speak("Changes discarded");
			return;
		}
		if (f.is_pressed(f_save)) break;
	}
	music_volume = f.get_slider(f_music);
	effects_volume = f.get_slider(f_effects);
	difficulty = f.get_list_position(f_difficulty);
	auto_save = f.is_checked(f_auto_save);
	if (save_settings()) speak("Settings saved");
	else speak("The settings couldn't be saved");
}

void main() {
	show_window("My game");
	load_settings();
	menu m;
	m.intro_text = "Main menu";
	m.focus_first_item = true;
	m.add_item("Start game", "start");
	m.add_item("Options", "options");
	m.add_item("Exit", "exit");
	while (true) {
		m.automatic_intro = true;
		m.run();
		if (m.selected_item_id == "start") alert("My game", "The difficulty is " + difficulties[difficulty] + ".");
		else if (m.selected_item_id == "options") {
			options_dialog();
			m.intro_interrupt = false; // Let the last message finish before the menu speaks.
		} else return;
	}
}
```

Things to notice:
* The variables that hold the settings are only changed when the player presses save. That makes canceling easy. Only the speech settings are changed at once, so they are restored.
* The shortcuts are all different.
* `load_settings` doesn't trust the file. A player may have edited it, or an older version of the game may have written it.

## Conclusion

You now have everything for the interface of an audio game. Begin with a menu and `speak`, and add forms when you need them. Test often with a screen reader, and ask players for their opinion.

The reference pages of `menu`, `audio_form`, `tts_voice` and the includes speech.nvgt, virtual_dialogs.nvgt, input_forms.nvgt and touch.nvgt describe every detail. To make the world itself audible, continue with the Audio and 3D Spatialization Tutorial.

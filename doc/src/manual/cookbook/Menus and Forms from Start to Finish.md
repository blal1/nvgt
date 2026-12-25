# Menus and Forms from Start to Finish

Almost everything a player does outside of the action itself goes through a menu or a form: starting the game, changing the volume, logging in, writing to a friend. If these screens are quick and predictable, nobody notices them. If they swallow a key, lose what was typed or freeze the game, everybody does.

This tutorial builds the whole interface of a small game called Lantern Point, in which you keep the lamp of a lighthouse burning. The game itself is deliberately tiny: the lamp burns oil, and you add more. What matters is everything around it. Each part below is a complete program that you can run, and at the end they are joined into one.

You should know the basics of the language and what a game loop is. The User Interface and Accessibility Tutorial introduces windows, speech, menus and each kind of form control one at a time, so read that first if you have never made a menu. No sound files are needed, since the programs generate their own sounds.

## Choosing the right tool

NVGT offers several ways to ask the player something. They aren't rivals, and most games use three or four of them.

* **menu.nvgt** is for choosing one thing from a list: the main menu, options, an inventory. It has sounds, searching by letter and an escape key without any work from you.
* **form.nvgt**, with its class `audio_form`, is for a screen with several controls between which the player moves with tab: text fields, lists, check boxes, sliders, buttons. You create the controls and write the loop, so you decide everything.
* **audio_ui.nvgt**, with its class `ui_form`, is the successor of form.nvgt and recommended for new scripts. Its controls are objects, and it has tabs, callbacks and dialogs on top of each other. This page uses form.nvgt, but the ideas are the same. See Audio Forms Tutorial.
* **input_forms.nvgt** is for a form that only collects answers. You describe the fields, and it creates the controls, checks that the required ones are filled in, and returns a dictionary.
* **virtual_dialogs.nvgt** contains ready-made questions and messages that are spoken by the game itself and look the same on every system.
* **The built-in dialogs** `alert`, `question` and `input_box` are windows of the operating system. They work before the game has a window of its own, which makes them right for an error at startup. While one is open your script stops, so don't use them in the middle of a multiplayer match.

If you hesitate between a menu and a form, count the decisions. One decision is a menu. Several that are confirmed together, such as a name and a password, are a form.

There is also bgt_dynamic_menu.nvgt, which exists so that games written for BGT keep working. Use menu.nvgt in a new game.

## A main menu with sounds

The `menu` class plays sounds if you put file names in its properties `click_sound`, `select_sound`, `edge_sound`, `wrap_sound`, `open_sound` and `close_sound`. Whenever it wants to play one, it calls its own method `play` with that name. A class derived from `menu` can replace this method, and that is how the next program gets its sounds from a `tone_synth` instead of from files:

```nvgt
#include "menu.nvgt"

dictionary ui_sounds;

void add_ui_sound(const string&in name, const string&in first, const string&in second, int ms) {
	tone_synth synth;
	synth.waveform_type = 3; // Sine wave.
	synth.volume = -12;
	synth.note_ms(first, ms);
	synth.rest_ms(ms);
	if (second != "") {
		synth.note_ms(second, ms);
		synth.rest_ms(ms);
	}
	ui_sounds.set(name, @synth.write_wave_sound());
}
void create_ui_sounds() {
	add_ui_sound("move", "A5", "", 30);
	add_ui_sound("select", "A5", "E6", 60);
	add_ui_sound("edge", "A3", "", 60);
	add_ui_sound("open", "E5", "A5", 80);
	add_ui_sound("close", "A5", "E5", 80);
}
bool play_ui(const string&in name) {
	sound@ s;
	if (!ui_sounds.get(name, @s) or @s == null) return false;
	s.stop(); // Start again if it is still playing.
	return s.play();
}

class game_menu : menu {
	game_menu(const string&in intro = "") {
		super();
		intro_text = intro;
		click_sound = "move";
		select_sound = "select";
		edge_sound = "edge";
		open_sound = "open";
		close_sound = "close";
	}
	bool play(const string&in name) override { return play_ui(name); }
}

void main() {
	create_ui_sounds();
	show_window("Lantern Point");
	wait(50); // Give screen readers time to speak the title.
	game_menu m("Main menu. Use the up and down arrows and press enter.");
	m.add_item("Light the lamp", "play");
	m.add_item("Options", "options");
	m.add_item("Exit", "exit");
	m.set_focused_item(0, false);
	m.run();
	speak("You chose " + (m.selected_item < 0 ? "nothing" : m.selected_item_id));
	wait(1500);
}
```

Going through it from the top:

* `add_ui_sound` writes one or two short notes and keeps the finished sound in a dictionary under a name. This is done once at the start, because generating a sound on each key press would be a waste.
* `play_ui` looks a name up and plays it. It stops the sound first, so holding down an arrow key gives a clean series of clicks.
* `game_menu` sets the names that every menu of the game shares, so no menu has to repeat them, and overrides `play`. When you have real recordings, delete the override and set `sounds_prefix = "sounds/"` and `sounds_suffix = ".ogg"` in the constructor. Nothing else changes.
* The second argument of `add_item` is an id. The program compares ids rather than positions, so you can insert an item later without renumbering anything.
* `set_focused_item(0, false)` puts the cursor on the first item without speaking. The introduction then reads the item after the text. Without this line, the player hears only the introduction and must press an arrow key to reach the first item. The property `focus_first_item` does something similar, but it returns to the first item each time the menu is introduced, which you won't want below.

Keep such sounds short and quiet. The player hears the click hundreds of times, always at the same moment as speech.

## Submenus, and the key that is pressed twice

A submenu is simply a function that runs another menu. When the function returns, the player is back in the menu that called it:

```nvgt
#include "menu.nvgt"

void help_menu() {
	menu m;
	m.intro_text = "Help";
	m.add_item("Keys", "keys");
	m.add_item("About the game", "about");
	m.add_item("Go back", "back");
	m.set_focused_item(0, false);
	while (true) {
		wait(5);
		if (m.monitor()) continue;
		string choice = m.selected_item_id;
		if (choice == "keys") speak("Space adds oil, O tells how much is left.");
		else if (choice == "about") speak("You are the keeper of a lighthouse.");
		else return; // Go back, or the escape key.
	}
}

void main() {
	show_window("Lantern Point");
	wait(50);
	menu m;
	m.intro_text = "Main menu";
	m.add_item("Help", "help");
	m.add_item("Exit", "exit");
	m.set_focused_item(0, false);
	while (true) {
		wait(5);
		m.automatic_intro = true;
		m.run();
		if (m.selected_item_id == "help") help_menu();
		else return;
	}
}
```

`automatic_intro` becomes false after the introduction has been spoken. Setting it to true again makes the main menu introduce itself when the player returns, so they know where they are. Because the menu object still exists, the cursor is where they left it. The help menu doesn't set it again, since there the answer is spoken and the player stays in the same place.

The `wait(5)` before `m.run()` is easy to overlook, and it matters. `key_pressed` stays true until the next `wait`, however often you ask. If the player leaves the help with escape and the main menu checks the keyboard before any `wait`, it sees the same escape and closes as well. In the other direction, one press of enter would choose "Help" and immediately also "Keys". So there is a rule for every screen you write: **after a screen closes and before the next one looks at the keyboard, call `wait` once.** Loops that begin with `wait`, like the one in `help_menu`, follow it automatically.

## Options that change with the arrows

A menu uses the up and down arrows and leaves left and right to you. That allows the usual kind of options screen, where each item is a setting and the value changes on the spot:

```nvgt
#include "menu.nvgt"

class game_option {
	string name;
	string[] values;
	int index;
	game_option(const string&in name, string[]@ values, int index) {
		this.name = name;
		this.values = values;
		this.index = index;
	}
	string get_value() const property { return values[index]; }
	string get_text() const property { return name + ": " + value; }
	bool change(int direction) {
		int wanted = index + direction;
		if (wanted < 0 or wanted >= int(values.length())) return false;
		index = wanted;
		return true;
	}
}

void main() {
	show_window("Options");
	wait(50);
	game_option@[] options = {
		game_option("Interface volume", {"off", "quiet", "medium", "loud"}, 2),
		game_option("Weather", {"calm", "normal", "storm"}, 1),
		game_option("Subtitles", {"no", "yes"}, 0)
	};
	menu m;
	m.intro_text = "Options. Change them with the left and right arrows.";
	for (uint i = 0; i < options.length(); i++) m.add_item(options[i].text);
	m.add_item("Go back");
	m.set_focused_item(0, false);
	while (true) {
		wait(5);
		if (!m.monitor()) return;
		int direction = 0;
		if (key_repeating(KEY_LEFT)) direction = -1;
		else if (key_repeating(KEY_RIGHT)) direction = 1;
		int position = m.focused_item;
		if (direction == 0 or position < 0 or position >= int(options.length())) continue;
		if (!options[position].change(direction)) continue; // Already the first or last value.
		m.set_item_text(position, options[position].text);
		speak(options[position].value);
	}
}
```

Here the program uses `monitor` instead of `run`. `monitor` does one round of work and returns true as long as the menu is open, so your own code can run in between.

* An option knows its name, its possible values and which one is chosen. `change` refuses to go past either end and tells you so, which is the moment to play an edge sound.
* `key_repeating` is true when the key goes down and then again and again while it is held, so a long list of values can be crossed quickly.
* After a change, `set_item_text` updates the item, but only the new value is spoken. The player just heard the name.
* Apply a setting immediately. A volume that changes only after leaving the menu has to be guessed.

Enter does the same as "Go back" in this menu. If you would rather have it move to the next value, check `m.selected_item` when `monitor` returns false, and leave the loop only for the last item or for -1.

## A login form

Now a screen with several controls. The interesting part isn't creating them but what happens when something is wrong:

```nvgt
#include "menu.nvgt"

// Returns what is wrong, or an empty string if everything is fine.
string check_login(const string&in name, const string&in password) {
	if (name.length() < 3) return "The name needs at least 3 characters.";
	if (password.length() < 8) return "The password needs at least 8 characters.";
	return "";
}

// Returns the name of the player, or an empty string if the form was canceled.
string login_form(const string&in last_name) {
	audio_form f;
	f.create_window("Log in", false);
	int name = f.create_input_box("&Name", last_name, "", 20);
	int password = f.create_input_box("&Password", "", "*", 64);
	int remember = f.create_checkbox("&Remember my name", true);
	int ok = f.create_button("&Log in", true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(last_name == "" ? name : password);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return "";
		if (!f.is_pressed(ok)) continue;
		string typed_name = f.get_text(name);
		typed_name.trim_whitespace_this();
		string error = check_login(typed_name, f.get_text(password));
		if (error == "") return typed_name;
		speak(error);
		f.focus(typed_name.length() < 3 ? name : password);
	}
	return "";
}

void main() {
	show_window("Lantern Point");
	wait(50);
	string name = login_form("");
	speak(name == "" ? "Canceled" : "Welcome, " + name);
	wait(1500);
}
```

* An ampersand in a caption makes the next letter a shortcut, so alt+P jumps to the password. The form announces it.
* The third argument of `create_input_box` hides the text behind stars, and the fourth limits its length.
* The second argument of `create_button` makes a button primary, which means that enter presses it from the text fields. The third makes it the one for escape.
* If the name is known already, the cursor starts in the password field. Small things like this decide whether logging in takes two seconds or ten.
* If something is wrong, the message is spoken, then the focus goes to the field that needs attention. `focus` doesn't interrupt, so the message is heard completely. Never empty the form because of an error.

`create_window` got the title "Log in" and false. With false the title of the window stays the name of the game, and the player only hears "Log in Dialog".

This program only checks the lengths. In an online game you would send the name and password to the server at this point, keep calling `f.monitor()` while you wait so that cancel still works, and show the server's answer in the same way as the errors here. Send a password only over an encrypted connection, and don't save it as readable text. Remembering the name is harmless, remembering the password isn't.

### The short way

If you only need a few answers, input_forms.nvgt does most of this for you:

```nvgt
#include "input_forms.nvgt"

void main() {
	show_window("Lantern Point");
	wait(50);
	input_form form("Create a keeper");
	form.add_text_field("name", "&Name", required = true);
	form.add_choice_field("weather", "&Weather", {"calm", "normal", "storm"}, true);
	dictionary@ answers;
	while (true) {
		wait(5);
		@answers = form.monitor();
		if (@answers != null) break;
		// The game could do some work here.
	}
	if (form.user_canceled) speak("Canceled");
	else {
		string name, weather;
		answers.get("name", name);
		answers.get("weather", weather);
		speak("%0 likes %1 weather".format(name, weather));
	}
	wait(1500);
}
```

`monitor` returns null while the player is still busy. When it returns a dictionary, the form is closed, and `user_canceled` tells you whether the answers are worth reading. If a required field is empty, the cursor goes there and the form says "invalid input". You can change that text through `invalid_input_message`. As soon as you need your own message for each problem, as in the login form, write the form yourself.

## A multi-line editor and a confirmation

A text field with several lines is the same control with one more argument. This one is the logbook of the lighthouse:

```nvgt
#include "menu.nvgt"

string logbook = "First night.\nNo ships.";

void logbook_editor() {
	audio_form f;
	f.create_window("Logbook", false);
	int text = f.create_input_box("&Entries", logbook, "", 0, false, true);
	int save = f.create_button("&Save");
	int close = f.create_button("Close", false, true);
	string before = f.get_text(text);
	f.focus(text);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(save)) {
			logbook = f.get_text(text);
			speak("Saved.");
			return;
		}
		if (f.is_pressed(close)) {
			if (f.get_text(text) == before or yes_no("Discard your changes?")) return;
			f.focus(text);
		}
	}
}

void main() {
	show_window("Lantern Point");
	wait(50);
	logbook_editor();
	wait(1000);
}
```

Two buttons, and neither of them is primary. In a multi-line field enter begins a new line, so there is no key that saves by accident. The player uses alt+S or goes to the button with tab.

`yes_no` from menu.nvgt asks the question. It puts the question itself in the list as the first item, before "yes" and "no", so the player can hear it again with the up arrow, and pressing enter too quickly does nothing but repeat it. Escape counts as no. Always word the question so that "no" is the harmless answer: "Discard your changes?" rather than "Keep your changes?".

Only ask if there is something to lose. The program remembers the text at the beginning and compares. It takes `before` from the control and not from the variable, because `get_text` returns lines separated by `\r\n`. A comparison with a text that has only `\n` would find a difference even if nothing was typed.

## A list that updates

A list of players, ships or open games changes while somebody is reading it. The simplest solution, clearing the list and filling it again, throws the player back to the beginning every time. The function in this program changes only what is different:

```nvgt
#include "form.nvgt"

// Makes a list show the given texts, but only touches the items that differ.
void update_list(audio_form& f, int list, string[]@ ids, string[]@ texts) {
	for (int i = f.get_list_count(list) - 1; i >= 0; i--) {
		if (ids.find(f.get_list_item_id(list, i)) < 0) f.delete_list_item(list, i, false, false);
	}
	for (uint i = 0; i < ids.length(); i++) {
		int position = f.get_list_index_by_id(list, ids[i]);
		if (position < 0) f.add_list_item(list, texts[i], ids[i], -1, false, false);
		else if (f.get_list_item(list, position) != texts[i]) f.edit_list_item(list, texts[i], position);
	}
}

void main() {
	show_window("Ships in sight");
	wait(50);
	string[] ids = {"7", "12", "15"};
	string[] names = {"Herring", "Northern Star", "Old Kate"};
	int[] miles = {4, 9, 12};
	int next_id = 16;
	audio_form f;
	f.create_window();
	int ships = f.create_list("&Ships");
	int close = f.create_button("Close", false, true);
	f.focus(ships);
	timer tide_timer;
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (tide_timer.elapsed < 2000 and f.get_list_count(ships) > 0) continue;
		tide_timer.restart();
		string[] texts;
		for (int i = int(ids.length()) - 1; i >= 0; i--) {
			if (--miles[i] > 0) continue;
			ids.remove_at(i); // It has passed.
			names.remove_at(i);
			miles.remove_at(i);
		}
		if (ids.length() < 3) {
			ids.insert_last("" + next_id++);
			names.insert_last("Fishing boat");
			miles.insert_last(random(5, 15));
		}
		for (uint i = 0; i < ids.length(); i++) texts.insert_last("%0, %1 miles".format(names[i], miles[i]));
		update_list(f, ships, ids, texts);
	}
}
```

The key is that each item has an id which never changes, even if its text does. First the items that no longer exist are removed, from the end to the beginning, so that removing one doesn't shift those still to be checked. Then new ones are added and changed ones edited. The two false arguments of `delete_list_item` mean: keep the cursor where it is, and don't speak about it. If the item under the cursor disappears, the cursor moves to the one before it.

Nothing is spoken when a distance changes. A player who wants to know presses an arrow key. Lists that talk by themselves every two seconds are unusable, so save speech for what is urgent.

## A chat window that keeps the game running

In a game that others are playing too, opening a window mustn't stop the world. There are two ways to get this right, and this program uses both:

```nvgt
#include "menu.nvgt"

class lighthouse {
	double oil = 100;
	timer oil_timer, chat_timer;
	string[] chat; // Everything said so far.

	void update() {
		oil -= oil_timer.elapsed / 1000.0; // One unit each second.
		oil_timer.restart();
		if (oil < 0) oil = 0;
		if (chat_timer.elapsed > 10000) {
			chat_timer.restart();
			receive("Maren", "All quiet over here."); // Stands for something that arrived from a server.
		}
	}
	void receive(const string&in from, const string&in text) {
		chat.insert_last(from + ": " + text);
		speak(chat[chat.length() - 1], false);
	}
}
lighthouse world;
bool update_world_in_forms(audio_form@ f) {
	world.update();
	return false; // Let the form do its own work too.
}

void chat_window() {
	audio_form f;
	f.create_window("Radio", false);
	int message = f.create_input_box("&Message", "", "", 200);
	int history = f.create_input_box("&History", join(world.chat, "\n"), "", 0, true, true);
	int send = f.create_button("&Send", true);
	int close = f.create_button("Close", false, true);
	uint shown = world.chat.length();
	f.focus(message);
	while (true) {
		wait(5);
		f.monitor(); // Also updates the world.
		for (; shown < world.chat.length(); shown++) f.add_text(history, (shown > 0 ? "\n" : "") + world.chat[shown]);
		if (f.is_pressed(close)) return;
		if (f.is_pressed(send)) {
			string text = f.get_text(message);
			text.trim_whitespace_this();
			f.set_text(message, "");
			if (text != "") world.receive("You", text);
			f.focus_silently(message);
		}
	}
}

void main() {
	@audioform_default_background_callback = update_world_in_forms;
	show_window("Lantern Point");
	wait(50);
	speak("Space adds oil, O tells how much is left, C opens the radio, escape ends the game.");
	while (true) {
		wait(5);
		world.update();
		if (key_pressed(KEY_SPACE)) world.oil = 100;
		if (key_pressed(KEY_O)) speak("Oil: " + floor(world.oil));
		if (key_pressed(KEY_C)) {
			chat_window();
			speak("Back at the lamp.");
			continue; // The escape key that closed the chat is still pressed in this round.
		}
		if (key_pressed(KEY_ESCAPE) and yes_no("Leave the lighthouse?")) return;
	}
}
```

The first way is plain: the loop of `chat_window` does everything that has to go on. That is enough for forms that you write yourself.

But `yes_no` has a loop of its own that you can't change, and so do `menu::run`, the virtual dialogs and `input_form::run`. For these there is `audioform_default_background_callback`. Every form that is created after you set it calls this function at the start of each `monitor`, and all of the tools just mentioned are built on forms. So the lamp keeps burning during "Leave the lighthouse?", and with real networking the connection would stay alive as well.

There are three things to know about such a callback:

* It must return false. True tells the form to skip its own work in this round.
* It may be called more than once in a round, or by several forms in turn. `update` therefore measures time with timers and never counts calls.
* It must not open another menu or form. If something in it has to ask the player a question, set a variable there and ask in the main loop.

Now the chat itself:

* The history is a read-only field with several lines, so it can be read with all of the usual keys and copied. `add_text` adds to the end without moving the player's cursor, so a new message doesn't disturb somebody who is reading an old one.
* `shown` counts how many messages are already in the field. Messages can arrive at any time, also while the window is closed, so the window catches up from the list in `world`.
* New messages are spoken with false as the second argument, which lets the current speech finish. If they interrupted, two messages arriving together would leave only one audible.
* After sending, the field is emptied and `focus_silently` returns to it without speaking. This matters when the player used the send button.
* After the chat closes, the main loop uses `continue`. The escape key is still pressed at that moment, and without this line the same press would also ask to leave the game.

The keys of the game are only read in the main loop. While the chat is open that loop is waiting, so writing "cool" doesn't open the radio.

To add a list of who is online, use `update_list` from the last part, but call it about once a second rather than in every round. The complete program does this.

## Translating all of it

Translate from the beginning even if you only have one language, because searching for hundreds of sentences later is no fun. i18n.nvgt keeps the texts apart from the code:

```nvgt
#include "i18n.nvgt"
#include "menu.nvgt"

void main() {
	default_translator.load_string("en", """{
		"yes": "Yes", "no": "No", "leave": "Leave the lighthouse?",
		"greeting": "Good evening, {name}.",
		"ships": {"=0": "no ships", "one": "{n} ship", "other": "{n} ships"}
	}""");
	default_translator.load_string("fr", """{
		"yes": "Oui", "no": "Non", "leave": "Quitter le phare ?",
		"greeting": "Bonsoir, {name}.",
		"ships": {"=0": "aucun bateau", "one": "{n} bateau", "other": "{n} bateaux"},
		"ui": {"Button": "Bouton", "Edit": "Édition", "List": "Liste", "Blank": "Vide"}
	}""");
	default_translator.set_language("fr");
	@form_text_translator = tr_ui; // For what the includes say by themselves.
	show_window("Lantern Point");
	wait(50);
	speak(tr("greeting", {{"name", "Maren"}}) + " " + trn("ships", 3));
	wait(3000); // The question would interrupt it.
	yes_no(tr("leave"), null, tr("yes"), tr("no"));
}
```

* `tr` returns a text by its key. Values are inserted by name, so each language can put them where its grammar wants them. Never join a sentence from pieces.
* `trn` chooses the right form for a number. English needs two forms, but other languages need up to six, and the class knows their rules. `=0` is an exact number.
* The includes also say things by themselves, such as "Button" or "Blank". `@form_text_translator = tr_ui;` sends these through the translator too. Their keys are the English texts in a group called `ui`. If one is missing, it stays in English.
* `yes_no` takes the words for its two answers as arguments, or you can translate "yes" and "no" in the `ui` group. Its second argument is the menu to use, and null means a new one.

Shortcuts belong to the texts, because "&Password" and "Mot de &passe" need different letters. Within one form, no letter should be used twice.

To find what is still untranslated, play through your game and then look at `default_translator.get_missing()`. It returns every key that was asked for and not found. In a finished game, put each language in a file of its own and load it with `default_translator.load`.

## The complete interface

This is everything together: the menu with sounds, a volume option that applies to these sounds, login, logbook, chat with a list of keepers, confirmations, and English and French texts. The settings class stores the options, the name and the logbook, so they are still there the next time.

```nvgt
#include "form.nvgt"
#include "i18n.nvgt"
#include "menu.nvgt"
#include "settings.nvgt"

// ---- Sounds, all generated ----
dictionary ui_sounds;
int sound_level = 8; // From 0 to 10.

void add_ui_sound(const string&in name, const string&in first, const string&in second, int ms) {
	tone_synth synth;
	synth.waveform_type = 3; // Sine wave.
	synth.volume = -12;
	synth.note_ms(first, ms);
	synth.rest_ms(ms);
	if (second != "") {
		synth.note_ms(second, ms);
		synth.rest_ms(ms);
	}
	ui_sounds.set(name, @synth.write_wave_sound());
}
void create_ui_sounds() {
	add_ui_sound("move", "A5", "", 30);
	add_ui_sound("select", "A5", "E6", 60);
	add_ui_sound("edge", "A3", "", 60);
	add_ui_sound("open", "E5", "A5", 80);
	add_ui_sound("close", "A5", "E5", 80);
	add_ui_sound("message", "C6", "C6", 50);
	add_ui_sound("warning", "D4", "C4", 150);
}
bool play_ui(const string&in name) {
	sound@ s;
	if (sound_level == 0 or !ui_sounds.get(name, @s) or @s == null) return false;
	s.volume = (sound_level - 10) * 3; // Decibels, 0 is the loudest.
	s.stop();
	return s.play();
}

// ---- A menu with those sounds ----
class game_menu : menu {
	game_menu(const string&in intro = "") {
		super();
		intro_text = intro;
		click_sound = "move";
		select_sound = "select";
		edge_sound = "edge";
		open_sound = "open";
		close_sound = "close";
	}
	bool play(const string&in name) override { return play_ui(name); }
}

// ---- The world, which never waits for the interface ----
class lighthouse {
	bool running = false;
	double oil = 100;
	timer oil_timer, chat_timer;
	string[] chat; // Everything said so far.
	string[] keepers = {"Maren", "Tobias"};
	private bool warned = false;

	void start() {
		running = true;
		oil = 100;
		warned = false;
		chat.resize(0);
		oil_timer.restart();
		chat_timer.restart();
	}
	// Uses timers only, so it doesn't matter how often or from where it is called.
	void update() {
		if (!running) return;
		oil -= oil_timer.elapsed / 1000.0; // One unit each second.
		oil_timer.restart();
		if (oil < 0) oil = 0;
		if (oil < 20 and !warned) {
			warned = true;
			play_ui("warning");
			speak(tr("game.low"), false);
		}
		if (chat_timer.elapsed > 15000) {
			chat_timer.restart();
			// Stands for something that arrived from a server.
			receive(keepers[random(0, keepers.length() - 1)], tr("chat.sample"));
		}
	}
	void receive(const string&in from, const string&in text) {
		string line = tr("chat.line", {{"name", from}, {"text", text}});
		chat.insert_last(line);
		play_ui("message");
		speak(line, false);
	}
	void refill() {
		oil += 10;
		if (oil > 100) oil = 100;
		if (oil >= 20) warned = false;
	}
}
lighthouse world;
bool update_world_in_forms(audio_form@ f) {
	world.update();
	return false; // Let the form do its own work too.
}

// ---- Options ----
settings config;
string player_name;
string logbook;

class game_option {
	string id;
	string[] values;
	int index;
	game_option(const string&in id, string[]@ values, const string&in current) {
		this.id = id;
		this.values = values;
		index = this.values.find(current);
		if (index < 0) index = 0;
	}
	string get_value() const property { return values[index]; }
	string get_value_text() const property {
		string key = "values." + id + "." + value;
		return default_translator.exists(key) ? tr(key) : value;
	}
	string get_text() const property { return tr("options." + id, {{"value", value_text}}); }
	bool change(int direction) {
		int wanted = index + direction;
		if (wanted < 0 or wanted >= int(values.length())) return false;
		index = wanted;
		return true;
	}
}

void apply_option(game_option@ o) {
	if (o.id == "volume") sound_level = parse_int(o.value);
	else if (o.id == "language") default_translator.set_language(o.value);
	config.write_string(o.id, o.value);
}
void options_menu() {
	game_option@[] options = {
		game_option("volume", {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, "" + sound_level),
		game_option("difficulty", {"calm", "normal", "storm"}, config.read_string("difficulty", "normal")),
		game_option("language", {"en", "fr"}, default_translator.language)
	};
	game_menu m(tr("options.intro"));
	for (uint i = 0; i < options.length(); i++) m.add_item(options[i].text);
	m.add_item(tr("menu.back"));
	m.set_focused_item(0, false);
	while (true) {
		wait(5);
		if (!m.monitor()) return;
		int direction = 0;
		if (key_repeating(KEY_LEFT)) direction = -1;
		else if (key_repeating(KEY_RIGHT)) direction = 1;
		int position = m.focused_item;
		if (direction == 0 or position < 0 or position >= int(options.length())) continue;
		game_option@ o = options[position];
		if (!o.change(direction)) {
			play_ui("edge");
			continue;
		}
		apply_option(o);
		play_ui("move");
		speak(o.value_text);
		// The language changes the other items too.
		for (uint i = 0; i < options.length(); i++) m.set_item_text(i, options[i].text);
		m.set_item_text(options.length(), tr("menu.back"));
	}
}

// ---- Logging in ----
// Returns the key of an error message, or an empty string if everything is fine.
string check_login(const string&in name, const string&in password) {
	if (name.length() < 3) return "login.short_name";
	if (password.length() < 8) return "login.short_password";
	return "";
}
bool login_form() {
	audio_form f;
	f.create_window(tr("login.title"), false);
	int name = f.create_input_box(tr("login.name"), config.read_string("name"), "", 20);
	int password = f.create_input_box(tr("login.password"), "", "*", 64);
	int remember = f.create_checkbox(tr("login.remember"), config.read_bool("remember", true));
	int ok = f.create_button(tr("login.ok"), true);
	int cancel = f.create_button(tr("login.cancel"), false, true);
	f.focus(f.get_text(name) == "" ? name : password);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return false;
		if (!f.is_pressed(ok)) continue;
		string typed_name = f.get_text(name);
		typed_name.trim_whitespace_this();
		string error = check_login(typed_name, f.get_text(password));
		if (error != "") {
			play_ui("edge");
			speak(tr(error));
			f.focus(error == "login.short_name" ? name : password);
			continue;
		}
		player_name = typed_name;
		config.write_bool("remember", f.is_checked(remember));
		if (f.is_checked(remember)) config.write_string("name", player_name);
		else config.remove_value("name");
		return true;
	}
	return false;
}

// ---- The logbook, a multi-line editor ----
void logbook_editor() {
	audio_form f;
	f.create_window(tr("logbook.title"), false);
	int text = f.create_input_box(tr("logbook.text"), logbook, "", 0, false, true);
	int save = f.create_button(tr("logbook.save"));
	int close = f.create_button(tr("logbook.close"), false, true);
	string before = f.get_text(text);
	f.focus(text);
	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(save)) {
			logbook = f.get_text(text);
			config.write_string("logbook", string_base64_encode(logbook));
			speak(tr("logbook.saved"));
			return;
		}
		if (f.is_pressed(close)) {
			if (f.get_text(text) == before or yes_no(tr("logbook.discard"), game_menu(), tr("yes"), tr("no"))) return;
			f.focus(text);
		}
	}
}

// ---- The keepers, a list that updates ----
void update_list(audio_form& f, int list, string[]@ ids, string[]@ texts) {
	for (int i = f.get_list_count(list) - 1; i >= 0; i--) {
		if (ids.find(f.get_list_item_id(list, i)) < 0) f.delete_list_item(list, i, false, false);
	}
	for (uint i = 0; i < ids.length(); i++) {
		int position = f.get_list_index_by_id(list, ids[i]);
		if (position < 0) f.add_list_item(list, texts[i], ids[i], -1, false, false);
		else if (f.get_list_item(list, position) != texts[i]) f.edit_list_item(list, texts[i], position);
	}
}

// ---- The chat window ----
void chat_window() {
	audio_form f;
	f.create_window(tr("chat.title"), false);
	int message = f.create_input_box(tr("chat.message"), "", "", 200);
	int history = f.create_input_box(tr("chat.history"), join(world.chat, "\n"), "", 0, true, true);
	int people = f.create_list(tr("chat.people"));
	int send = f.create_button(tr("chat.send"), true);
	int close = f.create_button(tr("chat.close"), false, true);
	uint shown = world.chat.length();
	timer list_timer;
	update_list(f, people, world.keepers, world.keepers);
	f.focus(message);
	while (world.running) {
		wait(5);
		f.monitor(); // Also updates the world.
		for (; shown < world.chat.length(); shown++) f.add_text(history, (shown > 0 ? "\n" : "") + world.chat[shown]);
		if (list_timer.elapsed > 1000) {
			list_timer.restart();
			update_list(f, people, world.keepers, world.keepers);
		}
		if (f.is_pressed(close)) return;
		if (f.is_pressed(send)) {
			string text = f.get_text(message);
			text.trim_whitespace_this();
			f.set_text(message, "");
			if (text != "") world.receive(player_name, text);
			f.focus_silently(message);
		}
	}
}

// ---- Playing ----
void play_game() {
	world.start();
	speak(tr("game.start", {{"name", player_name}}));
	while (true) {
		wait(5);
		world.update();
		if (key_pressed(KEY_SPACE)) {
			world.refill();
			play_ui("move");
		}
		if (key_pressed(KEY_O)) speak(trn("game.oil", floor(world.oil)));
		if (key_pressed(KEY_C)) {
			chat_window();
			speak(tr("game.back"));
			continue; // The escape key that closed the chat is still pressed in this round.
		}
		if (key_pressed(KEY_ESCAPE) and yes_no(tr("game.leave"), game_menu(), tr("yes"), tr("no"))) break;
	}
	world.running = false;
}

// ---- Menus ----
void fill_main_menu(game_menu& m) {
	int position = m.focused_item;
	m.delete_all_items();
	m.intro_text = tr("menu.intro");
	m.add_item(tr("menu.play"), "play");
	m.add_item(tr("menu.logbook"), "logbook");
	m.add_item(tr("menu.options"), "options");
	m.add_item(tr("menu.exit"), "exit");
	m.set_focused_item(position < 0 ? 0 : position, false);
}
void main_menu() {
	game_menu m;
	while (true) {
		fill_main_menu(m);
		m.automatic_intro = true;
		wait(5); // So that the key which closed the last screen isn't seen again.
		m.run();
		string choice = m.selected_item_id;
		if (choice == "play") {
			if (login_form()) play_game();
		} else if (choice == "logbook") logbook_editor();
		else if (choice == "options") options_menu();
		else if (yes_no(tr("menu.really_exit"), game_menu(), tr("yes"), tr("no"))) return; // Exit, or the escape key.
	}
}

// ---- Texts ----
void load_texts() {
	default_translator.load_string("en", """{
		"yes": "Yes", "no": "No",
		"menu": {"intro": "Main menu. Use the up and down arrows and press enter.", "play": "Light the lamp", "logbook": "Logbook",
			"options": "Options", "exit": "Exit", "back": "Go back", "really_exit": "Do you want to exit?"},
		"options": {"intro": "Options. Change them with the left and right arrows.", "volume": "Interface volume: {value}",
			"difficulty": "Weather: {value}", "language": "Language: {value}"},
		"values": {"difficulty": {"calm": "calm", "normal": "normal", "storm": "storm"}, "language": {"en": "English", "fr": "Français"}},
		"login": {"title": "Log in", "name": "&Name", "password": "&Password", "remember": "&Remember my name", "ok": "&Log in", "cancel": "Cancel",
			"short_name": "The name needs at least 3 characters.", "short_password": "The password needs at least 8 characters."},
		"logbook": {"title": "Logbook", "text": "&Entries", "save": "&Save", "close": "Close", "saved": "Saved.", "discard": "Discard your changes?"},
		"chat": {"title": "Radio", "message": "&Message", "history": "&History", "people": "&Keepers", "send": "&Send", "close": "Close",
			"line": "{name}: {text}", "sample": "All quiet over here."},
		"game": {"start": "The lamp is burning, {name}. Space adds oil, O tells how much is left, C opens the radio.", "back": "Back at the lamp.",
			"low": "The oil is running low!", "leave": "Leave the lighthouse?", "oil": {"one": "{n} unit of oil", "other": "{n} units of oil"}}
	}""");
	default_translator.load_string("fr", """{
		"yes": "Oui", "no": "Non",
		"menu": {"intro": "Menu principal. Utilisez les flèches haut et bas, puis entrée.", "play": "Allumer la lampe", "logbook": "Journal",
			"options": "Options", "exit": "Quitter", "back": "Retour", "really_exit": "Voulez-vous quitter ?"},
		"options": {"intro": "Options. Changez-les avec les flèches gauche et droite.", "volume": "Volume de l'interface : {value}",
			"difficulty": "Météo : {value}", "language": "Langue : {value}"},
		"values": {"difficulty": {"calm": "calme", "normal": "normale", "storm": "tempête"}},
		"login": {"title": "Connexion", "name": "&Nom", "password": "Mot de &passe", "remember": "&Retenir mon nom", "ok": "&Connexion", "cancel": "Annuler",
			"short_name": "Le nom doit avoir au moins 3 caractères.", "short_password": "Le mot de passe doit avoir au moins 8 caractères."},
		"logbook": {"title": "Journal", "text": "&Notes", "save": "&Enregistrer", "close": "Fermer", "saved": "Enregistré.", "discard": "Abandonner vos modifications ?"},
		"chat": {"title": "Radio", "message": "&Message", "history": "&Historique", "people": "&Gardiens", "send": "&Envoyer", "close": "Fermer",
			"line": "{name} : {text}", "sample": "Tout est calme ici."},
		"game": {"start": "La lampe brûle, {name}. Espace ajoute de l'huile, O dit ce qu'il en reste, C ouvre la radio.", "back": "De retour à la lampe.",
			"low": "Il n'y a presque plus d'huile !", "leave": "Quitter le phare ?", "oil": {"one": "{n} unité d'huile", "other": "{n} unités d'huile"}},
		"ui": {"%0 Dialog": "Dialogue %0", "Button": "Bouton", "Edit": "Édition", "Edit Multi Line": "Édition multiligne", "Read Only %0": "%0 en lecture seule",
			"List": "Liste", "Blank": "Vide", "Space": "Espace", "Alt+%0": "Alt+%0", "Star": "Étoile", "Capital %0": "Majuscule %0", "%0 Characters Hidden": "%0 caractères masqués",
			"Check Box Checked": "Case cochée", "Check Box Not Checked": "Case non cochée"}
	}""");
}

void main() {
	if (!config.setup("Example Games", "Lantern Point", false)) {
		alert("Lantern Point", "The settings can't be read.");
		return;
	}
	load_texts();
	string language = config.read_string("language");
	if (language == "") {
		string[]@ locales = get_preferred_locales();
		language = locales.length() > 0 ? locales[0] : "en";
	}
	if (!default_translator.set_language(language)) default_translator.set_language("en");
	@form_text_translator = tr_ui;
	@audioform_default_background_callback = update_world_in_forms;
	sound_level = parse_int(config.read_string("volume", "8"));
	logbook = string_base64_decode(config.read_string("logbook"));
	create_ui_sounds();
	show_window("Lantern Point");
	wait(50); // Give screen readers time to speak the title.
	main_menu();
}
```

A few things only appear once the parts are joined:

* **One world, one callback.** `world.update` does nothing while no game is running, so the callback can stay in place all the time, also in the main menu.
* **The main menu is refilled each time it is shown,** because the language may have changed in the options. `fill_main_menu` remembers the position first and restores it.
* **Options store words, not positions.** The file contains `difficulty=storm`, not a 2 that would mean something else if you added a value one day. What the player hears comes from the translations, and a value without one, such as a volume of 7, is spoken as it is.
* **The volume is a number from 0 to 10,** converted to decibels in `play_ui`, three for each step. Level 0 plays nothing at all.
* **The logbook is saved in base64.** The ini format can't hold line breaks. You could also choose the json format, which can.
* **The difficulty is stored but doesn't do anything yet.** A good first exercise is to let the storm burn oil faster: read the value in `start` and multiply by it in `update`.

## Checklist

Before you call an interface finished, go through it with these questions:

1. Can every screen be left with escape, and does it then lead back to where the player came from?
2. If you press enter or escape once, does exactly one thing happen? If not, a `wait` or a `continue` is missing.
3. Does anything unsaved disappear without a question?
4. Does the game go on, or pause on purpose, on every screen? Stay in each one for a minute and check.
5. After an error, is the cursor on the field that caused it, with everything else still filled in?
6. Do all screens still make sense in the second language, including the shortcuts?
7. Can you use all of it with the screen turned off?

If your game should also run on phones, continue with Making Games for Phones and Touch Screens, which shows how these same menus are operated with gestures. The reference of each include describes the many functions that this tutorial didn't need.

# Input Cookbook

## About this page
This page is a collection of short programs, each of which solves one problem with the keyboard, the mouse, a gamepad or a motion sensor. You can read it from beginning to end, because later recipes build on earlier ones, or go straight to the one you need.

Every recipe is a complete program. Copy it into a file with the extension .nvgt and run it. Most of them put the interesting part into a small class or function, so that you can carry that part into your own game and leave the rest behind. None of them needs a sound file. Where a sound matters, the program creates one with `tone_synth`.

You should know the basics of the language and have read the section about input in the User Interface and Accessibility Tutorial. For menus and dialogs, see the same tutorial and the pages about menu.nvgt and form.nvgt. For touch screens, see the pages about touch.nvgt and touch_gestures.nvgt.

### What happens in one round of the loop
Nearly every recipe has the same shape: a loop that calls `wait(5)` and then asks what the player did. Three facts explain most surprises with input.

First, new input only arrives during `wait` or `refresh_window`. Between two calls, nothing changes. So call `wait` once in each round, and look at the input after it.

Second, `key_pressed`, `key_released` and `key_repeating` normally give each answer only once. After `key_pressed(KEY_SPACE)` has returned true, the next call returns false until the player presses space again. If two parts of your program need the answer, store it in a variable. The page about `legacy_input_mode` describes the alternative.

Third, `key_down` tells you how the key is at this moment. If a key goes down and up again within a single `wait`, `key_down` never sees it, but `key_pressed` still reports the press. Some screen readers and virtual keyboards produce such short presses. For something that must not be missed, rely on `key_pressed`.

### Time in the recipes
Many recipes measure time, for example to recognize a double tap. The classes don't look at the clock themselves. They receive the current time as an argument, which is the result of `ticks()`, a number of milliseconds. This costs you a few more characters, and in return you can test the class without pressing a key, as the last recipe shows.

## Keyboard recipes

### Press, hold and let go
The three basic questions are whether a key was pressed, whether it is held, and whether it was released. This pump uses all of them. L switches a lamp, which should happen once per press. Space pumps for as long as it is held. When it is released, the program reports the result.

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Water pump");
	speak("Press L to switch the lamp. Hold space to pump, and let go to hear how much water you have. Escape exits.");
	bool lamp = false;
	int water = 0;
	timer stroke;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_L)) {
			lamp = !lamp;
			speak(lamp ? "Lamp on" : "Lamp off");
		}
		if (key_down(KEY_SPACE) and stroke.elapsed >= 300) {
			stroke.restart();
			water++;
		}
		if (key_released(KEY_SPACE)) speak(water + (water == 1 ? " liter" : " liters"));
	}
}
```

If you used `key_down` for the lamp, it would switch on and off about 200 times per second, and end up in a random state. If you used `key_pressed` for the pump, the player would have to hammer the space bar.

The timer is what gives the pump its speed. Never count rounds of the loop instead, because their length differs from one computer to another.

### Walk with two opposite keys
What should happen when the player holds left and right at the same time? This isn't as rare as it sounds. Somebody who quickly changes direction presses the new key before the old one is quite up. If your program always prefers left, turning right feels sluggish. The best rule is that the key pressed last wins.

```nvgt
#include "speech.nvgt"

// Turns two opposite keys into -1, 0 or 1. If both are held, the one that was pressed last wins.
class opposite_keys {
	int current = 0;
	private bool both = false;
	int update(bool negative, bool positive) {
		if (negative and positive) {
			if (!both) current = -current; // The second key has just joined the first.
			both = true;
			return current;
		}
		both = false;
		if (negative) current = -1;
		else if (positive) current = 1;
		else current = 0;
		return current;
	}
}

void main() {
	show_window("Corridor");
	speak("Walk with the left and right arrows. Hold shift to run. Escape exits.");
	opposite_keys walking;
	int position = 10;
	timer step;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int direction = walking.update(key_down(KEY_LEFT), key_down(KEY_RIGHT));
		int step_time = 400;
		if (key_down(KEY_LSHIFT) or key_down(KEY_RSHIFT)) step_time = 220;
		if (direction == 0 or step.elapsed < step_time) continue;
		step.restart();
		int target = position + direction;
		if (target < 0 or target > 20) speak("Wall");
		else {
			position = target;
			speak("" + position); // A real game would play a footstep.
		}
	}
}
```

The first step happens at once, because the timer has been running since the player's last step. Compare the time with a number that you can change, like `step_time` here, and running, wading through water or being wounded only needs another number.

### Repeat at your own speed
`key_repeating` uses the speed that the player has chosen in the settings of their system. That is right for lists. But it can't be used for a gamepad, and sometimes you want to control the speed yourself. This class turns anything that is held into a series of pulses: one at once, one after a delay, and then more in regular intervals.

```nvgt
#include "speech.nvgt"

// Returns true when something is pressed, and then again and again while it's held.
class repeater {
	int first_delay, next_delay; // In milliseconds.
	private bool was_down = false;
	private uint64 next_time = 0;
	repeater(int first_delay = 450, int next_delay = 120) {
		this.first_delay = first_delay;
		this.next_delay = next_delay;
	}
	bool update(bool down, uint64 now) {
		bool pulse = false;
		if (down and !was_down) {
			pulse = true;
			next_time = now + first_delay;
		} else if (down and now >= next_time) {
			pulse = true;
			next_time = now + next_delay;
		}
		was_down = down;
		return pulse;
	}
}

void main() {
	show_window("Volume");
	speak("Hold the up or down arrow to change the volume. Escape exits.");
	repeater up, down;
	int volume = 50;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int change = 0;
		if (up.update(key_down(KEY_UP), ticks())) change += 5;
		if (down.update(key_down(KEY_DOWN), ticks())) change -= 5;
		if (change == 0) continue;
		volume = clamp(volume + change, 0, 100);
		speak(volume + " percent");
	}
}
```

Each key needs its own object, because each one remembers when its key went down. Call `update` in every round, even while the key isn't held. Otherwise the object doesn't notice that it was released.

Form.nvgt contains a version of `key_repeating` with two more arguments, for the interval and the first delay, which is enough if you only need this for keys.

### Shortcuts with control, shift and alt
Control+S should save, while S alone does something else. Two mistakes are common here. The first is to check S before control+S. The first check uses up the press, and the second one never sees it. The second mistake is to only check whether control is down. Then control+shift+S and control+alt+S save as well, although the player meant something else.

```nvgt
#include "speech.nvgt"

// Reduces the state of the keyboard to the modifiers that matter for shortcuts, without the lock keys and without the difference between left and right.
int held_modifiers() {
	int held = 0;
	if ((keyboard_modifiers & KEYMOD_CTRL) != 0) held |= KEYMOD_CTRL;
	if ((keyboard_modifiers & KEYMOD_SHIFT) != 0) held |= KEYMOD_SHIFT;
	if ((keyboard_modifiers & KEYMOD_ALT) != 0) held |= KEYMOD_ALT;
	if ((keyboard_modifiers & KEYMOD_GUI) != 0) held |= KEYMOD_GUI;
	return held;
}
// True if the key was pressed with exactly these modifiers. The modifiers are checked first, so that a press isn't used up by the wrong shortcut.
bool shortcut(int key, int modifiers = KEYMOD_NONE) {
	return held_modifiers() == modifiers and key_pressed(key);
}

void main() {
	show_window("Shortcuts");
	speak("Try S, control S, and control shift S. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (shortcut(KEY_S)) speak("Status: all is well");
		if (shortcut(KEY_S, KEYMOD_CTRL)) speak("Game saved");
		if (shortcut(KEY_S, KEYMOD_CTRL | KEYMOD_SHIFT)) speak("Game saved under a new name");
	}
}
```

The order inside `shortcut` matters. `and` doesn't evaluate its second part if the first is false, so `key_pressed` is only called when the modifiers fit. That's why these three lines can be in any order.

Don't use shortcuts for actions in the heat of a game. One key is faster than two, and some players only have one hand free. Shortcuts are good for things like saving, options and statistics.

### Leave the game with alt+F4
In a script with a `main` function, nothing happens by itself when the player presses alt+F4. Since players expect it to work everywhere, put the check into a function that replaces `wait` in all your loops. Then no screen of your game can forget it.

```nvgt
#include "speech.nvgt"

int coins = 0;

// Call this instead of wait in every loop of the game.
void game_wait(int ms = 5) {
	wait(ms);
	if ((keyboard_modifiers & KEYMOD_ALT) != 0 and key_pressed(KEY_F4)) exit();
}
// NVGT calls this function whenever the program ends through exit.
void on_exit() {
	file_put_contents("coins.txt", "" + coins);
}

void main() {
	if (file_exists("coins.txt")) coins = parse_int(file_get_contents("coins.txt"));
	show_window("Coins");
	speak("You have " + coins + " coins. Press space to find another one, or alt F4 to exit.");
	while (true) {
		game_wait();
		if (key_pressed(KEY_SPACE)) speak((++coins) + " coins");
	}
}
```

Saving in `on_exit` means that it happens no matter from where the program is closed. In a finished game, save in the player's own folder rather than next to the program. The recipe about configurable keys shows how settings.nvgt does this.

### Read a line of text
Key codes describe positions on the keyboard, not letters. Somebody with a French keyboard who presses the key for the letter a causes `KEY_Q`. Therefore, never build text from key codes. `get_characters` returns the text that was really typed, with the right layout, capital letters and accents.

The function below is a small input line such as a chat could use. It returns the text after enter, or an empty string after escape.

```nvgt
#include "speech.nvgt"

string character_name(const string&in character) {
	if (character == " ") return "space";
	if (character == ".") return "period";
	if (character == ",") return "comma";
	if (character == "?") return "question mark";
	if (character == "!") return "exclamation mark";
	return character;
}

string read_line(const string&in prompt, uint maximum = 100) {
	string text;
	get_characters(); // Forget what was typed before.
	start_text_input(); // Shows the keyboard on phones. Harmless elsewhere.
	speak(prompt);
	while (true) {
		wait(5);
		string typed = get_characters();
		if (!typed.empty()) {
			if (text.length() + typed.length() > maximum) speak("The line is full");
			else {
				text += typed;
				speak(character_name(typed));
			}
		}
		if (key_repeating(KEY_BACK) and !text.empty()) {
			int start = utf8prev(text, text.length()); // A character can consist of several bytes.
			speak(character_name(text.substr(start)) + " deleted");
			text = text.substr(0, start);
		}
		if (key_pressed(KEY_UP)) speak(text.empty() ? "Empty" : text); // Read the whole line again.
		if (key_pressed(KEY_ESCAPE)) {
			text = "";
			break;
		}
		if (key_pressed(KEY_RETURN) or key_pressed(KEY_NUMPAD_ENTER)) break;
	}
	if (SCREEN_KEYBOARD_SUPPORTED) stop_text_input();
	return text;
}

void main() {
	show_window("Chat");
	while (true) {
		string message = read_line("Type a message and press enter, or press escape to exit.");
		if (message.empty()) return;
		speak("You said: " + message);
		wait(1500);
	}
}
```

The limit is counted in bytes, not in letters, since a letter with an accent takes more than one byte.

This is fine for a chat line. If the player should be able to move a cursor, select, copy and paste, use a text field of audio_ui.nvgt instead of extending this function.

### Double tap
A double tap is a second press shortly after the first. The class remembers when the last press was and compares.

```nvgt
#include "speech.nvgt"

class double_tap {
	int maximum_gap; // Milliseconds between the two presses.
	private uint64 last = 0;
	private bool waiting = false;
	double_tap(int maximum_gap = 300) { this.maximum_gap = maximum_gap; }
	// Call this once for each press. Returns true if it is the second one of a double tap.
	bool press(uint64 now) {
		if (waiting and now - last <= uint64(maximum_gap)) {
			waiting = false; // A third quick press begins a new pair.
			return true;
		}
		waiting = true;
		last = now;
		return false;
	}
}

void main() {
	show_window("Dodge");
	speak("Press right to step. Tap it twice quickly to dash. Escape exits.");
	double_tap dash;
	int position = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_RIGHT)) continue;
		if (dash.press(ticks())) {
			position += 4;
			speak("Dash, " + position);
		} else {
			position++;
			speak("" + position);
		}
	}
}
```

The first tap already makes a step here, and the second adds a dash. This is deliberate. If the first tap did something entirely different, such as opening a door, the program would have to wait for 300 milliseconds before opening it, just to find out whether a second tap follows. Everything would feel slow. So choose actions where the double tap is more of the same.

Double taps are difficult for some players. Let them change `maximum_gap`, and offer a separate key that does the same.

### Short press and long press
One key can have two meanings: a short press reads the name of an object, and a long one its whole description. The long press is reported as soon as the time is over, while the key is still down, so that the player knows when to let go. The short press can only be reported on release.

```nvgt
#include "speech.nvgt"

enum press_result { PRESS_NONE, PRESS_SHORT, PRESS_LONG }

class long_press {
	int threshold; // Milliseconds from which a press is long.
	private bool was_down = false, reported = false;
	private uint64 since = 0;
	long_press(int threshold = 500) { this.threshold = threshold; }
	press_result update(bool down, uint64 now) {
		press_result result = PRESS_NONE;
		if (down and !was_down) {
			since = now;
			reported = false;
		} else if (down and !reported and now - since >= uint64(threshold)) {
			reported = true;
			result = PRESS_LONG;
		} else if (!down and was_down and !reported) result = PRESS_SHORT;
		was_down = down;
		return result;
	}
}

void main() {
	show_window("Museum");
	speak("Press space for the name of the exhibit, or hold it for the description. Escape exits.");
	long_press look;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		press_result result = look.update(key_down(KEY_SPACE), ticks());
		if (result == PRESS_SHORT) speak("Iron key");
		else if (result == PRESS_LONG) speak("A heavy iron key, as long as your hand. The letter M is engraved in it.");
	}
}
```

As the third fact at the beginning of this page explains, `key_down` can miss extremely short presses. For looking at an exhibit, this doesn't matter. The recipe about one set of actions for keyboard and gamepad shows how to catch them.

### Charge a shot, and hear the charge
A charged shot begins with the press, grows while the key is held, and is fired on release. The player must know how strong the shot is without stopping to ask, so the program plays a tone that rises. At full power it stays at the top.

```nvgt
#include "speech.nvgt"

const int full_charge = 1500; // Milliseconds until the shot has its full power.

void main() {
	show_window("Catapult");
	tone_synth synth;
	synth.waveform_type = 4; // Triangle, a soft sound.
	synth.volume = -12;
	synth.set_edge_fades(0, 0); // The tone is looped, so it must not fade at its ends.
	synth.freq_ms(200, 1000);
	sound@ hum = synth.write_wave_sound();
	speak("Hold space to charge, and let go to fire. Escape exits.");
	timer charge;
	bool charging = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			charging = true;
			charge.restart();
			stop_speech();
			hum.pitch = 100;
			hum.play_looped();
		}
		if (!charging) continue;
		float power = clamp(charge.elapsed / float(full_charge), 0.0, 1.0);
		hum.pitch = 100 + power * 200; // From normal to three times as high.
		if (!is_window_active()) { // The player has left the window, which counts as a release. Don't fire.
			charging = false;
			hum.stop();
			key_released(KEY_SPACE);
		} else if (key_released(KEY_SPACE)) {
			charging = false;
			hum.stop();
			speak("Fired with " + round(power * 100, 0) + " percent");
		}
	}
}
```

When the window loses the focus, NVGT considers every key released. Without the check of `is_window_active`, switching to another program would fire the catapult. Remember this whenever a release causes something that the player can't take back.

### Key sequences
Cheat codes, spells and special moves are sequences of keys that must be entered in the right order and not too slowly.

```nvgt
#include "speech.nvgt"

class key_sequence {
	int[] keys;
	int maximum_gap; // Milliseconds between two keys.
	private int[] history; // The latest keys, at most as many as the sequence has.
	private uint64 last = 0;
	key_sequence(int[] keys, int maximum_gap = 600) {
		this.keys = keys;
		this.maximum_gap = maximum_gap;
	}
	// Call this for each key that is pressed. Returns true when it completes the sequence.
	bool press(int key, uint64 now) {
		if (now - last > uint64(maximum_gap)) history.resize(0); // Too slow, begin again.
		last = now;
		history.insert_last(key);
		if (history.length() > keys.length()) history.remove_at(0);
		if (history != keys) return false;
		history.resize(0);
		return true;
	}
}

void main() {
	show_window("Spells");
	speak("Press down, right, space for a fire ball, or up, up, space for a shield. Escape exits.");
	key_sequence fire({KEY_DOWN, KEY_RIGHT, KEY_SPACE});
	key_sequence shield({KEY_UP, KEY_UP, KEY_SPACE});
	while (true) {
		wait(5);
		int[]@ pressed = keys_pressed();
		for (uint i = 0; i < pressed.length(); i++) {
			if (pressed[i] == KEY_ESCAPE) return;
			bool is_fire = fire.press(pressed[i], ticks());
			bool is_shield = shield.press(pressed[i], ticks());
			if (is_fire) speak("Fire ball!");
			if (is_shield) speak("Shield!");
		}
	}
}
```

`keys_pressed` returns all new presses and uses them up, so `key_pressed(KEY_ESCAPE)` would never be true in this loop. That's why escape is checked in the list.

The class compares the latest keys with the sequence, rather than counting how many were right so far. That makes it forgiving: a player who presses up three times and then space still gets the shield, since the last three keys are right.

Both objects are asked before the program reacts. Written as `if (fire.press(...)) ... else if (shield.press(...))`, the second object wouldn't see the key that completed the first spell, and could get out of step.

### Forgive a press that comes too early
In a game with jumps, players often press space a tiny moment before they land. Strictly speaking, they can't jump yet, so nothing happens, and the game feels as if it ignored them. The cure is to remember the press for a short time.

```nvgt
#include "speech.nvgt"

// Remembers a press for a short time, until it can be used.
class buffered_press {
	int lifetime; // Milliseconds.
	private bool waiting = false;
	private uint64 since = 0;
	buffered_press(int lifetime = 150) { this.lifetime = lifetime; }
	void press(uint64 now) {
		waiting = true;
		since = now;
	}
	// Returns true once if there was a press that isn't too old.
	bool take(uint64 now) {
		bool result = waiting and now - since <= uint64(lifetime);
		waiting = false;
		return result;
	}
}

void main() {
	show_window("Jump");
	speak("Press space to jump. You can press it again just before you land. Escape exits.");
	buffered_press jump;
	timer air;
	bool in_air = false;
	int jumps = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) jump.press(ticks());
		if (in_air and air.elapsed >= 900) {
			in_air = false;
			speak("Landed");
		}
		if (in_air) continue; // Don't take the press yet, it may still be wanted.
		if (jump.take(ticks())) {
			in_air = true;
			air.restart();
			speak("Jump " + (++jumps));
		}
	}
}
```

150 milliseconds is a good beginning. With much more, the character jumps when the player has long changed their mind.

### Measure a reaction
Games about rhythm or reactions need the moment of a press as exactly as possible. An event listener is called for each press in the right order, during `wait`. With `wait(1)`, the result is only a millisecond or two late.

```nvgt
#include "speech.nvgt"

timer since_signal;
int reaction = -1; // -1 while space hasn't been pressed.

void on_press(int key) {
	if (key == KEY_SPACE and reaction < 0) reaction = since_signal.elapsed;
}
// Waits for a time, or until space is pressed. Returns true if it was pressed.
bool wait_for_press(int ms) {
	timer t;
	while (t.elapsed < ms) {
		wait(1);
		if (reaction >= 0) return true;
		if (key_pressed(KEY_ESCAPE)) exit();
	}
	return false;
}

void main() {
	show_window("Reaction");
	on_key_press += on_press;
	tone_synth synth;
	synth.waveform_type = 3;
	synth.freq_ms(880, 150);
	sound@ beep = synth.write_wave_sound();
	while (true) {
		speak("Press space as soon as you hear the tone.");
		wait(2500);
		reaction = -1;
		since_signal.restart();
		if (wait_for_press(random(1000, 4000))) speak("Too early");
		else {
			beep.stop();
			beep.play();
			since_signal.restart();
			if (wait_for_press(2000)) speak(reaction + " milliseconds");
			else speak("Too late");
		}
		wait(1500);
		if (key_pressed(KEY_ESCAPE)) return;
	}
}
```

What you measure isn't only the player. The sound needs a moment to reach their ears, and wireless headphones can add much more than the reaction differs between two people. The keyboard adds a little as well. If a game is about rhythm, let the player tap along with a beat in the options, take the average difference, and subtract it from every measurement.

### Change screens without leftover input
The player confirms a menu with enter, and the message on the next screen disappears at once because it waits for enter too. Or they type a name, and the letters that they pressed during the game before appear in it. When one part of your game gives way to another, throw away what is left over.

```nvgt
#include "speech.nvgt"

// Forgets all input so far. A key that is still held counts again when the player presses it anew.
void forget_input() {
	int[]@ held = keys_down();
	for (uint i = 0; i < held.length(); i++) insure_key_up(held[i]);
	keys_pressed();
	keys_released();
	mouse_buttons_pressed();
	mouse_buttons_released();
	get_characters();
}
// Speaks a text and waits until the player presses any key. Returns the key.
int press_any_key(const string&in text) {
	forget_input();
	speak(text);
	while (true) {
		wait(5);
		int[]@ pressed = keys_pressed();
		if (pressed.length() > 0) return pressed[0];
	}
	return KEY_UNKNOWN;
}

void main() {
	show_window("Story");
	press_any_key("The door closes behind you. Press any key.");
	press_any_key("It is dark. Something breathes. Press any key.");
	press_any_key("The end. Press any key to exit.");
}
```

Is any key really a good idea? A screen reader user may press control only to silence the speech, and shift by accident. If you'd like to be strict, ignore the modifiers in the list, or ask for enter.

### Choose with the number keys
The codes of the number keys follow each other, from `KEY_1` to `KEY_9` and then `KEY_0`. The same is true for `KEY_NUMPAD_1` to `KEY_NUMPAD_0`. So a loop is enough to check them all.

```nvgt
#include "speech.nvgt"

// Returns the number of a digit key that was just pressed, where 0 counts as 10, or 0 if there was none.
int pressed_slot() {
	for (int i = 0; i < 10; i++) {
		if (key_pressed(KEY_1 + i)) return i + 1;
	}
	return 0;
}

void main() {
	show_window("Belt");
	string[] belt = {"Torch", "Rope", "Knife", "", "Potion"};
	speak("Press the number keys to choose from your belt. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int slot = pressed_slot();
		if (slot == 0) continue;
		if (slot > int(belt.length()) or belt[slot - 1].empty()) speak("Slot " + slot + " is empty");
		else speak(belt[slot - 1]);
	}
}
```

As key codes are positions, this also works on keyboards where the number row types accented letters unless shift is held.

### Switch instead of hold
Holding a key for a long time is painful or impossible for some players. Any action that is held, such as running, aiming or blocking, can also work as a switch: one press turns it on, another turns it off. Offer both and let the player decide.

```nvgt
#include "speech.nvgt"

class hold_or_switch {
	bool use_switch = false; // The player's choice.
	bool active = false;
	bool update(bool pressed, bool down) {
		if (!use_switch) active = down;
		else if (pressed) active = !active;
		return active;
	}
}

void main() {
	show_window("Shield");
	speak("Space raises your shield. Press F2 to change between holding and switching. Escape exits.");
	hold_or_switch shield;
	bool was_active = false;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_F2)) {
			shield.use_switch = !shield.use_switch;
			shield.active = false;
			speak(shield.use_switch ? "Press space once to raise and once to lower the shield" : "Hold space to raise the shield");
		}
		bool active = shield.update(key_pressed(KEY_SPACE), key_down(KEY_SPACE));
		if (active == was_active) continue;
		was_active = active;
		speak(active ? "Shield up" : "Shield down");
	}
}
```

Windows has a similar help called sticky keys, but it only works for shift, control, alt and the Windows key.

## Recipes for several devices

### Keys that the player can change
No set of keys suits everybody. Keyboards differ, screen readers keep some keys for themselves, and not every hand can reach everything. If players can choose their own keys, most of these problems solve themselves.

The key to this, so to speak, is that the game never asks for a key directly. It asks for an action, and a table says which key belongs to it. The program saves the table with settings.nvgt, in the folder that the system provides for the settings of programs.

```nvgt
#include "settings.nvgt"
#include "speech.nvgt"

class key_binding {
	string id; // The name in the settings file. Never change it.
	string label; // What the player hears.
	int key, default_key;
	key_binding() {}
	key_binding(const string&in id, const string&in label, int key) {
		this.id = id;
		this.label = label;
		this.key = key;
		default_key = key;
	}
}

// Keys that must keep their meaning, or that belong to screen readers.
bool key_is_reserved(int key) {
	int[] reserved = {KEY_ESCAPE, KEY_RETURN, KEY_F1, KEY_INSERT, KEY_NUMPAD_0, KEY_CAPSLOCK, KEY_NUMLOCKCLEAR, KEY_LGUI, KEY_RGUI, KEY_LALT, KEY_RALT, KEY_LCTRL, KEY_RCTRL};
	return reserved.find(key) >= 0;
}

class key_table {
	key_binding[] bindings;
	void add(const string&in id, const string&in label, int key) { bindings.insert_last(key_binding(id, label, key)); }
	int find(const string&in id) {
		for (uint i = 0; i < bindings.length(); i++) {
			if (bindings[i].id == id) return i;
		}
		throw("Unknown action " + id); // A typing mistake in the program.
		return -1;
	}
	bool pressed(const string&in id) { return key_pressed(bindings[find(id)].key); }
	bool down(const string&in id) { return key_down(bindings[find(id)].key); }
	// Gives an action a new key. Returns an empty string on success, otherwise the reason why it isn't possible.
	string change(uint index, int key) {
		if (key_is_reserved(key)) return get_key_name(key) + " can't be used";
		for (uint i = 0; i < bindings.length(); i++) {
			if (i != index and bindings[i].key == key) return get_key_name(key) + " is already used for " + bindings[i].label;
		}
		bindings[index].key = key;
		return "";
	}
	void reset() {
		for (uint i = 0; i < bindings.length(); i++) bindings[i].key = bindings[i].default_key;
	}
	void load(settings& config) {
		for (uint i = 0; i < bindings.length(); i++) bindings[i].key = config.read_number("key_" + bindings[i].id, bindings[i].default_key);
	}
	void save(settings& config) {
		for (uint i = 0; i < bindings.length(); i++) config.write_number("key_" + bindings[i].id, bindings[i].key);
	}
}

// Goes through all actions and asks for a key for each. Escape keeps the present key.
void configure(key_table& keys) {
	for (uint i = 0; i < keys.bindings.length(); i++) {
		speak("Press the new key for " + keys.bindings[i].label + ". Now it is " + get_key_name(keys.bindings[i].key) + ". Escape keeps it.");
		while (true) {
			wait(5);
			int[]@ pressed = keys_pressed();
			if (pressed.length() == 0) continue;
			if (pressed[0] == KEY_ESCAPE) break;
			string problem = keys.change(i, pressed[0]);
			if (problem.empty()) break;
			speak(problem + ". Press another key.");
		}
	}
}

void main() {
	settings config;
	config.setup("My company", "Key example", false);
	key_table keys;
	keys.add("jump", "jump", KEY_SPACE);
	keys.add("fire", "fire", KEY_F);
	keys.add("health", "speak health", KEY_H);
	keys.load(config);
	show_window("Keys");
	string help = "Press F1 to change the keys, F2 to restore them, or escape to exit.";
	speak(help);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (keys.pressed("jump")) speak("Jump");
		if (keys.pressed("fire")) speak("Fire");
		if (keys.pressed("health")) speak("100 percent");
		if (key_pressed(KEY_F1)) {
			configure(keys);
			keys.save(config);
			speak("Saved. " + help);
		}
		if (key_pressed(KEY_F2)) {
			keys.reset();
			keys.save(config);
			speak("The keys are as they were at first");
		}
	}
	config.close();
}
```

Three details make this friendly. A key can't be given to two actions, and the player hears which action has it. Keys that would lock the player out are refused, and so are those that are used by screen readers. And there is a way back to the first settings, on a key that can't be changed.

There is one inconvenience: to exchange the keys of two actions, the player first has to move one of them to a third key. You could make `change` swap the two instead, as long as you tell the player.

A key code stands for a position, so the saved table remains right if the player switches to another keyboard layout. `get_key_name` follows the layout, so they hear the name that is printed on their key.

### One set of actions for keyboard and gamepad
If your game code contains `key_pressed(KEY_SPACE) or pad.button_pressed(JOYSTICK_BUTTON_A)` in twenty places, adding a third device means twenty changes. Collect the input of all devices in one place at the beginning of each round, and let the rest of the game only know actions.

```nvgt
#include "speech.nvgt"

class game_action {
	int key, button;
	bool down = false, pressed = false, released = false;
	game_action(int key, int button) {
		this.key = key;
		this.button = button;
	}
	// went_down is true if any device reported a new press, is_down if any of them is held.
	void feed(bool went_down, bool is_down) {
		bool now = went_down or is_down; // A very short press counts as held for one round.
		pressed = now and !down;
		released = down and !now;
		down = now;
	}
	void update(joystick& pad) {
		// Both devices must be asked each time, so the results are stored before they are combined.
		bool key_press = key_pressed(key), button_press = pad.button_pressed(button);
		feed(key_press or button_press, key_down(key) or pad.button_down(button));
	}
}

class game_input {
	joystick pad;
	game_action@ left = game_action(KEY_LEFT, JOYSTICK_CONTROL_DPAD_LEFT);
	game_action@ right = game_action(KEY_RIGHT, JOYSTICK_CONTROL_DPAD_RIGHT);
	game_action@ jump = game_action(KEY_SPACE, JOYSTICK_BUTTON_A);
	game_action@ status = game_action(KEY_TAB, JOYSTICK_BUTTON_Y);
	game_action@ quit = game_action(KEY_ESCAPE, JOYSTICK_BUTTON_BACK);
	private game_action@[] all;
	game_input() { all = {left, right, jump, status, quit}; }
	// Call this instead of wait, once per round.
	void update(int ms = 5) {
		wait(ms);
		for (uint i = 0; i < all.length(); i++) all[i].update(pad);
	}
}

void main() {
	show_window("Actions");
	game_input input;
	speak("Move with the arrows or the d-pad. Space or the bottom button jumps, tab or the top button tells your position. Escape or the back button exits.");
	int position = 0;
	while (!input.quit.pressed) {
		input.update();
		if (input.left.pressed) speak("" + (--position));
		if (input.right.pressed) speak("" + (++position));
		if (input.jump.pressed) speak("Jump");
		if (input.status.pressed) speak("You are at " + position);
	}
}
```

Unlike the results of `key_pressed`, `input.jump.pressed` stays true for the whole round, however often you read it. It becomes false at the next `update`. Different parts of the game can therefore look at the same action without taking it away from each other. On the other hand, you must not call `wait` anywhere else, or you will miss presses of the gamepad.

A short press is never lost, even if the key was already up again when the program looked. If you want keys that the player can change as well, load `key` and `button` from the settings as in the previous recipe.

### Name the button that the player really has
The button called A on an Xbox controller is called cross on a PlayStation controller. A tutorial that asks for a button that isn't there doesn't help anybody. It is also friendlier to name keys when the player uses the keyboard, and buttons when they use the gamepad.

```nvgt
#include "speech.nvgt"

// The name of one of the four face buttons on this controller.
string face_button_name(uint type, int button) {
	string[] xbox = {"A", "B", "X", "Y"};
	string[] playstation = {"cross", "circle", "square", "triangle"};
	string[] position = {"the bottom button", "the right button", "the left button", "the top button"};
	if (button < 0 or button > 3) return "button " + button;
	if (type == JOYSTICK_TYPE_XBOX360 or type == JOYSTICK_TYPE_XBOX1) return xbox[button];
	if (type == JOYSTICK_TYPE_PS3 or type == JOYSTICK_TYPE_PS4 or type == JOYSTICK_TYPE_PS5) return playstation[button];
	return position[button]; // True on every controller.
}

void main() {
	show_window("Prompts");
	joystick pad;
	bool using_pad = false;
	speak("Press any key or any button of your gamepad. Escape exits.");
	while (true) {
		wait(5);
		int[]@ keys = keys_pressed();
		if (keys.find(KEY_ESCAPE) >= 0) return;
		bool pad_used = pad.buttons_pressed().length() > 0;
		if (keys.length() == 0 and !pad_used) continue;
		using_pad = pad_used;
		string prompt = using_pad ? face_button_name(pad.type, JOYSTICK_BUTTON_A) : get_key_name(KEY_SPACE);
		speak("To open the door, press " + prompt);
	}
}
```

Nintendo controllers have the same letters as those of Xbox, but in different places, which is why the function names the position there. If you aren't sure, the position is always a good answer.

## Gamepad recipes

### Use a stick with a dead zone
A stick that nobody touches hardly ever rests exactly in the middle. Without a dead zone, the player's character creeps away on its own. The simplest solution is to ignore small values. But if you only do that, the speed jumps from nothing to a quarter as soon as the stick leaves the zone. This function begins at 0 at the edge of the zone and reaches 1 a little before the end of the way, because worn sticks don't quite get there.

```nvgt
#include "speech.nvgt"

// Turns an axis from 0 to 65535 into a value from -1 to 1, with a dead zone around the center and at the end.
float stick_value(int raw, float dead_zone = 0.2, float full_at = 0.95) {
	float value = (raw - 32768) / 32768.0;
	float amount = abs(value);
	if (amount <= dead_zone) return 0;
	amount = clamp((amount - dead_zone) / (full_at - dead_zone), 0.0, 1.0);
	return value < 0 ? -amount : amount;
}

void main() {
	show_window("Walk with the stick");
	joystick pad;
	speak(pad.active ? "Push the left stick to the side. The further, the faster. Escape exits." : "Connect a gamepad and start again. Escape exits.");
	float position = 0;
	int spoken = 0;
	timer frame;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		float seconds = frame.elapsed / 1000.0;
		frame.restart();
		if (!pad.active) continue; // Without a gamepad, the axes are 0, which would mean far left.
		position += stick_value(pad.x) * 4 * seconds; // Up to four meters per second.
		int meter = int(round(position, 0));
		if (meter == spoken) continue;
		spoken = meter;
		speak("" + meter);
	}
}
```

Make the size of the dead zone an option. A player whose hand trembles is glad about 0.4, and one with an old, worn controller may need it too.

### Move through a list with a stick
In a menu, the stick should behave like an arrow key: one push, one step, and repeated steps while it is held. A single limit isn't enough for this. A stick that is held near the limit trembles back and forth across it and causes a whole series of steps. With two limits, it has to come back a good bit before it counts as released.

```nvgt
#include "speech.nvgt"

// Turns an axis into -1, 0 or 1, with separate limits for pushing and letting go.
class stick_direction {
	int current = 0;
	int update(int raw) {
		float value = (raw - 32768) / 32768.0;
		if (current != 0 and value * current < 0.35) current = 0;
		if (current == 0) {
			if (value > 0.6) current = 1;
			else if (value < -0.6) current = -1;
		}
		return current;
	}
}
// The same class as in the recipe about repeating at your own speed.
class repeater {
	private bool was_down = false;
	private uint64 next_time = 0;
	bool update(bool down, uint64 now) {
		bool pulse = down and (!was_down or now >= next_time);
		if (pulse) next_time = now + (was_down ? 150 : 450);
		was_down = down;
		return pulse;
	}
}

void main() {
	show_window("List");
	string[] items = {"New game", "Load game", "Options", "Credits", "Exit"};
	int position = 0;
	joystick pad;
	stick_direction stick;
	repeater up, down;
	speak("Move with the arrows, the d-pad or the left stick. Escape exits. " + items[position]);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int direction = pad.active ? stick.update(pad.y) : 0;
		bool up_held = key_down(KEY_UP) or pad.button_down(JOYSTICK_CONTROL_DPAD_UP) or direction < 0;
		bool down_held = key_down(KEY_DOWN) or pad.button_down(JOYSTICK_CONTROL_DPAD_DOWN) or direction > 0;
		int step = 0;
		if (up.update(up_held, ticks())) step--;
		if (down.update(down_held, ticks())) step++;
		if (step == 0) continue;
		position = clamp(position + step, 0, items.length() - 1);
		speak(items[position]);
	}
}
```

If the player reaches the end of the list, the last item is spoken again, so they know that their input arrived.

### Connect and disconnect during the game
Batteries run empty in the middle of a fight. When the gamepad disappears, the game should pause and say why. When it comes back, the player should be able to go on without restarting. A `joystick` object doesn't reconnect by itself, so this function does it once per second.

```nvgt
#include "speech.nvgt"

enum pad_change { PAD_SAME, PAD_CONNECTED, PAD_LOST }

class pad_watcher {
	joystick pad;
	private bool was_active;
	private timer retry;
	pad_watcher() { was_active = pad.active; }
	pad_change update() {
		if (!pad.active and retry.elapsed >= 1000) {
			retry.restart();
			pad.set(0);
		}
		if (pad.active == was_active) return PAD_SAME;
		was_active = pad.active;
		return was_active ? PAD_CONNECTED : PAD_LOST;
	}
}

void main() {
	show_window("Hot plugging");
	pad_watcher watcher;
	bool paused = false;
	int seconds = 0;
	timer clock;
	speak("Time is running. Disconnect your gamepad, or press P to pause. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		pad_change change = watcher.update();
		if (change == PAD_LOST) {
			paused = true;
			speak("Gamepad disconnected. The game is paused. Connect it again, or press P to go on with the keyboard.");
		} else if (change == PAD_CONNECTED) speak(watcher.pad.name + " connected. Press start or P to go on.");
		if (key_pressed(KEY_P) or watcher.pad.button_pressed(JOYSTICK_BUTTON_START)) {
			paused = !paused;
			speak(paused ? "Paused" : "Go on");
		}
		clock.set_paused(paused);
		if (clock.elapsed >= 5000) {
			clock.restart();
			seconds += 5;
			speak(seconds + " seconds");
		}
	}
}
```

The game doesn't continue on its own when the gamepad is back. The player may still be busy with the cable.

Only pause if the player has really been using the gamepad. Somebody who plays with the keyboard doesn't care that a forgotten controller on the shelf has switched itself off.

### Vibration with a meaning
Vibration can repeat what a sound says, which is valuable in a noisy room and for players who don't hear everything. Give each event a pattern that can be told apart by its rhythm, not only by its strength. The class below plays such a pattern step by step without stopping the game.

```nvgt
#include "speech.nvgt"

// Plays a list of steps. Each step has three numbers: the heavy motor and the light one from 0 to 100, and the milliseconds.
class rumble_player {
	float strength = 1; // The player's choice, from 0 for off to 1.
	private int[] steps;
	private uint next = 0;
	private uint64 next_time = 0;
	void start(int[] pattern, uint64 now) {
		steps = pattern;
		next = 0;
		next_time = now;
	}
	// Returns true if a new step begins, and fills in its values.
	bool step(uint64 now, uint16&out low, uint16&out high, int&out duration) {
		low = 0;
		high = 0;
		duration = 0;
		if (next + 2 >= steps.length() or now < next_time) return false;
		low = uint16(steps[next] * 655 * strength);
		high = uint16(steps[next + 1] * 655 * strength);
		duration = steps[next + 2];
		next += 3;
		next_time = now + duration;
		return true;
	}
	void update(joystick& pad) {
		uint16 low, high;
		int duration;
		if (step(ticks(), low, high, duration)) pad.vibrate(low, high, duration);
	}
}

void main() {
	int[] heartbeat = {50, 0, 90, 0, 0, 110, 80, 0, 140};
	int[] alarm = {0, 70, 60, 0, 0, 60, 0, 70, 60, 0, 0, 60, 0, 70, 60};
	int[] explosion = {100, 100, 150, 60, 20, 250, 25, 0, 350};
	show_window("Vibration");
	joystick pad;
	rumble_player rumble;
	speak(pad.can_vibrate ? "Press 1 for a heartbeat, 2 for an alarm, 3 for an explosion, or 4 to switch vibration on or off. Escape exits." : "There is no gamepad that can vibrate. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_1)) rumble.start(heartbeat, ticks());
		if (key_pressed(KEY_2)) rumble.start(alarm, ticks());
		if (key_pressed(KEY_3)) rumble.start(explosion, ticks());
		if (key_pressed(KEY_4)) {
			rumble.strength = rumble.strength > 0 ? 0 : 1;
			speak(rumble.strength > 0 ? "Vibration on" : "Vibration off");
		}
		rumble.update(pad);
	}
}
```

There must always be a way to turn vibration off. It hurts some players, and it is loud on a table. And never make vibration the only sign of something, because keyboards don't shake.

### Triggers as pedals, and as buttons
The two triggers measure how far they are pulled, which makes them good for the accelerator and brake of a car. They aren't in the list of buttons, so if you want to fire with one, you must turn it into a button yourself. As with the stick, two limits prevent it from trembling.

```nvgt
#include "speech.nvgt"

class trigger_button {
	bool down = false, pressed = false;
	void update(int value) { // From 0 to about 65535.
		bool was_down = down;
		down = value > (was_down ? 16000 : 32000);
		pressed = down and !was_down;
	}
}

void main() {
	show_window("Car");
	joystick pad;
	speak(pad.active ? "The right trigger accelerates and the left one brakes. The bottom button tells your speed. Escape exits." : "Connect a gamepad and start again. Escape exits.");
	float speed = 0;
	bool moving = false;
	trigger_button brake;
	timer frame;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		float seconds = frame.elapsed / 1000.0;
		frame.restart();
		float gas = clamp(pad.slider_2 / 65000.0, 0.0, 1.0);
		float braking = clamp(pad.slider_1 / 65000.0, 0.0, 1.0);
		speed = clamp(speed + (gas * 20 - braking * 60 - 3) * seconds, 0.0, 200.0);
		brake.update(pad.slider_1);
		if (brake.pressed and speed > 0) speak("Braking"); // A real game would squeal the tires.
		if (moving != (speed > 0)) {
			moving = speed > 0;
			speak(moving ? "Driving" : "Standing");
		}
		if (pad.button_pressed(JOYSTICK_BUTTON_A)) speak(round(speed, 0) + " kilometers per hour");
	}
}
```

The triggers are 0 when there is no gamepad, so nothing has to be checked here.

## Mouse recipes

### Turn with the mouse
Many players of audio games never touch the mouse, but for turning in small, exact steps it is better than any key. Two things are needed. `mouse_relative_mode` keeps the pointer in the window, so that it never stops at the edge of the screen. And `mouse_update` must be called once per round, after which `MOUSE_X` tells how far the mouse has moved since the round before.

```nvgt
#include "speech.nvgt"

// Brings an angle into the range from 0 up to 360.
float normalize_angle(float angle) {
	while (angle < 0) angle += 360;
	while (angle >= 360) angle -= 360;
	return angle;
}

void main() {
	string[] names = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
	show_window("Compass");
	mouse_relative_mode = true;
	mouse_update(); // Forget movements from before the game.
	speak("Move the mouse to turn. The left button tells the exact angle, the right one turns you to the north. Escape exits.");
	float angle = 0, sensitivity = 0.15; // Degrees per unit of movement.
	int last_name = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		mouse_update();
		angle = normalize_angle(angle + MOUSE_X * sensitivity);
		if (mouse_pressed(1)) speak(round(angle, 0) + " degrees");
		if (mouse_pressed(3)) angle = 0;
		int name = int(round(angle / 45, 0)) % 8;
		if (name == last_name) continue;
		last_name = name;
		speak(names[name]);
	}
	mouse_relative_mode = false;
}
```

`mouse_pressed(1)` is the left button and 3 the right one, while 2 is the middle one or the wheel. Make the sensitivity an option, as mice differ greatly. Turn the relative mode off in menus and while the game is paused.

### Double clicks and the wheel
The system knows how quickly this player double clicks, since that can be set in its options. The event `on_mouse_button_down` passes on the number of clicks, so you don't have to measure anything. The wheel has an event as well.

```nvgt
#include "speech.nvgt"

string[] weapons = {"Fists", "Sword", "Bow", "Wand"};
int weapon = 0;
float turned = 0;

void on_click(int button, int clicks) {
	if (button != 1) return;
	if (clicks == 1) speak(weapons[weapon]);
	else if (clicks == 2) speak(weapons[weapon] + " is ready");
}
void on_wheel(float x, float y) {
	turned += y; // Fine wheels and touch pads send fractions.
	int steps = int(turned);
	if (steps == 0) return;
	turned -= steps;
	int count = weapons.length();
	weapon = ((weapon + steps) % count + count) % count; // Goes around in both directions.
	speak(weapons[weapon]);
}

void main() {
	show_window("Weapons");
	on_mouse_button_down += on_click;
	on_mouse_wheel += on_wheel;
	speak("Turn the wheel to choose a weapon. Click to hear it, double click to take it. Escape exits.");
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```

A double click arrives as a first click with 1 and a second with 2. The first one has already done its work by then, so as with double taps, let the double click add something to the single one.

## Sensor recipes

### Steer by tilting
The accelerometer of a phone feels gravity and so knows how the phone is held. This function turns that into a value from -1 to 1, like a stick. The position that the player holds when the game begins counts as the middle, because hardly anybody holds a phone quite level.

```nvgt
#include "speech.nvgt"

// Turns the x value of an accelerometer into steering from -1 for left to 1 for right.
float tilt_steering(float x, float center) {
	float tilt = center - x; // Lowering the right edge makes x smaller.
	if (abs(tilt) < 1) return 0;
	float amount = clamp((abs(tilt) - 1) / 4, 0.0, 1.0); // Full at about 30 degrees.
	return tilt < 0 ? -amount : amount;
}

void main() {
	show_window("Tilt");
	motion_sensor sensor(MOTION_SENSOR_ACCELEROMETER);
	wait(300); // The first values need a moment.
	float center = sensor.value.x;
	speak(sensor.active ? "Tilt the phone, or use the left and right arrows. Space sets a new middle." : "There is no sensor. Use the left and right arrows. Escape exits.");
	float position = 0;
	int spoken = 0;
	timer frame;
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		float seconds = frame.elapsed / 1000.0;
		frame.restart();
		if (key_pressed(KEY_SPACE)) center = sensor.value.x;
		float steering = sensor.active ? tilt_steering(sensor.value.x, center) : 0;
		if (key_down(KEY_LEFT)) steering = -1;
		if (key_down(KEY_RIGHT)) steering = 1;
		position += steering * 3 * seconds;
		int lane = int(round(position, 0));
		if (lane == spoken) continue;
		spoken = lane;
		speak("" + lane);
	}
}
```

The arrows aren't only there for testing on a computer. Somebody whose phone is mounted on a wheelchair can't tilt it. On a phone, you would offer buttons or gestures of touch.nvgt instead of the arrows.

### Recognize a shake
When a phone or gamepad is shaken, the acceleration is much higher than that of gravity alone. The length of the vector tells how strong it is, no matter in which direction. After a shake, the class ignores everything for a moment, since each shake consists of several jerks.

```nvgt
#include "speech.nvgt"

class shake_detector {
	float limit; // In meters per second squared. Gravity alone is about 9.8.
	int rest; // Milliseconds after a shake in which nothing is reported.
	private uint64 quiet_until = 0;
	shake_detector(float limit = 20, int rest = 700) {
		this.limit = limit;
		this.rest = rest;
	}
	bool update(const vector&in value, uint64 now) {
		if (now < quiet_until or value.length() < limit) return false;
		quiet_until = now + rest;
		return true;
	}
}

void main() {
	show_window("Dice");
	joystick pad;
	bool pad_sensor = pad.set_motion_sensor_enabled(MOTION_SENSOR_ACCELEROMETER);
	motion_sensor phone(MOTION_SENSOR_ACCELEROMETER);
	shake_detector shake;
	speak("Shake your phone or gamepad, or press space, to roll the dice. Escape exits.");
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		vector value;
		if (phone.active) value = phone.value;
		else if (pad_sensor) value = pad.get_motion(MOTION_SENSOR_ACCELEROMETER);
		if (shake.update(value, ticks()) or key_pressed(KEY_SPACE)) speak(random(1, 6) + " and " + random(1, 6));
	}
}
```

To measure how far a gamepad has been turned rather than shaken, use its gyroscope. The page about the `get_motion` method of `joystick` contains an example.

## Recipes for getting along with the system

### Pause when the player leaves the window
Somebody presses alt+tab because a message has arrived. The game should be quiet and wait until they are back. If they come back, it shouldn't throw them into the fight without warning.

```nvgt
#include "speech.nvgt"

mixer game_sounds; // Everything that belongs to the game world plays through this mixer.

// Call this instead of wait. If the window loses the focus, it only returns after the player has come back and pressed a key.
// Returns the time in milliseconds that the player was away.
int game_wait(int ms = 5) {
	wait(ms);
	if (is_window_active()) return 0;
	timer away;
	float volume = game_sounds.volume;
	game_sounds.volume = -100;
	while (!is_window_active()) wait(50); // Longer waits save power.
	keys_pressed(); // Forget what is left over.
	speak("Paused. Press any key to go on.");
	while (keys_pressed().length() == 0) wait(5);
	game_sounds.volume = volume;
	return away.elapsed;
}

void main() {
	show_window("Pause");
	speak("Listen to the beeps. Switch to another window and come back. Escape exits.");
	tone_synth synth;
	synth.waveform_type = 3;
	synth.volume = -10;
	synth.freq_ms(660, 80);
	sound@ beep = synth.write_wave_sound();
	beep.set_mixer(game_sounds);
	timer next_beep;
	while (!key_pressed(KEY_ESCAPE)) {
		int away = game_wait();
		if (away > 0) next_beep.adjust(-away); // The time away doesn't count.
		if (next_beep.elapsed < 1000) continue;
		next_beep.restart();
		beep.stop();
		beep.play();
	}
}
```

Think of all the timers in your game. If an enemy strikes three seconds after it was heard, and the player was away for a minute, it strikes at once unless you take the minute off. That is why the function returns the time. You can also call `pause` and `resume` on each timer instead.

An online game can't stop for one player. There, only lower the volume, and tell the others that this player is away.

### Avoid keys that screen readers use
Screen readers receive keys before your game does, and keep the ones that belong to their commands. The player presses a key, and nothing happens, or their screen reader begins to talk about something else. You can prevent nearly all of this by choosing the keys well.

* Never use insert, caps lock or the 0 of the numeric keypad while num lock is off. These are the keys with which screen reader commands begin.
* Control alone silences the speech. It is a fine key for something like shooting, because the game receives it as well. But the speech will stop each time, so don't use it for an action that causes a spoken answer.
* Shift alone pauses the speech in some screen readers.
* Pressing shift five times in a row makes Windows offer sticky keys, so don't make it a key that is tapped quickly.
* The numeric keypad can belong to the screen reader entirely. If you use it, offer other keys too.
* Combinations of control and alt often start programs, and on many keyboards they type special characters.
* The arrows, letters, digits, space, enter, tab, escape and the function keys are safe with most screen readers. Remember that alt+F4 and similar combinations should keep their usual meaning.

JAWS keeps more keys than others. `install_keyhook` makes it pass on nearly everything while your window is active. This program lets you try out what arrives with your own screen reader.

```nvgt
#include "speech.nvgt"

void main() {
	show_window("Key test");
	install_keyhook(); // Does nothing on systems other than Windows.
	speak("Press any keys to hear what the game receives. Press escape twice to exit.");
	bool escape_before = false;
	while (true) {
		wait(5);
		int[]@ pressed = keys_pressed();
		if (pressed.length() == 0) continue;
		string[] names;
		for (uint i = 0; i < pressed.length(); i++) names.insert_last(get_key_name(pressed[i]));
		speak(join(names, " and "));
		bool escape = pressed.find(KEY_ESCAPE) >= 0;
		if (escape and escape_before) return;
		escape_before = escape;
	}
}
```

Many keyboards also have a limit of their own. If three or more keys are held at once, some of them may not arrive. Use this program to try the combinations that your game needs, and prefer shift and control for keys that are held together with others, because these nearly always work.

### Test your input code without pressing keys
All classes on this page that measure time receive it as an argument, and none of them asks the keyboard itself. So you can feed them with invented presses and times, and find out in a fraction of a second whether they do the right thing. This program needs no window. Run it after each change.

```nvgt
#pragma console

class double_tap {
	int maximum_gap;
	private uint64 last = 0;
	private bool waiting = false;
	double_tap(int maximum_gap = 300) { this.maximum_gap = maximum_gap; }
	bool press(uint64 now) {
		if (waiting and now - last <= uint64(maximum_gap)) {
			waiting = false;
			return true;
		}
		waiting = true;
		last = now;
		return false;
	}
}

int failures = 0;
void check(bool result, const string&in what) {
	if (!result) failures++;
	println((result ? "ok: " : "FAILED: ") + what);
}

void main() {
	double_tap tap;
	check(!tap.press(1000), "the first press is not a double tap");
	check(tap.press(1200), "a second press after 200 milliseconds is one");
	check(!tap.press(1300), "a third press begins a new pair");
	check(!tap.press(1700), "a press after 400 milliseconds is too late");
	check(tap.press(1900), "but it can begin the next pair");
	println(failures == 0 ? "Everything works." : failures + " failures");
}
```

In a real project, put the class into its own file and include it both in the game and in the test, instead of copying it.

This method finds mistakes in your logic. It doesn't tell you whether 300 milliseconds feel right. For that, you need hands, and preferably not only your own. The page Designing Accessible Audio Games has more about testing with players.

# Making Games for Phones and Touch Screens

NVGT games run on Android phones and tablets, and can be built for iOS. The scripts are the same as on a computer. What changes is how the player talks to the game, how the system treats it, and how it gets onto the device.

This tutorial makes one small game that is played with the keyboard on a computer and with gestures on a phone, without two versions of the rules. Then it explains the things that surprise people who come from desktop games: screen readers that want the fingers for themselves, typing without a keyboard, turning the device, and players who disappear in the middle of a round.

You should be able to write a simple game already, and know the menus of menu.nvgt. If not, read Menus and Forms from Start to Finish first.

## How far you can trust this

Phone support is the youngest part of NVGT, so it's fair to say what that means before you plan a big project:

* **Android** is getting quite stable. The recognition of gestures works, but it is still young and needs more testing. Files that are bundled with `#pragma asset` can be used with the same paths as on a computer, but this was only tested with a simulated package and not yet on a device. If you want to rely on what has been used the longest, put your sounds in a pack that is embedded in the game, as shown below.
* **iOS** is new and has been tested far less than any other platform. In particular gestures, motion sensors, `tts_voice`, recording, and what happens after an interruption such as a phone call still have to be tried on real devices.
* The programs on this page were compiled, and their rules and gesture assignments were run on a computer with simulated fingers. They weren't tried on a phone.
* The script test/interact/phone.nvgt in the source code of NVGT goes through assets, dialogs and gestures on a real phone, and ends with a summary that you can send. Its first lines explain how to install it. If you have a phone, running it with and without a screen reader helps a lot.

The To do page in the appendix has the current state. Test on a real device early, with the screen reader that your players use, and not only at the end.

## From gestures to keys

A touch screen reports fingers: where they are, when they land and when they leave. You could read them yourself with `query_touch_device`, but deciding whether two movements were a swipe or a double tap is harder than it sounds. Two includes do this for you. touch.nvgt knows taps, swipes and long presses. touch_gestures.nvgt builds on it, is more precise, and adds gestures with several fingers, drags, pinches, circles, an on-screen joystick, buttons and exploring by touch. This tutorial uses the second one.

The easiest way to use them is to translate gestures to keys. You write a dictionary such as `{{"swipe_left1f", KEY_LEFT}, {"double_tap1f", KEY_RETURN}}`, and when the player swipes left, the game sees the left arrow key being pressed. The name of a gesture ends with the number of fingers and the letter f.

The advantage is large. The game has a single set of controls, it can be developed and tested on the computer, and all includes that expect a keyboard, such as menus and forms, work too.

Three objects take part:

* The `touch_gesture_manager` watches the fingers. Create exactly one, as a global variable.
* An interface decides what gestures mean. `touch_gesture_keyboard_interface` is the one that presses keys. Give it to the manager with `add_touch_interface`.
* Your loop calls `touch.monitor()` after each `wait`. If the manager isn't called for 250 milliseconds, it ignores new touches, so that gestures made during loading don't cause anything later.

On a computer without a touch screen all of this does nothing, so you don't need separate code.

## One game for keyboard and fingers

In Night Orchard, apples fall from three trees: left, middle and right. You hear each one from its direction, with a pitch that sinks as it comes down. Move the basket under it before it lands.

```nvgt
#include "menu.nvgt"
#include "touch_gestures.nvgt"

// ---- The rules, which know nothing about keys, fingers or sounds ----
enum orchard_event { ORCHARD_NOTHING, ORCHARD_CAUGHT, ORCHARD_MISSED }
class orchard {
	int lane = 1; // Where the basket is: 0 left, 1 middle, 2 right.
	int apple = 1; // Where the apple falls.
	double height = 1; // 1 is the top of the tree, 0 the ground.
	double fall_time = 3000; // Milliseconds from top to ground.
	int score = 0, lives = 3;

	bool move(int direction) {
		if (lane + direction < 0 or lane + direction > 2) return false;
		lane += direction;
		return true;
	}
	orchard_event update(double ms) {
		height -= ms / fall_time;
		if (height > 0) return ORCHARD_NOTHING;
		bool caught = lane == apple;
		if (caught) {
			score++;
			if (fall_time > 1000) fall_time -= 50;
		} else lives--;
		apple = random(0, 2);
		height = 1;
		return caught ? ORCHARD_CAUGHT : ORCHARD_MISSED;
	}
}

// ---- Sounds ----
sound@ apple_sound, move_sound, caught_sound, missed_sound;
sound@ make_sound(const string&in first, const string&in second, int ms) {
	tone_synth synth;
	synth.waveform_type = 3; // Sine wave.
	synth.volume = -10;
	synth.note_ms(first, ms);
	synth.rest_ms(ms);
	synth.note_ms(second, ms);
	synth.rest_ms(ms);
	return synth.write_wave_sound();
}
void play(sound@ s, float pan = 0, float pitch = 100) {
	if (@s == null) return;
	s.stop();
	s.pan = pan;
	s.pitch = pitch;
	s.play();
}

// ---- Touch ----
touch_gesture_manager touch;
touch_gesture_keyboard_interface@ menu_touch, game_touch;
void use_touch(touch_interface@ wanted) {
	menu_touch.force_release_all();
	game_touch.force_release_all();
	touch.clear_touch_interfaces();
	touch.add_touch_interface(wanted);
}
bool monitor_touch_in_forms(audio_form@ f) {
	touch.monitor();
	return false; // Let the form do its own work too.
}

// ---- The game ----
bool back_pressed() { return key_pressed(KEY_ESCAPE) or key_pressed(KEY_AC_BACK); }

void play_game() {
	use_touch(game_touch);
	orchard game;
	bool paused = false, was_active = true;
	timer clock, beep_timer;
	speak(system_is_mobile ? "Swipe left or right to move the basket. Tap to hear your score, tap with two fingers to pause." : "Move the basket with the left and right arrows. Space tells your score, P pauses.");
	while (game.lives > 0) {
		wait(5);
		touch.monitor();
		double passed = clock.elapsed;
		clock.restart();
		if (passed > 100) passed = 0; // The game was stopped in the meantime, so this isn't playing time.
		if (back_pressed()) break;
		if (key_pressed(KEY_P)) {
			paused = !paused;
			speak(paused ? "Paused" : "Go on");
		}
		bool active = is_window_active();
		if (!active) paused = true;
		else if (!was_active) speak("Paused");
		was_active = active;
		if (key_pressed(KEY_SPACE)) speak("%0 points, %1 lives".format(game.score, game.lives));
		if (paused) continue;
		int direction = 0;
		if (key_pressed(KEY_LEFT)) direction = -1;
		else if (key_pressed(KEY_RIGHT)) direction = 1;
		if (direction != 0 and game.move(direction)) play(move_sound, (game.lane - 1) * 40);
		orchard_event event = game.update(passed);
		if (event == ORCHARD_CAUGHT) play(caught_sound);
		else if (event == ORCHARD_MISSED) play(missed_sound);
		else if (beep_timer.elapsed > 300) {
			beep_timer.restart();
			play(apple_sound, (game.apple - 1) * 40, 60 + game.height * 60);
		}
	}
	speak("You caught %0 apples.".format(game.score));
	wait(1500);
	use_touch(menu_touch);
}

void main() {
	@apple_sound = make_sound("E5", "E5", 40);
	@move_sound = make_sound("A4", "A4", 20);
	@caught_sound = make_sound("C5", "G5", 80);
	@missed_sound = make_sound("D3", "A2", 200);
	@menu_touch = touch_gesture_keyboard_interface(touch, {{"swipe_right1f", KEY_DOWN}, {"swipe_down1f", KEY_DOWN}, {"swipe_left1f", KEY_UP}, {"swipe_up1f", KEY_UP}, {"double_tap1f", KEY_RETURN}, {"single_tap2f", KEY_ESCAPE}});
	@game_touch = touch_gesture_keyboard_interface(touch, {{"swipe_left1f", KEY_LEFT}, {"swipe_right1f", KEY_RIGHT}, {"single_tap1f", KEY_SPACE}, {"single_tap2f", KEY_P}});
	@audioform_default_background_callback = monitor_touch_in_forms;
	show_window("Night Orchard");
	use_touch(menu_touch);
	wait(50); // Give screen readers time to speak the title.
	menu m;
	m.intro_text = system_is_mobile ? "Night Orchard. Swipe right or left to choose, double tap to confirm." : "Night Orchard. Choose with the arrows and press enter.";
	m.add_item("Play", "play");
	m.add_item("Exit", "exit");
	m.set_focused_item(0, false);
	while (true) {
		wait(5); // So that the key which ended the game isn't seen again.
		m.automatic_intro = true;
		m.run();
		if (m.selected_item_id != "play") return;
		play_game();
	}
}
```

### The rules

The class `orchard` contains no key, no gesture and no sound. It is told that the basket moves or that some milliseconds have passed, and it answers what happened. This separation is what makes a second way of playing cheap. You can also test the rules by calling `update` in a loop, without a phone and without waiting.

### Two sets of gestures

A menu and the game need different gestures, so there are two interfaces, and `use_touch` exchanges them. In the menu, swiping right goes to the next item, as in the screen readers of phones, although the menu itself wants the down arrow. In the game, swiping right is the right arrow.

`force_release_all` ends any gesture in progress before the exchange. Otherwise a key that was held by a long press could remain down.

The gestures were chosen with some care:

* All of them use one or two fingers. Gestures with three or more often belong to the system or to the screen reader.
* None of them begins at the edge of the screen, where the system has gestures of its own.
* In the game a tap reacts at once. As the interface has nothing assigned to a double tap there, it doesn't need to wait whether a second tap follows. If you assign both, each single tap is delayed until that's clear, so keep double taps away from anything that must be fast.

### Touch inside menus

`m.run()` has its own loop, in which nobody would call `touch.monitor()`. The function `monitor_touch_in_forms` solves this. Everything that is assigned to `audioform_default_background_callback` is called by each menu, form and virtual dialog that is created afterwards, so touch works in all of them. Assign it before you create the first one.

### The back button

Android's back button or gesture arrives as the key `KEY_AC_BACK`. Your game receives it instead of being closed by the system, so you must react to it, or the player is stuck. Menus and forms already treat it like escape. In your own loops ask for both, as `back_pressed` does. iPhones have no such button, which is why there is always a gesture for it as well, here the tap with two fingers in the menu.

### Different words

A player with a phone has no use for "press space". `system_is_mobile` is true on Android and iOS, and it is used here only for the instructions. If you want to know whether there is a touch screen at all, for example on a laptop with one, use `touch.available`.

## Forms with several controls

In a form, the player needs tab to move between controls and the arrows to change one. With gestures, this can be left and right for the first, and up and down for the second:

```nvgt
#include "form.nvgt"
#include "touch_gestures.nvgt"

touch_gesture_manager touch;
bool monitor_touch_in_forms(audio_form@ f) {
	touch.monitor();
	return false;
}

void main() {
	@audioform_default_background_callback = monitor_touch_in_forms;
	dictionary gestures = {{"swipe_right1f", KEY_TAB}, {"swipe_up1f", KEY_UP}, {"swipe_down1f", KEY_DOWN}, {"double_tap1f", KEY_SPACE}, {"single_tap2f", KEY_ESCAPE}};
	int[] shift_tab = {KEY_LSHIFT, KEY_TAB};
	gestures.set("swipe_left1f", shift_tab); // Several keys at once are a list.
	touch.add_touch_interface(touch_gesture_keyboard_interface(touch, gestures));
	show_window("Settings");
	wait(50);
	audio_form f;
	f.create_window("Settings", false);
	int music = f.create_checkbox("Music", true);
	int volume = f.create_slider("Volume", 50, 0, 100, step_size = 10);
	int close = f.create_button("Close", true, true);
	f.focus(music);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

A value in the dictionary can be a list of keys that are pressed together, which gives shift+tab for going back. Double tap is assigned to space here, because space works on check boxes and buttons alike.

If this is too much for your players, build the screen from menus. A list of settings where each choice opens a small menu needs just three gestures and no explanations.

## Entering text

A text field of form.nvgt shows no on-screen keyboard. It reads the characters that arrive, and on a phone none do until something opens the keyboard. You have these choices:

* **The built-in `input_box`.** On Android and iOS it opens a dialog of the system with a normal text field. The player gets the keyboard they know, including dictation and their screen reader. This is the best choice for a name or an address. Your script stops while the dialog is open.
* **`start_text_input` and `stop_text_input`** open and close the on-screen keyboard while your own loop goes on, and `get_characters` returns what was typed. `SCREEN_KEYBOARD_SUPPORTED` tells you whether there is one, and `is_screen_keyboard_shown` whether it's visible now. The keyboard covers part of the screen, and your gesture areas with it.
* **joyboard.nvgt** is a spoken keyboard that is operated with a gamepad or the arrow keys. It is right for a player who holds a controller. It isn't an answer for touch by itself: gestures only arrive if you call the touch manager in its `callback`, and turn them into the arrow and enter keys.

This function uses the system's dialog on phones and a spoken one elsewhere:

```nvgt
#include "speech.nvgt"
#include "virtual_dialogs.nvgt"

// Returns an empty string if the player canceled.
string ask_name() {
	if (system_is_mobile) return input_box("Your name", "Type your name.");
	return virtual_input_box("Your name", "Type your name.");
}

void main() {
	show_window("Names");
	wait(50);
	string name = ask_name();
	name.trim_whitespace_this();
	speak(name == "" ? "No name" : "Hello, " + name);
	wait(1500);
}
```

The other virtual dialogs, such as `virtual_question`, are operated on a phone with the same gestures as menus, provided that you have assigned the background callback. Swiping moves between the buttons because these dialogs accept the arrow keys. The built-in `alert` and `question` also exist on phones and belong to the system, so they need no gestures from you.

## Screen readers on phones

On a computer, a screen reader listens to the keyboard and otherwise leaves the game alone. On a phone, it takes the fingers. When VoiceOver or TalkBack is on, a swipe normally moves its cursor and never reaches the application.

NVGT asks the system for an exception:

* On iOS, the window of the game is marked as an area for direct interaction, in which touches are supposed to go to the application although VoiceOver is running.
* On Android, the package says that the application wants direct touch. This is an entry that a screen reader may take into account, but nothing forces it to. If gestures don't arrive on your player's phone, they have to suspend their screen reader while playing.

This has consequences for speech. `speak` from speech.nvgt uses the screen reader if one is active and otherwise a `tts_voice`. So it keeps talking after a player has suspended TalkBack, whereas `screen_reader_speak` alone might be silent. Prefer `speak` in games for phones, and offer the voice settings from `tts_config` somewhere.

Also keep in mind:

* `screen_reader_is_speaking` always returns false on phones, so never wait for the end of a message with it.
* There is no braille output on phones.
* Tell the player the gestures at the start and offer them again in a help menu. Nobody can guess them.

## Using the whole screen

Gestures that press keys are fine for menus and slower games. For action, two thumbs that work independently are better. An interface can be limited to a part of the screen with four numbers from 0 to 1: left, right, top and bottom.

```nvgt
#include "speech.nvgt"
#include "touch_gestures.nvgt"

touch_gesture_manager touch;

class action_pad : touch_gesture_interface {
	action_pad(touch_gesture_manager@ parent) { super(parent, 0.5, 1, 0, 1); }
	void on_tap(touch_gesture@ g) override { speak(g.taps > 1 ? "Heavy blow" : "Blow"); }
	void on_long_press(touch_gesture@ g) override {
		if (g.phase == touch_gesture_began) speak("Shield up");
		else if (g.phase == touch_gesture_ended or g.phase == touch_gesture_cancelled) speak("Shield down");
	}
}

void main() {
	show_window("Two hands");
	touch_joystick_interface stick(touch, 0, 0.5, 0, 1);
	stick.set_keys(KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN);
	touch.add_touch_interface(stick);
	touch.add_touch_interface(action_pad(touch));
	timer step_timer;
	int x = 0, y = 0;
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		touch.monitor();
		if (step_timer.elapsed < 300) continue;
		int old_x = x, old_y = y;
		if (key_down(KEY_LEFT)) x--;
		if (key_down(KEY_RIGHT)) x++;
		if (key_down(KEY_UP)) y++;
		if (key_down(KEY_DOWN)) y--;
		if (x == old_x and y == old_y) continue;
		step_timer.restart();
		speak(x + ", " + y);
	}
}
```

The left half is a joystick. Its center is wherever the thumb lands, so nobody has to find a particular spot, and it holds down the arrow keys as long as the thumb is pushed to that side. The right half is a class of your own, derived from `touch_gesture_interface`, whose methods are called for each kind of gesture. A long press has a beginning and an end, which makes it a good shield.

A third possibility is `touch_explore_interface`. It divides the screen into named items that the player finds by sliding a finger, and activates with a double tap. This suits boards, cards and maps, where the position itself means something.

Whatever you choose, use big areas. Half a screen can be hit without looking, and a tenth can't.

Phones also have an accelerometer and a gyroscope, which the class `motion_sensor` reads. Tilting can be fun, but never make it the only way, because not everybody can do it.

## Orientation and size

Your script is told nothing when the device is turned. There is no event for it, but `get_window_width` and `get_window_height` give the current size, so you can notice it by comparing. Gesture positions are fractions of the window, so areas such as "left half" stay correct by themselves.

The simplest policy is to allow one orientation and forget the subject. This is done with a hint for SDL, the library that NVGT uses for its window:

```nvgt
#include "speech.nvgt"

void main() {
	sdl_set_hint("SDL_ORIENTATIONS", "LandscapeLeft LandscapeRight"); // Before the window exists.
	show_window("Orientation", WINDOW_FLAG_RESIZABLE);
	wait(50);
	bool first = true, landscape = false;
	while (!key_pressed(KEY_ESCAPE) and !key_pressed(KEY_AC_BACK)) {
		wait(5);
		bool now = get_window_width() > get_window_height();
		if (!first and now == landscape) continue;
		first = false;
		landscape = now;
		speak(landscape ? "Landscape" : "Portrait");
	}
}
```

The possible words are Portrait, PortraitUpsideDown, LandscapeLeft and LandscapeRight, separated by spaces. The hint must be set before the window is created.

If you set no hint, Android decides from the window. A window created with `WINDOW_FLAG_RESIZABLE` may turn freely, as far as the user's settings allow. Any other gets a fixed orientation from its initial shape, and as the window of `show_window` starts as a square, that should be portrait. If the orientation matters to your game, set the hint and don't rely on this.

## When the player leaves

On a phone, players leave all the time. A message arrives, the screen locks, somebody calls. NVGT has no event for this either. What you have is `is_window_active`, which is false while the game isn't in front or, on Android, the screen is off.

By default, the game doesn't even get to ask while it is in the background on Android, because the window library stops its loop until the player returns. For your script, a single `wait` then takes five minutes. iPhones suspend applications in the background as well. And at any time the system may end a suspended game completely without telling it.

Three habits cover all of these cases, and Night Orchard has the first two:

1. **Never trust a long step.** The loop measures how much time has passed since the last round. If it is more than 100 milliseconds, the player was away or the phone was busy, and the game acts as if no time had passed. Without this line, the apple would have hit the ground during the phone call.
2. **Pause when the window isn't active, and continue only when the player asks for it.** Someone who comes back needs a moment to put the phone in position.
3. **Save when something is achieved, not at the end.** There may be no end. After each level or purchase, write the state, for example with settings.nvgt or save_game.nvgt. Save under `DIRECTORY_PREFERENCES` or `DIRECTORY_APPDATA`, or let the settings class choose the place, because the directory of the game itself can't be written to on a phone.

A network connection won't survive a long absence, so be ready to connect again.

## Getting it onto the device

Compiling your project for distribution explains the process and Toolkit Configuration lists all options. These are the steps that are special for phones:

1. Put your sounds in a pack file, and embed it with `#pragma embed "sounds.dat"`. Open it as `"*sounds.dat"`. This is the way that is known to work.
2. In the .nvgtrc file of your project, set `product_name` and `product_identifier`, for example com.example.nightorchard. Never change the identifier after the first release.
3. If you use the microphone, add `android_permissions = android.permission.RECORD_AUDIO`, and in the game ask the player with `android_request_permission` before you record. For iOS, a sentence that explains the reason must be added to the application before it's signed, or the system ends the game when it opens the microphone.
4. For Android, install the Android SDK and Java, then run `nvgt -c -p android orchard.nvgt`. The result is an .apk file. With `android_install = 2` it is also installed if exactly one device is connected to the computer.
5. NVGT signs the .apk file with a key that it creates in your home directory, in the file .nvgt_android.keystore. Keep a copy. Without it, you can't release an update that installs over the old version.
6. For iOS, `nvgt -c -p ios orchard.nvgt` makes an .ipa file. NVGT doesn't sign it, and an iPhone doesn't accept unsigned applications, so you need a Mac with Apple's tools for that. Releasing for macOS and iOS leads through it step by step. Leave out all plugins for iOS, because the application can't load them.

Code that should exist only on one platform can be surrounded with `#if android` and `#endif`.

## Before you give it to others

* Play it with the screen reader on, and with it off.
* Turn the phone while playing, lock the screen, and let somebody call you.
* Press the back button on every screen.
* Play with headphones and with the speaker. Many phones have speakers that hardly separate left from right, so don't let the direction be the only information if you can avoid it.
* Try it on a slow phone, where a round of the loop takes longer.
* Ask somebody who has never seen the game to start it. If they can't find the first gesture, the introduction has to be better.

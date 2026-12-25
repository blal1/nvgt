# Audio Forms Tutorial
This page builds a settings dialog with audio_ui.nvgt, from the shortest possible form to one that checks its input and runs inside a game.

## A form in five lines
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Settings");
	ui_form f("Settings");
	ui_text_field@ name = f.add_text_field("&Name", "Player");
	ui_button@ ok = f.add_button("&OK", ui_button_default);
	f.add_button("Cancel", ui_button_cancel);
	if (f.run() is ok) alert("Saved", name.text);
}
```

Each `add` method creates a control and returns it. The user moves between them with tab in the order in which you add them. The ampersand marks the letter of the shortcut, here alt+n and alt+o.

`run` opens the form, waits until it is closed and returns the button that closed it. A default button, which enter presses, and a cancel button, which escape presses, close the form. Other buttons don't.

## Reacting while the form is open
Every control has the callbacks `on_change`, `on_activate`, `on_focus` and `on_blur`. They receive the control. A volume slider should be heard at once, for example:

```NVGT
#include "audio_ui.nvgt"

void volume_changed(ui_control@ control) {
	ui_slider@ slider = cast<ui_slider>(control);
	sound_default_mixer.volume = slider.value - 100;
}

void main() {
	show_window("Settings");
	ui_form f("Settings");
	ui_slider@ volume = f.add_slider("&Volume", 80);
	volume.suffix = " percent";
	@volume.on_change = volume_changed;
	f.add_button("Close", ui_button_cancel);
	f.run();
}
```

If you prefer to ask, call `was_changed` or `was_activated` in your loop. They return true once after it has happened.

## Checking the input
Set `closes` to false for a button that should only close the form if everything is right, and close the form yourself. The message is spoken first and then the field, as both wait for their turn.

```NVGT
#include "audio_ui.nvgt"

ui_text_field@ name, password;

void login(ui_control@ button) {
	if (name.text.empty()) {
		button.say("Enter your name.");
		name.focus();
	} else if (password.length < 4) {
		button.say("The password needs at least 4 characters.");
		password.focus();
	} else button.form.close(cast<ui_button>(button));
}

void main() {
	show_window("Login");
	ui_form f("Login");
	@name = f.add_text_field("&Name");
	name.max_length = 20;
	@password = f.add_text_field("&Password", "", ui_password);
	ui_button@ ok = f.add_button("&Log in", ui_button_default);
	ok.closes = false;
	@ok.on_activate = login;
	f.add_button("Cancel", ui_button_cancel);
	if (f.run() is ok) alert("Login", "Welcome, " + name.text);
}
```

## A complete settings dialog in a running game
This program has tabs, a list and a question on top of the form. The game goes on while the dialog is open: it counts the seconds, and tells them when the dialog is closed. `update` is called once in each pass of the loop and returns false when the form is closed.

```NVGT
#include "audio_ui.nvgt"

class settings_form : ui_form {
	ui_slider@ volume;
	ui_checkbox@ music;
	ui_list@ difficulty;
	ui_text_field@ name;
	ui_button@ save;
	settings_form() {
		super("Settings");
		ui_tabs@ tabs = add_tabs();
		ui_page@ sound_page = tabs.add_page("&Sound");
		@volume = sound_page.add_slider("&Volume", 80, 0, 100, 5);
		volume.suffix = " percent";
		@music = sound_page.add_checkbox("&Music", true);
		@music.on_change = ui_callback(this.music_changed);
		ui_page@ game_page = tabs.add_page("&Game");
		@name = game_page.add_text_field("Your &name", "Player");
		name.max_length = 20;
		@difficulty = game_page.add_list("&Difficulty", {"Easy", "Normal", "Hard"});
		difficulty.index = 1;
		ui_button@ reset = game_page.add_button("&Reset everything");
		@reset.on_activate = ui_callback(this.ask_reset);
		@save = add_button("Save", ui_button_default);
		add_button("Cancel", ui_button_cancel);
	}
	void music_changed(ui_control@ control) {
		if (!music.checked) say("The game will be quiet.");
	}
	void ask_reset(ui_control@ control) {
		ui_form question("Reset");
		question.description = "Do you want to restore all settings?";
		question.add_button("&Yes", ui_button_default);
		question.add_button("&No", ui_button_cancel);
		@question.on_close = ui_callback(this.reset_answered);
		show_dialog(question);
	}
	void reset_answered(ui_control@ control) {
		ui_form@ question = cast<ui_form>(control);
		if (question.result is null or !question.result.is_default) return;
		volume.value = 80;
		music.checked = true;
		name.text = "Player";
		difficulty.index = 1;
		question.say("Restored.");
	}
}

void main() {
	show_window("My game");
	speak("Press f1 for the settings, or escape to quit.");
	settings_form settings;
	timer game_time;
	while (true) {
		wait(5);
		// The game continues here.
		if (settings.is_open) {
			if (settings.update()) continue;
			if (settings.result is settings.save) speak("Saved for " + settings.name.text + ", " + settings.difficulty.text + ", volume " + settings.volume.value + ".");
			else speak("Nothing was changed.");
			speak("You have been here for " + game_time.elapsed / 1000 + " seconds.", false);
			continue;
		}
		if (key_pressed(KEY_F1)) settings.open();
		if (key_pressed(KEY_ESCAPE)) return;
	}
}
```

Deriving a class from `ui_form` keeps the controls and functions of a dialog together, but it isn't necessary. `show_dialog` opens a form on top of another one without stopping the game, and the outer form continues where it was.

In this example, canceling doesn't restore the previous values of the controls. If the form is opened again, set them from the settings of your game before you call `open`.

## Good dialogs
* Keep labels short and different from each other. The type of the control is spoken anyway, so "Name" is better than "Name field".
* Put the most important word first, because users often move on as soon as they recognize a control.
* Always have a cancel button, so that escape works.
* Begin with the control that is needed most. It doesn't have to be the first one if you pass it to `run` or `open`.

# ui_form
A dialog. It contains the controls, gives them the keys and speaks for them.

`ui_form(const string&in title = "");`

## Arguments:
* const string&in title = "": spoken when the form opens.

The form is derived from `ui_group`, whose methods, such as `add_button`, add the controls. Its `description` is spoken after the title and is the right place for the question or message of a dialog.

## Properties:
* `bool is_open` (read-only): whether the form is open.
* `ui_button@ result` (read-only): the button that closed the form, or null if it was closed in another way.
* `ui_control@ focused_control` (read-only): the control that has the focus, or null.
* `ui_form@ open_dialog` (read-only): the form that is open on top of this one, or null.
* `bool speak_positions = true`: whether lists and tabs say, for example, "2 of 5".
* `bool speak_shortcuts = true`: whether shortcuts are spoken with the controls.
* `bool skip_disabled = true`: whether tab passes over disabled controls. If false, they can be reached and are spoken as unavailable.
* `string last_search`: what was last searched for with control+f.
* `ui_speaker@ speaker`: what the form speaks through. If null, `ui_default_speaker` is used.
* `ui_input@ input`: where keys, text and the clipboard come from. If null, `ui_default_input` is used.
* `ui_key_callback@ on_key`: called for each key first. If it returns true, the form ignores the key.
* `ui_sound_callback@ on_sound`: called when a sound could be played. See `ui_sound_type`.
* `ui_callback@ on_close`: called after the form has been closed. It receives the form.

## Methods:
* `ui_button@ run(ui_control@ first = null);` Opens the form, waits until it is closed and returns its `result`. Your game stands still in the meantime.
* `void open(ui_control@ first = null);` Opens the form. The focus is placed on the given control, or else on the one that you focused before, or else on the first one.
* `bool update();` Handles all keys since the last call and returns at once. Call it in each pass of your loop. Returns false when the form is closed. The first call opens a form that has never been open.
* `void close(ui_button@ button = null);` Closes the form. The button becomes the `result`.
* `void show_dialog(ui_form@ form, ui_control@ first = null);` Opens another form on top of this open one, which continues when that one is closed. It uses the same speaker, input and sounds if it has none of its own.
* `bool set_focus(ui_control@ control, bool silent = false);` Moves the focus. If silent is true, nothing is spoken.
* `bool move_focus(int direction = 1);` Moves the focus as tab does, or as shift+tab if the direction is -1.
* `bool focus_after(ui_control@ control);` Focuses the given control, or the nearest one that can be focused if this one can't.
* `void speak_focus();` Speaks the focused control again.
* `void speak(const string&in text, bool interrupt = false);` Speaks through the form. The first text after a key press always interrupts.
* `void stop_speaking();` Stops speech.
* `ui_button@ get_default_button();` and `ui_button@ get_cancel_button();` Return the first such button, or null.

## Remarks:
Enter and escape also press buttons that aren't visible, so you can let escape close a form without showing a cancel button. They don't press disabled ones.

The key that opened a form doesn't reach it, even if it is still held.

If you call `run` in a callback of another form, that form and your game stand still. `show_dialog` avoids this.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Question");
	ui_form f("Quit");
	f.description = "Do you really want to quit?";
	ui_button@ yes = f.add_button("&Yes");
	yes.closes = true;
	f.add_button("&No", ui_button_cancel);
	int frames = 0;
	f.open();
	while (f.update()) {
		wait(5);
		frames++; // The game could continue here.
	}
	alert("Answer", f.result is yes ? "Goodbye." : "Good, you are staying.");
}
```

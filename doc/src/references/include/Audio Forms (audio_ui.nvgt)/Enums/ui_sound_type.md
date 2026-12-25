# ui_sound_type
The occasions on which a form offers to play a sound, for the `on_sound` callback of `ui_form`.

* ui_sound_open and ui_sound_close: the form was opened or closed.
* ui_sound_focus: the focus moves to another control.
* ui_sound_move: the user moves to another item of a list, or a slider changes.
* ui_sound_edge: there is nothing in this direction.
* ui_sound_wrap: a list or the tab key continues at the other end.
* ui_sound_activate: a button was pressed.
* ui_sound_check and ui_sound_uncheck: a check box or item was checked or unchecked, or an item was selected or unselected.
* ui_sound_error: something isn't possible, such as a character that isn't allowed.

## Example:
```NVGT
#include "audio_ui.nvgt"

sound@ click;

void play_sound(ui_form@ form, ui_sound_type type) {
	if (type == ui_sound_focus or type == ui_sound_move) @click = sound_play("click.ogg");
}

void main() {
	show_window("Sounds");
	ui_form f("Sounds");
	@f.on_sound = play_sound;
	f.add_list("Items", {"One", "Two", "Three"});
	f.add_button("Close", ui_button_cancel);
	f.run();
}
```

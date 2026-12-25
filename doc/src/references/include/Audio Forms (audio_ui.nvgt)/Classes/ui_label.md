# ui_label
Text that the user can read but not change, such as a status or an explanation.

`ui_label(const string&in label = "", const string&in text = "");`

## Properties:
* `string text`: the text. The up and down arrow keys read it again.
* `bool live = false`: whether a new text is spoken while the form is open, wherever the focus is. It waits until other speech has finished.

## Remarks:
Tab stops at labels, as there is no other way to read them. Set `focusable` to false if the text only needs to be spoken when it changes. The shortcut then goes to the control behind the label.

For a long text, use a `ui_text_field` with the flags `ui_multiline` and `ui_read_only`, in which the user can move by line and word.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Lobby");
	ui_form f("Lobby");
	ui_label@ players = f.add_label("Players", "1");
	players.live = true;
	f.add_button("Leave", ui_button_cancel);
	timer t;
	while (f.update()) {
		wait(5);
		if (t.elapsed > 5000) players.text = "2, Ann has joined";
	}
}
```

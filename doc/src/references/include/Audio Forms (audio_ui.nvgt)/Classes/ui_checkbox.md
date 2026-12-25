# ui_checkbox
A check box, which is either checked or not. Space changes it, and so does its shortcut.

`ui_checkbox(const string&in label = "", bool checked = false);`

## Properties:
* `bool checked`: the state.
* `bool read_only = false`: whether the user can only read the state. Unlike a disabled one, such a check box can be reached with tab.

## Methods:
* `void toggle();` Changes the state as the user does, with speech and `on_change`.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Options");
	ui_form f("Options");
	ui_checkbox@ hints = f.add_checkbox("Show &hints", true);
	f.add_button("OK", ui_button_default);
	f.run();
	alert("Hints", hints.checked ? "On" : "Off");
}
```

# ui_progress
Shows how far something has come, in percent.

`ui_progress(const string&in label = "", double value = 0);`

## Properties:
* `double value`: from 0 to 100. The user can't change it.
* `int announce_every = 10`: the value is spoken each time it passes a multiple of this number while the form is open, wherever the focus is. 0 turns this off.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Loading");
	ui_form f("Loading");
	ui_progress@ done = f.add_progress("Files");
	done.announce_every = 25;
	f.add_button("Cancel", ui_button_cancel);
	timer t;
	while (f.update()) {
		wait(5);
		done.value = t.elapsed / 100.0;
		if (done.value == 100) f.close();
	}
}
```

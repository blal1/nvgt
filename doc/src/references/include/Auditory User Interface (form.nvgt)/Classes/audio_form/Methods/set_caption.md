# set_caption
Sets the caption of a control.

`bool audio_form::set_caption(int control_index, string caption);`

## Arguments:
* int control_index: the index of the control.
* string caption: the new caption. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the control.

## Returns:
bool: true if the caption was successfully set, false otherwise.

## Remarks:
The shortcut is replaced along with the caption, so repeat the ampersand if the control should keep it. `get_caption` returns the caption without it.

The new caption isn't spoken until the user moves to the control again.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Player");
	audio_form f;
	f.create_window("Player", false);
	int play = f.create_button("&Play");
	int close = f.create_button("Close", false, true);
	f.focus(play);
	bool playing = false;
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_pressed(play)) {
			playing = !playing;
			f.set_caption(play, playing ? "&Pause" : "&Play");
			speak(f.get_caption(play));
		}
	}
}
```

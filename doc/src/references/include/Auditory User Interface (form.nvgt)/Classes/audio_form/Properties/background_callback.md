# background_callback
A function that is called at the start of every call to `monitor`.

`form_background_callback@ audio_form::background_callback;`

## Remarks:
The function has the signature `bool function(audio_form@ f)`. If it returns true and no key is down at that moment, the form does nothing more during this call to `monitor`. If it returns false, or if a key is held down, the form continues normally.

This lets you add something to a form without changing the loop that monitors it, for example keeping a network connection alive or adding a key to every form of your game. New forms get the value of the `audioform_default_background_callback` global variable.

## Example
```NVGT
#include "form.nvgt"

bool tell_time(audio_form@ f) {
	if (!key_pressed(KEY_F12)) return false;
	speak(TIME_HOUR + ":" + TIME_MINUTE);
	return true;
}

void main() {
	show_window("Background callback");
	audio_form f;
	@f.background_callback = tell_time;
	f.create_window("Press F12 for the time", false);
	int text = f.create_input_box("&Notes");
	int close = f.create_button("Close", false, true);
	f.focus(text);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

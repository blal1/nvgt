# set_keyboard_echo_update_callback
Sets a function to be called when the keyboard echo of the form is about to change.

`bool audio_form::set_keyboard_echo_update_callback(kb_echo_update_callback@ callback);`

## Arguments:
* kb_echo_update_callback@ callback: the function to call.

## Returns:
bool: true if the callback was set, false if it's null.

## Remarks:
The function has the signature `bool function(audio_form@ f, int echo)`, where `echo` is the new mode. If it returns false, this form keeps its current mode. When the change comes from F2, the `audioform_keyboard_echo` global variable has already been updated by then, and the new mode is spoken even if the function refuses it.

The user can change the echo mode at any time with F2 and shift+f2 in an input box. The purpose of the callback is to save that choice in the settings of your game. It's called by `set_default_keyboard_echo` as well.

To remove the callback, set the `kb_echo_update_callback` property to null.

## Example
```NVGT
#include "form.nvgt"

bool echo_changed(audio_form@ f, int echo) {
	// A real game would save the value here and assign it to audioform_keyboard_echo when it starts.
	show_window("Echo: " + audioform_keyboard_echo_string(echo));
	return true;
}

void main() {
	show_window("Echo");
	audio_form f;
	f.create_window("Press F2 to change the echo", false);
	f.set_keyboard_echo_update_callback(echo_changed);
	int text = f.create_input_box("&Text");
	int close = f.create_button("Close", true, true);
	f.focus(text);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

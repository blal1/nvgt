# set_custom_type
Sets the words that are spoken after the caption of a control in place of its type.

`bool audio_form::set_custom_type(int control_index, string custom_type);`

## Arguments:
* int control_index: the index of the control.
* string custom_type: the text to speak instead of the type, such as `"Dial"`. It can't be empty.

## Returns:
bool: true if the custom type was successfully set, false otherwise. If the text is empty, the error is `form_error_invalid_value`.

## Remarks:
Only what is spoken changes, the control works as before.

The custom type replaces everything that is said about the type, including things like read only or multi line. For a checkbox it also replaces the words checked or not checked when the user moves to it, so you'd need to update it with every change.

Once set, a custom type can be changed but not removed.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Custom types");
	audio_form f;
	f.create_window("Radio", false);
	int station = f.create_slider("&Frequency", 100, 88, 108, " megahertz", 0.5);
	f.set_custom_type(station, "Dial"); // Frequency Dial, rather than Frequency Slider.
	int close = f.create_button("Close", true, true);
	f.focus(station);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

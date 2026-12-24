# set_slider_text_value
Sets the text to speak when a slider has a certain value.

`bool audio_form::set_slider_text_value(int control_index, double value, const string&in text);`

## Arguments:
* int control_index: the index of the slider.
* double value: the value to give a name to.
* const string&in text: the text to speak in place of the value, or an empty string to speak the number again.

## Returns:
bool: true on success, false otherwise. Removing the text of a value that has none also returns false.

## Remarks:
The text is only used when the value is exactly equal. This is safe with whole numbers, and with step sizes such as 0.5 or 0.25. With a step of 0.1, rounding makes the slider miss some of the values.

You can name every value to turn the slider into a choice between a few options, or just some of them, for example 0 as "Muted".

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Named values");
	audio_form f;
	f.create_window("Settings", false);
	int volume = f.create_slider("&Volume", 5, 0, 10);
	f.set_slider_text_value(volume, 0, "Muted");
	f.set_slider_text_value(volume, 10, "Maximum");
	int close = f.create_button("Close", true, true);
	f.focus(volume);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

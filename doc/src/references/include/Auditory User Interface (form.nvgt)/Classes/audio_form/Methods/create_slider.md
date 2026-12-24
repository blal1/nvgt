# create_slider
Creates a slider and adds it to the form.

`int audio_form::create_slider(string caption, double default_value = 50, double minimum_value = 0, double maximum_value = 100, string text = "", double step_size = 1);`

## Arguments:
* string caption: the label of the slider. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the slider.
* double default_value = 50: the initial value. It isn't checked against the limits, so make sure that it's between them.
* double minimum_value = 0: the lowest value, which can be negative.
* double maximum_value = 100: the highest value.
* string text = "": text to speak directly after the value, such as `"%"` or `" meters"`. It can be changed later with `set_text`.
* double step_size = 1: how much an arrow key changes the value.

## Returns:
int: the control index of the new slider, or -1 if there was an error. To get error information, see `audio_form::get_last_error();`.

## Remarks:
Beware of the order: the default value comes before the limits.

The keys available to the user are:
* Right and up arrow: increase the value by a step. Left and down arrow: decrease it.
* Page up and page down: change the value by five steps.
* Home: go to the maximum. End: go to the minimum.

If the slider has more than 100 steps between its limits, the arrow and page keys move proportionally faster so that a long range doesn't take forever to cross. Holding control moves by exact steps.

`set_slider_text_value` gives names to certain values, which are spoken in place of the number.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Sliders");
	audio_form f;
	f.create_window("Sound settings", false);
	int volume = f.create_slider("&Volume", 80, 0, 100, "%");
	int speed = f.create_slider("Game &speed", 1.0, 0.5, 2.0, " times", 0.25);
	int quality = f.create_slider("&Quality", 1, 0, 2);
	f.set_slider_text_value(quality, 0, "Low");
	f.set_slider_text_value(quality, 1, "Medium");
	f.set_slider_text_value(quality, 2, "High");
	int close = f.create_button("Close", true, true);
	f.focus(volume);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
	alert("Settings", "Volume " + f.get_slider(volume) + ", speed " + f.get_slider(speed) + ", quality " + f.get_slider(quality));
}
```

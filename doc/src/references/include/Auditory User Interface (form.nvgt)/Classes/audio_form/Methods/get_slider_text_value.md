# get_slider_text_value
Returns the text associated with a value of a slider.

`string audio_form::get_slider_text_value(int control_index, double value);`

## Arguments:
* int control_index: the index of the slider to query.
* double value: the value whose text to look up.

## Returns:
string: the text set with `set_slider_text_value`, an empty string if the value has none, or `"-1"` if the control isn't a slider.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Slider texts");
	string[] names = {"Low", "Medium", "High"};
	audio_form f;
	f.create_window("Settings", false);
	int quality = f.create_slider("&Quality", 1, 0, names.length() - 1);
	for (uint i = 0; i < names.length(); i++) f.set_slider_text_value(quality, i, names[i]);
	int ok = f.create_button("&OK", true, true);
	f.focus(quality);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	alert("Quality", f.get_slider_text_value(quality, f.get_slider(quality)));
}
```

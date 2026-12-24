# get_slider_text_value
Intended to return the text associated with a value of a slider.

`string audio_form::get_slider_text_value(int control_index, double value);`

## Arguments:
* int control_index: the index of the slider to query.
* double value: the value whose text to look up.

## Returns:
string: currently always an empty string for a valid slider (see remarks), or `"-1"` if the control isn't a slider.

## Remarks:
In this version of the include the method doesn't return the texts set with `set_slider_text_value`. The slider itself speaks them correctly. If you need the text in your code, keep the names in an array of your own, indexed by the value of the slider.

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
	alert("Quality", names[int(f.get_slider(quality))]);
}
```

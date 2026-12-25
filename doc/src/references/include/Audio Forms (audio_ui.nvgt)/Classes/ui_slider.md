# ui_slider
A number that the user changes with the arrow keys.

`ui_slider(const string&in label = "", double value = 50, double minimum = 0, double maximum = 100, double step = 1);`

## Properties:
* `double value`: the present value. It is always kept between the limits.
* `double minimum`, `double maximum`: the limits. If you change them, set the value again afterwards.
* `double step`: how much the arrow keys change.
* `double page_step = 0`: how much page up and page down change. If it is 0, a tenth of the range.
* `string suffix`: spoken directly after the number, so it usually begins with a space.
* `ui_value_callback@ formatter`: a function that receives the value and returns the text to speak in place of the number and the suffix.

## Keys:
* Right and up: increase. Left and down: decrease.
* Page up and page down: increase or decrease by a larger step.
* Home and end: go to the minimum or maximum.

## Example:
```NVGT
#include "audio_ui.nvgt"

string speed_name(double value) { return value < 1 ? "slow" : value > 1 ? "fast" : "normal"; }

void main() {
	show_window("Speed");
	ui_form f("Speed");
	ui_slider@ speed = f.add_slider("&Speed", 1, 0, 2);
	@speed.formatter = speed_name;
	f.add_button("OK", ui_button_default);
	f.run();
	alert("Speed", speed_name(speed.value));
}
```

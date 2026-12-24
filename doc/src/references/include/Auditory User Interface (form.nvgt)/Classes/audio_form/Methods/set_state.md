# set_state
Sets whether a control is enabled and whether it's visible.

`bool audio_form::set_state(int control_index, bool enabled, bool visible);`

## Arguments:
* int control_index: the index of the control.
* bool enabled: is the control available for use?
* bool visible: can the user move to the control?

## Returns:
bool: true if the state was successfully set, false otherwise.

## Remarks:
A hidden control is skipped when the user presses tab, and `focus` fails on it. Your program can still read and change it. If you hide the control that is currently focused, call `focus` on another one. A button that is hidden is still pressed by enter or escape if it's the primary or cancel button.

A disabled control is announced as disabled, but the form doesn't stop the user from using it: buttons can be pressed and checkboxes toggled. Check `is_enabled` before you act on a button, as in the example. For input boxes and checkboxes, use `set_read_only`.

At least one control on the form must remain visible.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("States");
	audio_form f;
	f.create_window("Shop", false);
	int advanced = f.create_checkbox("Show &gift option");
	int gift = f.create_input_box("&Recipient");
	f.set_state(gift, true, false); // Hidden at first.
	int buy = f.create_button("&Buy", true);
	int close = f.create_button("Close", false, true);
	f.focus(advanced);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_visible(gift) != f.is_checked(advanced)) f.set_state(gift, true, f.is_checked(advanced));
		if (f.is_pressed(buy)) {
			if (!f.is_enabled(buy)) speak("You have already bought this.");
			else {
				speak("Thank you!");
				f.set_state(buy, false, true); // Now announced as a disabled button.
			}
		}
	}
}
```

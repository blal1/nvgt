# ui_button
A button. The user presses it with space or enter, with its shortcut, or with enter or escape from other controls.

`ui_button(const string&in label = "", ui_button_type type = ui_button_normal);`

## Arguments:
* const string&in label = "": the name of the button.
* ui_button_type type = ui_button_normal: `ui_button_default` for the one that enter presses, `ui_button_cancel` for the one that escape presses. Both close the form.

## Properties:
* `bool is_default`: whether enter presses the button from controls that don't need this key themselves.
* `bool is_cancel`: whether escape presses the button.
* `bool closes`: whether the form is closed when the button has been pressed. It is true for default and cancel buttons at first, and false for others.

## Remarks:
There are three ways to know that a button has been pressed: the return value of the form's `run` method or its `result` property if the button closes the form, the method `was_activated`, and the callback `on_activate`. The callback is called before the form is closed.

Holding a key presses a button only once. If several buttons are default or cancel buttons, the first one counts.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Dice");
	ui_form f("Dice");
	ui_button@ roll = f.add_button("&Roll");
	f.add_button("Close", ui_button_cancel);
	while (f.update()) {
		wait(5);
		if (roll.was_activated()) f.speak("" + random(1, 6));
	}
}
```

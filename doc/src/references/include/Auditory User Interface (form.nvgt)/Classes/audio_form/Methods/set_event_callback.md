# set_event_callback
Sets a function to be called when something happens to a control.

`bool audio_form::set_event_callback(int control_index, on_control_event_callback@ event_callback);`

## Arguments:
* int control_index: the index of the control.
* on_control_event_callback@ event_callback: the function to call, or null to remove the current one.

## Returns:
bool: true on success, false otherwise.

## Remarks:
See `on_control_event_callback` for how to write the function, and `control_event_type` for the events that exist and what the function can do with them.

To use the same function for all the controls of a form, set the `event_callback` property of the form before creating them.

## Example
```NVGT
#include "form.nvgt"

int age_check(audio_form@ f, int c, control_event_type event, dictionary@ args) {
	if (event != event_checkbox) return 0;
	if (f.is_checked(c)) return 0; // The box is about to be unchecked, which is fine.
	speak("You must read the rules first.");
	return 1; // Don't let the user check it.
}

void main() {
	show_window("Events");
	audio_form f;
	f.create_window("Join the game", false);
	int agree = f.create_checkbox("I &agree with the rules");
	f.set_event_callback(agree, age_check);
	int rules = f.create_button("&Read the rules");
	int close = f.create_button("Close", false, true);
	f.focus(agree);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.is_pressed(rules)) {
			speak("There are no rules.");
			f.set_event_callback(agree, null);
		}
	}
}
```

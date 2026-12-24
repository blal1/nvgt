# event_callback
The event callback given to controls as they are created.

`on_control_event_callback@ audio_form::event_callback;`

## Remarks:
Set this before creating the controls. It doesn't change those that already exist, for which there is `set_event_callback`. `reset` clears it.

See `on_control_event_callback` for how to write the function.

## Example
```NVGT
#include "form.nvgt"

int on_event(audio_form@ f, int c, control_event_type event, dictionary@ args) {
	if (event == event_slider) {
		double value;
		args.get("value", value);
		// A game could play a test sound at this volume.
		if (value == 100) speak("As loud as possible");
	} else if (event == event_list_cursor and args.exists("boundary")) speak("No more items");
	return 0; // Carry on.
}

void main() {
	show_window("Events");
	audio_form f;
	f.create_window("Settings", false);
	@f.event_callback = on_event;
	int volume = f.create_slider("&Volume", 50);
	int difficulty = f.create_list("&Difficulty", 0, false, true);
	f.add_list_item(difficulty, "Easy");
	f.add_list_item(difficulty, "Hard");
	int close = f.create_button("Close", true, true);
	f.focus(volume);
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
	}
}
```

# audio_form
This class facilitates the easy creation of user interfaces that convey their usage entirely through audio.

`audio_form();`

## Remarks
* Many of the methods in this class only work on certain types of controls, and will return false and set an error value if used on invalid types of controls. This will generally be indicated in the documentation for each function.
* Exceptions are not used here. Instead, we indicate errors through `audio_form::get_last_error()`.
* An audio form object can have up to 50 controls.
* You can set an event callback to respond to control interactions, and a prespeech callback to intercept speech output.

## Example
```nvgt
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window("Settings Dialog");
	int name_field = f.create_input_box("Your name:", "", 100);
	int volume = f.create_slider("Volume:", 0, 100, 50);
	int enable_sounds = f.create_checkbox("Enable sounds", true);
	int ok_btn = f.create_button("OK", true);
	int cancel_btn = f.create_button("Cancel", false, true);

	while (true) {
		wait(5);
		f.monitor();
		if (f.is_pressed(ok_btn)) {
			string name = f.get_text(name_field);
			int vol = f.get_slider(volume);
			bool sounds = f.is_checked(enable_sounds);
			alert("Saved", "Name: " + name + ", Volume: " + vol + ", Sounds: " + sounds);
			break;
		}
		if (f.is_pressed(cancel_btn))
			break;
	}
}
```

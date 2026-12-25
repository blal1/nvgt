# ui_control
The base class of everything that can be in a form. Derive a class from it to create a control of your own.

`ui_control(const string&in label = "");`

## Arguments:
* const string&in label = "": the name of the control. An ampersand marks the letter of the shortcut, and two of them stand for a real ampersand.

## Properties:
* `string label`: reading it returns the name without ampersands.
* `string shortcut`: the letter or digit that is pressed together with alt, or an empty string.
* `bool enabled = true`: whether the user can operate the control.
* `bool visible = true`: whether the control exists for the user.
* `bool focusable = true`: whether tab stops here.
* `string role`: spoken as the type of the control instead of the usual one.
* `string description`: more information, spoken after the value.
* `var user_data`: anything that you want to keep with the control.
* `ui_control@ parent` (read-only): the group or form that contains the control, or null.
* `ui_form@ form` (read-only): the form that contains the control, or null.
* `bool focused` (read-only): whether the control has the focus.
* `ui_callback@ on_focus`: called after the control has received the focus.
* `ui_callback@ on_blur`: called when the user leaves the control.
* `ui_callback@ on_change`: called after the user has changed the value.
* `ui_callback@ on_activate`: called when the control is activated, for example when a button is pressed.

## Methods:
* `bool focus();` Moves the focus here. Returns false if the control isn't in a form or can't be focused.
* `bool was_activated();` and `bool was_changed();` Return true if this has happened since the last call.
* `void activate();` Activates the control as if the user had done it. Does nothing if it is disabled.
* `bool is_enabled();` and `bool is_shown();` Unlike the properties, these also consider the groups and tabs that contain the control.
* `bool can_focus();` Whether the control can receive the focus at the moment.
* `bool is_inside(const ui_control@ container);` Whether the control is the container or somewhere in it.
* `void say(const string&in text, bool interrupt = false);` Speaks through the form.
* `void speak_value();` Speaks the present value.
* `string describe();` Returns what is spoken when the control receives the focus.

## Methods to override:
* `string describe_role();`, `string describe_state();`, `string describe_value();` and `string describe_position();` The parts of what is spoken. Return an empty string for nothing.
* `bool handle_key(ui_key@ key);` Called for each key while the control has the focus, except for tab, control alone and shortcuts. Return true if you have used the key.
* `bool handle_text(const string&in text);` Called with characters that have been typed.
* `bool accepts_text();` Return true if characters that are typed with the right alt key belong to the control rather than being shortcuts.
* `void handle_focus();` Called just before the control is spoken.
* `void handle_shortcut(bool unique);` Called when the shortcut is pressed. The argument is false if other controls have the same one.
* `bool find(const string&in text, int direction = 1);` and `bool can_find();` Make control+f and f3 work.

In these methods, call `fire_change` after a change by the user, `fire_activate` when the control is activated, and `play` with a `ui_sound_type` for a sound.

## Remarks:
A control can only be in one form or group at a time. A handle to it stays valid after it has been removed, and it can be added again.

The words that these methods return or speak are yours. Pass those that should be translated with the others through `form_text`.

## Example:
```NVGT
#include "audio_ui.nvgt"

// Sets a direction with the left and right arrow keys.
class compass : ui_control {
	int degrees = 0;
	compass(const string&in label) { super(label); }
	string describe_role() override { return "Compass"; }
	string describe_value() override { return degrees + " degrees"; }
	bool handle_key(ui_key@ key) override {
		if (key.code != KEY_LEFT and key.code != KEY_RIGHT) return false;
		degrees = (degrees + (key.code == KEY_LEFT ? 315 : 45)) % 360;
		speak_value();
		fire_change();
		return true;
	}
}

void main() {
	show_window("Compass");
	ui_form f("Course");
	compass c("&Direction");
	f.add(c);
	f.add_button("OK", ui_button_default);
	f.run();
	alert("Course", c.describe_value());
}
```

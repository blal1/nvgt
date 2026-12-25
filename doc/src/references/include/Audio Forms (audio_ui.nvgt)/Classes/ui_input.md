# ui_input and ui_key
`ui_input` is the interface from which forms receive keys, typed text and the clipboard. Implement it to operate a form with something else than the keyboard, or to test your forms without a window.

1. `ui_key@[]@ get_keys();`
2. `string get_text();`
3. `void flush();`
4. `string get_clipboard();`
5. `void set_clipboard(const string&in text);`

* `get_keys` returns the keys that were pressed or repeated since the last call.
* `get_text` returns the characters that were typed since the last call.
* `flush` forgets both. It is called when a form opens.

## ui_key
`ui_key(int code, bool shift = false, bool ctrl = false, bool alt = false);`

* `int code`: one of the values in the `key_code` enum.
* `bool shift`, `bool ctrl`, `bool alt`: whether these were held.
* `bool right_alt = false`: whether it was only the right alt key. It types characters in many keyboard layouts.
* `bool repeated = false`: whether the key is being held rather than newly pressed.
* `string character`: what the key types in the user's keyboard layout, or an empty string.
* `string command`: the same, but a Latin letter or a digit for all keys that have one.
* `bool matches(const string&in letter);` Whether the key stands for this lowercase letter or digit, by `character` or by `command`.

For a letter in a command such as control+s, call `key.matches("s")` instead of comparing the code with `KEY_S`. The code describes the position of the key on a US keyboard.

## Remarks:
Assign your object to the `input` property of a form, or to the global property `ui_default_input`.

The class `ui_keyboard` is the usual implementation. It can also be extended, for example to turn buttons of a gamepad into keys.

## Example:
```NVGT
#pragma console
#include "audio_ui.nvgt"

// Types a name, presses enter and prints what the form speaks, all without a window.
class robot : ui_input, ui_speaker {
	ui_key@[] keys;
	string text;
	ui_key@[]@ get_keys() {
		ui_key@[] result = keys;
		keys.resize(0);
		return result;
	}
	string get_text() {
		string result = text;
		text = "";
		return result;
	}
	void flush() {}
	string get_clipboard() { return ""; }
	void set_clipboard(const string&in text) {}
	void speak(const string&in text, bool interrupt) { println(text); }
	void stop() {}
}

void main() {
	robot r;
	ui_form f("Login");
	@f.input = r;
	@f.speaker = r;
	ui_text_field@ name = f.add_text_field("&Name");
	f.add_button("OK", ui_button_default);
	f.open();
	r.text = "Ann";
	r.keys.insert_last(ui_key(KEY_RETURN));
	f.update();
	println(name.text + ", " + (f.is_open ? "open" : "closed"));
}
```

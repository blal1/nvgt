# is_disallowed_char
Determines whether a string contains characters that a control doesn't accept, according to `set_disallowed_chars`.

`bool audio_form::is_disallowed_char(int control_index, string char, bool search_all = true);`

## Arguments:
* int control_index: the index of the control whose rules to apply.
* string char: the character or characters to check.
* bool search_all = true: if this is true, each character of the string is checked. If it's false, the string is treated as a single character, so only use this for strings of length 1.

## Returns:
bool: true if at least one of the characters isn't allowed, false otherwise.

## Remarks:
This checks the string that you pass, not the text of the control. The form applies the rules itself when the user types or pastes, but not when you call `set_text`, which is when this method can be handy.

## Example
```NVGT
#include "form.nvgt"

void main() {
	audio_form f;
	f.create_window();
	int age = f.create_input_box("Age");
	f.set_disallowed_chars(age, "0123456789", true); // Only allow digits.
	string saved = "12a"; // Perhaps read from a file.
	if (f.is_disallowed_char(age, saved)) alert("Error", saved + " isn't a valid age.");
	else f.set_text(age, saved);
}
```

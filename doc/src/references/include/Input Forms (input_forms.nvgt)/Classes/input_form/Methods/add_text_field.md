# add_text_field
Adds an input box to the form.

`bool input_form::add_text_field(string name, string label, string default_value = "", bool required = false, bool secure = false, string disallowed_chars = "");`

## Arguments:
* string name: the key of the field in the dictionary of results.
* string label: the caption of the input box.
* string default_value = "": the initial text.
* bool required = false: must the field contain something?
* bool secure = false: should what is typed be hidden, as for a password?
* string disallowed_chars = "": characters that the user can't type.

## Returns:
bool: true if the field was added.

## Remarks:
The result is a string.

A required field only has to contain something, spaces are enough. When the user types one of the characters in disallowed_chars, it is refused and the form's `char_disallowed_description` is spoken. Set that property before you add the field to change the message.

For multiline text, a minimum or maximum length, or a list of allowed characters, create a `text_field` object yourself.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Login");
	input_form form("Login");
	form.add_text_field("user", "&Username", "", true, false, " ");
	form.add_text_field("pass", "&Password", "", true, true);
	dictionary@ result = form.run();
	if (!form.user_canceled) alert("Login", "Welcome back, " + string(result["user"]));
}
```

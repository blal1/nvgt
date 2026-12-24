# Included field types
The classes behind the `add_*` methods of `input_form`. All of them extend `input_field`.

1. `text_field(input_form@ parent, string name, string label, string default_value = "", bool required = false);`
2. `number_text_field(input_form@ parent, string name, string label, int default_value = -1, bool required = false);`
3. `checkbox_field(input_form@ parent, string name, string label, bool default_value = false, bool required = false, bool require_check = true);`
4. `choice_input_field(input_form@ parent, string name, string label, bool required = false, string[] choices = {});`

## Remarks:
Create these objects yourself when you need an option that the `add_*` methods don't offer, such as a multiline text or a minimum length. Set their properties, then append them to the `fields` array of the form before running it. The arguments have the same meaning as those of the corresponding methods.

`text_field` has these properties:
* bool secure = false: hide what is typed, as for a password.
* bool multiline = false: allow several lines.
* bool readonly = false: only let the user read the text.
* int min_length = 0: the minimum length in bytes. It's only checked if the field is required.
* int max_length = 0: the maximum length in bytes, or 0 for no limit.
* string default_value: the initial text.

Its method `bool set_disallowed_chars(string chars, bool only_use_disallowed_chars, string char_disallowed_description = "")` forbids the given characters, or all others if the second argument is true. The description is spoken when the user types something that isn't allowed. If it's empty, the `char_disallowed_description` property of the form is used.

The method `bool is_valid_text()` returns true if the text isn't empty and reaches the minimum length. Override it in a class of your own to add other conditions.

`number_text_field` extends `text_field` and only accepts digits.

`checkbox_field` has the properties `default_value` and `require_check`.

`choice_input_field` has a `choices` array, and a method `void add_choice(string choice)` that adds to it.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Feedback");
	input_form form("Send feedback");
	choice_input_field subject(form, "subject", "&Subject");
	subject.add_choice("Bug");
	subject.add_choice("Suggestion");
	form.fields.insert_last(subject);
	text_field message(form, "message", "&Message", "", true);
	message.multiline = true;
	message.min_length = 10;
	form.fields.insert_last(message);
	form.invalid_input_message = "Please write at least 10 characters.";
	dictionary@ result = form.run();
	if (!form.user_canceled) alert(string(result["subject"]), string(result["message"]));
}
```

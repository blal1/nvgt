# input_form
A dialog that asks the user for several pieces of information.

`input_form(string title, audio_form@ form = null);`

## Arguments:
* string title: the title of the dialog, which is spoken.
* audio_form@ form = null: the audio form to use, or null to create one. A form that you pass is emptied.

## Remarks:
Add fields with the `add_*` methods, then call `run`, or `monitor` in a loop of your own.

The title is only spoken. It doesn't change the title of the game window, and doesn't create one, so call `show_window` first. The title is currently spoken twice, once when the object is created and once when the form opens, so create the object right before you run it.

The same object can be run again. Each time, the fields start with their default values.

Further properties and methods, which you'll rarely need:
* audio_form@ main_form: the audio form that contains the controls.
* input_field@[] fields: the fields in order. Custom fields are added here.
* bool is_dialog = true: should the word dialog be spoken after the title?
* int ok_btn and int cancel_btn: the indexes of the two buttons on `main_form`.
* string char_disallowed_description: what `text_field::set_disallowed_chars` uses if it isn't given a description. Number fields copy it as they are created. The default is "you can't type this here".
* bool setup(), bool configure() and bool fill_form(dictionary@ d): used internally to create the controls and to collect the results.

## Example
```NVGT
#include "input_forms.nvgt"

void main() {
	show_window("Simple form");
	input_form form("Enter your name");
	form.add_text_field("name", "Name", "", true);
	dictionary@ result = form.run();
	if (!form.user_canceled) alert("Hello", "Hello, " + string(result["name"]) + "!");
}
```

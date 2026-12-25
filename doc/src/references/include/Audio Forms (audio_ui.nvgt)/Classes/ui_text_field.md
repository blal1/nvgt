# ui_text_field
A field for text, with one or several lines, which can be hidden or read-only.

`ui_text_field(const string&in label = "", const string&in text = "", int flags = 0);`

## Arguments:
* const string&in label = "": the name of the field.
* const string&in text = "": the text at the beginning.
* int flags = 0: a combination of `ui_multiline`, `ui_password` and `ui_read_only`, joined with `|`.

## Properties of the text:
* `string text`: the content. Lines are separated by `\n`, and other line breaks are converted. Setting it moves the cursor, and forgets what could be undone.
* `int length` (read-only): the number of characters.
* `int cursor`: the number of characters before the cursor. Setting it ends the selection.
* `int line`, `int column`, `int line_count` (read-only): counted from 1.
* `bool has_selection`, `int selection_start`, `int selection_end`, `string selected_text` (read-only): what is selected.
* `bool can_undo`, `bool can_redo` (read-only).

## Settings:
* `bool multiline` (read-only): whether the field has several lines. It is chosen with a flag when the field is created.
* `bool password`: whether the text is hidden. It is never spoken or copied.
* `bool read_only`: whether the user can only read and copy the text.
* `int max_length = 0`: how many characters fit, or 0 for no limit.
* `string allowed_characters`: if it isn't empty, only these can be entered.
* `string disallowed_characters`: these can't be entered.
* `bool enter_inserts_line = true`: what enter does in a field with several lines. If false, it presses the default button, and shift+enter inserts a line.
* `bool select_on_focus = true`: whether everything is selected when the focus enters a field with one line, so that typing replaces the text.
* `bool searchable = true`: whether control+f works in a field with several lines.
* `ui_echo_mode echo = ui_default_echo`: what is spoken during typing.

## Methods:
* `bool insert(const string&in text);` Inserts text at the cursor and replaces the selection. Returns false if it isn't allowed or doesn't fit. The user can undo this.
* `void select(int start, int end = -1);` Selects from one character up to but not including another, or to the end of the text.
* `string get_line(int number);` Returns an empty string if there is no such line.
* `bool move_to(int line, int column = 1);` Moves the cursor. Returns false if there is no such line.
* `bool undo();` and `bool redo();` Return false if there is nothing to undo or redo.
* `bool find(const string&in text, int direction = 1);` Moves the cursor to the next match, or to the previous one if the direction is -1. Upper and lower case are the same. The search continues at the other end of the text. Returns false if there is no other match.
* `bool accepts(const string&in text);` Override it to decide what the user can enter. It receives what is about to be typed or pasted.
* `void speak_character();`, `void speak_word();` and `void speak_line();` Speak what is at the cursor.

## Keys:
* Left and right: move by character. With control: move by word.
* Up and down: move by line. In a field with one line, they read it again.
* Page up and page down: move by 10 lines.
* Home and end: go to the start or end of the line. With control: of the text.
* Shift with any of these: select.
* Control+a: select everything.
* Control+c, control+x and control+v: copy, cut and paste. Control+insert, shift+delete and shift+insert also work.
* Backspace and delete: delete a character, the selection, or a word together with control.
* Control+z: undo. Control+y or control+shift+z: redo.
* Enter: insert a line in a field with several lines. Control+enter presses the default button.

## Remarks:
Text that was replaced by accident can be restored with control+z, also after everything was selected because the focus entered the field.

Many screen readers can speak typed characters themselves. If your users hear everything twice, offer a setting that changes `ui_default_echo`.

`allowed_characters` and similar settings apply to what the user enters and to `insert`, but not to the `text` property. Setting `max_length` doesn't shorten a text that is there already.

## Example:
```NVGT
#include "audio_ui.nvgt"

void main() {
	show_window("Character");
	ui_form f("Character");
	ui_text_field@ name = f.add_text_field("&Name");
	name.max_length = 20;
	ui_text_field@ age = f.add_text_field("&Age");
	age.allowed_characters = "0123456789";
	ui_text_field@ story = f.add_text_field("&Story", "", ui_multiline);
	ui_button@ ok = f.add_button("OK", ui_button_default);
	f.add_button("Cancel", ui_button_cancel);
	if (f.run() is ok) alert(name.text, "Age " + age.text + ", " + story.line_count + " lines of story");
}
```

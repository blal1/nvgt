# set_text
Sets the text of an input box, status bar or slider.

`bool audio_form::set_text(int control_index, string new_text);`

## Arguments:
* int control_index: the index of the control.
* string new_text: the new text.

## Returns:
bool: true if the operation was successful, false otherwise.

## Remarks:
In an input box, the cursor goes to the beginning and nothing is selected any more. The maximum length and the disallowed characters aren't checked. Carriage returns are removed from the text, so both `"\r\n"` and `"\n"` can be used between lines.

On a slider, the text is what is spoken after the value, as with the `text` argument of `create_slider`.

Nothing is spoken. To add to the text without moving the user's cursor, use `add_text`.

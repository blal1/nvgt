# set_overwrite_mode
Turns overwrite mode on or off for an input box.

`bool audio_form::set_overwrite_mode(int control_index, bool overwrite);`

## Arguments:
* int control_index: the index of the input box.
* bool overwrite: if this is true, typed characters replace the one at the cursor instead of being inserted.

## Returns:
bool: true on success, false on failure.

## Remarks:
This is off by default. In overwrite mode, each typed character replaces the one at the cursor, and the cursor moves on to the next. The text can't become longer this way: nothing happens if the user types at the end of the text or in an empty input box.

To let the user replace a suggested text by typing, use `select_text`.

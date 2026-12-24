# set_overwrite_mode
Turns overwrite mode on or off for an input box.

`bool audio_form::set_overwrite_mode(int control_index, bool overwrite);`

## Arguments:
* int control_index: the index of the input box.
* bool overwrite: if this is true, typed characters replace the one at the cursor instead of being inserted.

## Returns:
bool: true on success, false on failure.

## Remarks:
This mode isn't fit for use in this version of the include. The cursor stays where it is after each character, so the next one replaces it again, and nothing can be typed in an empty input box or at the end of the text. Leave it off, which is the default.

To let the user replace a suggested text by typing, use `select_text`.

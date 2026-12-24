# get_text
Returns the text of an input box or status bar.

`string audio_form::get_text(int control_index);`

## Arguments:
* int control_index: the index of the control to retrieve the text from.

## Returns:
string: the text of the control, or an empty string if there was an error.

## Remarks:
Lines are separated by `"\r\n"` in the returned text, although the form stores them with `"\n"` alone. For this reason, the length and byte offsets of the returned string differ from those used by `get_text_cursor`, `select_text` and `edit_text` when there are several lines. `get_text_reference` returns the text as it's stored.

To get the label of the control, use `get_caption`.

# get_text_cursor
Returns the position of the cursor in an input box.

`int audio_form::get_text_cursor(int control_index);`

## Arguments:
* int control_index: the index of the input box.

## Returns:
int: the byte offset of the cursor from the beginning of the text, starting from 0, or -1 if there was an error.

## Remarks:
The offset refers to the text returned by `get_text_reference`.

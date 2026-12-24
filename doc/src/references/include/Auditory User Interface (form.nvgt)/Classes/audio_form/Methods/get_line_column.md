# get_line_column
Returns the column of the cursor in an input box.

`int audio_form::get_line_column(int control_index);`

## Arguments:
* int control_index: the index of the input box.

## Returns:
int: the column in the current line, starting from 1, or -1 if there was an error.

## Remarks:
Columns are counted in bytes, so characters outside of ASCII count for more than one.

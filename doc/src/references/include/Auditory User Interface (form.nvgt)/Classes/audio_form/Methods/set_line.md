# set_line
Moves the cursor of an input box to a line and column.

`bool audio_form::set_line(int control_index, int line, int col = 1, bool speak_result = false);`

## Arguments:
* int control_index: the index of the input box.
* int line: the number of the line, starting from 1.
* int col = 1: the column in that line, starting from 1.
* bool speak_result = false: should the new line be spoken?

## Returns:
bool: true if the cursor was moved, false if there was an error or the line doesn't exist.

## Remarks:
Any selection is removed. A column beyond the end of the line is reduced to the end.

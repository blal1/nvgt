# focus_silently
Moves the keyboard focus to a control without speaking anything.

`bool audio_form::focus_silently(int control_index);`

## Arguments:
* int control_index: the index of the control to focus.

## Returns:
bool: true if the control was successfully focused, false otherwise.

## Remarks:
Use this when you speak something of your own instead, or to choose which control of a subform the user will land on when they enter it.

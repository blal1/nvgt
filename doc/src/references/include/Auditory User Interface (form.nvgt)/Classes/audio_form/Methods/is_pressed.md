# is_pressed
Determines whether a button has been pressed since the last call.

`bool audio_form::is_pressed(int control_index);`

## Arguments:
* int control_index: the index of the button to query.

## Returns:
bool: true if the button was pressed, false otherwise.

## Remarks:
Calling this method resets the state of the button, so it returns true only once for each press. If you need the answer in several places, store it in a variable.

A press is remembered until you ask for it, so check every button in each iteration of the loop. This only works on buttons.

# get_slider
Returns the value of a slider.

`double audio_form::get_slider(int control_index);`

## Arguments:
* int control_index: the index of the slider to query.

## Returns:
double: the current value of the slider, or -1 if there was an error.

## Remarks:
A slider can legitimately have the value -1. If yours can, use `get_last_error` to tell the difference.

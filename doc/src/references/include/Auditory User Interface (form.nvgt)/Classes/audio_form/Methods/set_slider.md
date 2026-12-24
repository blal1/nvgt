# set_slider
Sets the value of a slider, and optionally its limits.

`bool audio_form::set_slider(int control_index, double value, double min = -1, double max = -1);`

## Arguments:
* int control_index: the index of the slider.
* double value: the value to set.
* double min = -1: the new minimum value, or -1 to keep the limits.
* double max = -1: the new maximum value, or -1 to keep the limits.

## Returns:
bool: true if the operation was successful, false otherwise. If the value is outside of the limits, it isn't changed and the error is `form_error_invalid_value`.

## Remarks:
The limits only change if both are greater than -1. This means that negative limits can only be set when creating the slider. The new limits are kept even if the value turns out to be outside of them.

Nothing is spoken and the event callback isn't called.

# set_slider
Sets the value of a slider, and optionally its limits.

`bool audio_form::set_slider(int control_index, double value, double min = -1, double max = -1);`

## Arguments:
* int control_index: the index of the slider.
* double value: the value to set.
* double min = -1: the new minimum value. If it is omitted or exactly -1, the current minimum is kept.
* double max = -1: the new maximum value. If it is omitted or exactly -1, the current maximum is kept.

## Returns:
bool: true if the operation was successful, false otherwise. If the value is outside of the limits, or the maximum would be less than the minimum, the error is `form_error_invalid_value`.

## Remarks:
A limit of exactly -1 can only be set when creating the slider, with `audio_form::create_slider`. The new limits are kept even if the value turns out to be outside of them, in which case the value isn't changed.

Nothing is spoken and the event callback isn't called.

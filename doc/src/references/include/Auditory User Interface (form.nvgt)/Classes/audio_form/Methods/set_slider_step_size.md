# set_slider_step_size
Sets the amount by which an arrow key changes a slider.

`bool audio_form::set_slider_step_size(int control_index, double new_size);`

## Arguments:
* int control_index: the index of the slider.
* double new_size: the new step size, which must be greater than 0.

## Returns:
bool: true on success, false otherwise.

## Remarks:
Page up and page down use five times this value. On sliders with more than 100 steps the keys move faster. See `create_slider` for details.

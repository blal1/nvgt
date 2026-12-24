# set_progress
Sets the value of a progress bar.

`bool audio_form::set_progress(int control_index, int value);`

## Arguments:
* int control_index: the index of the progress bar.
* int value: the percentage, from 0 to 100.

## Returns:
bool: true if the operation was successful, false otherwise. If the value is out of range, the progress stays the same and the error is `form_error_invalid_value`.

## Remarks:
If the progress bar was created with a `speak_interval` of 0, every call to this method announces the value, even if it hasn't changed. Otherwise the timer takes care of the announcements. See `create_progress_bar`.

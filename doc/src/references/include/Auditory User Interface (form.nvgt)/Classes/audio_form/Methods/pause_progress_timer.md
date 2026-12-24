# pause_progress_timer
Stops the regular announcements of a progress bar.

`bool audio_form::pause_progress_timer(int control_index);`

## Arguments:
* int control_index: the index of the progress bar.

## Returns:
bool: true if the timer was paused, false otherwise. If it wasn't running, the error is `form_error_invalid_operation`.

## Remarks:
Call this when the work is interrupted. `activate_progress_timer` starts the announcements again. The timer stops by itself once the progress bar has announced 100 percent.

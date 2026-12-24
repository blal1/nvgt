# activate_progress_timer
Starts the regular announcements of a progress bar.

`bool audio_form::activate_progress_timer(int control_index);`

## Arguments:
* int control_index: the index of the progress bar.

## Returns:
bool: true if the timer was started, false otherwise.

## Remarks:
Call this when the work begins if the progress bar was created with a `speak_interval` other than 0. Without it, the progress is only spoken when the user moves to the control. Announcements are made while the progress bar is focused.

If the interval is 0 the error is `form_error_invalid_value`, and if the timer is already running it's `form_error_invalid_operation`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Progress timer");
	audio_form f;
	f.create_window("Loading", false);
	int bar = f.create_progress_bar("Progress", 2); // Every 2 seconds.
	f.focus(bar);
	f.activate_progress_timer(bar);
	timer work;
	while (work.elapsed < 10000) {
		wait(5);
		f.monitor();
		f.set_progress(bar, work.elapsed / 100);
	}
	f.pause_progress_timer(bar);
}
```

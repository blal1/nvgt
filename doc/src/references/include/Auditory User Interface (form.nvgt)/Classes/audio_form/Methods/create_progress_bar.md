# create_progress_bar
Creates a progress bar and adds it to the form.

`int audio_form::create_progress_bar(string caption, int speak_interval = 5, bool speak_global = true);`

## Arguments:
* string caption: the label of the progress bar. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses it.
* int speak_interval = 5: the number of seconds between two announcements of the percentage while the control is focused, or 0 to announce it each time `set_progress` is called.
* bool speak_global = true: if the interval is 0, should changes be announced even when another control is focused?

## Returns:
int: the control index of the new progress bar, or -1 if there was an error. To get error information, look at `audio_form::get_last_error();`.

## Remarks:
The progress is a whole number from 0 to 100 and starts at 0. Update it with `set_progress`.

There are two ways to use a progress bar:
* With an interval of 0, every call to `set_progress` speaks and interrupts whatever is being said, even if the value is the same as before. Only call it when there is something worth hearing, for example at every tenth percent.
* With another interval, you must also call `activate_progress_timer` when the work begins, otherwise nothing is announced over time. The announcements are only made while the progress bar is focused, whatever the value of `speak_global`. They stop after 100 percent has been announced.

Only one progress bar on a form can be global. If there is already one, `speak_global` is treated as false.

The percentage is always spoken when the user moves to the control.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Progress bars");
	audio_form f;
	f.create_window("Copying files", false);
	int bar = f.create_progress_bar("&Progress", 0, true);
	int cancel = f.create_button("Cancel", false, true);
	f.focus(cancel);
	timer work; // Pretend that copying takes 10 seconds.
	while (f.get_progress(bar) < 100) {
		wait(5);
		f.monitor();
		if (f.is_pressed(cancel)) return;
		int percent = work.elapsed / 100;
		if (percent > 100) percent = 100;
		if (percent >= f.get_progress(bar) + 10) f.set_progress(bar, percent); // Speak every 10 percent.
	}
	speak("Done", false);
	wait(1500);
}
```

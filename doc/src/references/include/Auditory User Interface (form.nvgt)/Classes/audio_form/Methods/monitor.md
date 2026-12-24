# monitor
Handles the keyboard input for the form and speaks the results.

`int audio_form::monitor();`

## Returns:
int: a value that is used internally to coordinate subforms and can be ignored.

## Remarks:
Call this over and over in a loop, along with a short `wait`, for as long as the user should be able to use the form. Then check the state of the controls.

To take a form off the screen, simply stop calling this method. There is no need to close it, and it remembers its contents if you monitor it again later.

Don't call this on subforms, the outer form does it.

This throws no exception on an inactive form, it only sets `form_error_no_window`.

# reset
Removes all the controls and makes the form inactive.

`void audio_form::reset(bool reset_to_default_keyboard_echo = true);`

## Arguments:
* bool reset_to_default_keyboard_echo = true: should the keyboard echo of this form go back to that of the `audioform_keyboard_echo` global variable? If this is false, new input boxes use the echo that was last set on this form.

## Remarks:
Call `create_window` before using the form again.

The `event_callback` property and the callback for keyboard echo changes are cleared, and an open search or go to dialog is closed. `background_callback` and `speak_control_attributes_separately` are kept.

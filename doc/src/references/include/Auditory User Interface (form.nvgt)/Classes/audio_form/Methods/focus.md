# focus
Moves the keyboard focus to a control and speaks it after anything that is already being said.

`bool audio_form::focus(int control_index);`

## Arguments:
* int control_index: the index of the control to focus.

## Returns:
bool: true if the control was successfully focused, false otherwise. A hidden control can't be focused (`form_error_control_invisible`).

## Remarks:
A new form has no focused control, so call this once after creating the controls. Until then the user must press tab before anything responds.

See also `focus_interrupt`, which silences previous speech, and `focus_silently`, which doesn't speak.

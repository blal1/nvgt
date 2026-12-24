# get_current_focus
Returns the index of the focused control.

`int audio_form::get_current_focus();`

## Returns:
int: the index of the control that has the keyboard focus, or -1 if there is none.

## Remarks:
When the user is inside a subform, the outer form returns the index of the subform control. The subform itself tells you which of its controls is focused. The `current_form` property gives you the right form in both cases.

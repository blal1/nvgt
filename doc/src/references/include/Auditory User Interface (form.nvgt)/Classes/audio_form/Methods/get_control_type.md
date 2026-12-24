# get_control_type
Returns the type of a control.

`int audio_form::get_control_type(int control_index);`

## Arguments:
* int control_index: the index of the control to get the type of.

## Returns:
int: one of the `control_types` constants, or -1 if there is no such control.

## Remarks:
A tab panel is a list, so its type is `ct_list`.

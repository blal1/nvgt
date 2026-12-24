# get_control_attributes
Returns the description of a control that is spoken after its caption.

`string audio_form::get_control_attributes(int control_index);`

## Arguments:
* int control_index: the index of the control to query.

## Returns:
string: the description, for example `"Button"`, `"Check Box Checked"`, `"Edit Multi Line"` or `"Read Only Edit"`, or the custom type if one is set. It's empty for a subform.

## Remarks:
If you want to know the type of a control in your code, `get_control_type` is easier to work with.

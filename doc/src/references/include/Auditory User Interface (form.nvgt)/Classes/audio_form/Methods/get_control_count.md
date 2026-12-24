# get_control_count
Returns the number of controls that have been created on the form.

`int audio_form::get_control_count();`

## Returns:
int: the number of controls created since the form was made or last reset.

## Remarks:
Deleted and hidden controls are included, so this is always one more than the highest index. When looping through the controls, `get_control_type` returns -1 for those that have been deleted.

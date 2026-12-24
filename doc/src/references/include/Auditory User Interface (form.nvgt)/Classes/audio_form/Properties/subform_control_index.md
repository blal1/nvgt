# subform_control_index
If this form is embedded in another one, the index of the subform control on the outer form.

`int audio_form::subform_control_index;`

## Remarks:
It's -1 for a form that was never embedded. The `bool subform` property tells whether the form has been embedded. Both are set by `create_subform` and `set_subform`, you shouldn't change them.

# current_form
The form that contains the focused control: this one, or a subform if the user is inside it.

`audio_form@ get_current_form() property;`

## Remarks:
Together with `get_current_focus`, this identifies the focused control even when there are subforms: `f.current_form.get_current_focus()` is its index on `f.current_form`.

The property is read only.

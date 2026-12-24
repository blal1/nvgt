# set_default_controls
Chooses the primary and cancel buttons of the form.

`bool audio_form::set_default_controls(int primary, int cancel);`

## Arguments:
* int primary: the index of the button that enter should press in lists and input boxes, or -1 for none.
* int cancel: the index of the button that escape should press, or -1 for none.

## Returns:
bool: true if the operation was successful, false otherwise.

## Remarks:
Both roles are always updated. To keep one as it is, pass the result of `get_default_button` or `get_cancel_button`.

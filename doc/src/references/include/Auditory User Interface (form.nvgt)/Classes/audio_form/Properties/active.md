# active
Determines if the form is currently active.

`bool audio_form::active;`

## Remarks:
This is true from the moment `create_window` is called until `reset` is. Consider it as read only: use those two methods to change it.

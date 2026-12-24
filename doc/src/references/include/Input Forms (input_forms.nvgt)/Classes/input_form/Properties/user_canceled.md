# user_canceled
Has the user canceled the form?

`bool input_form::user_canceled;`

## Remarks:
Check this after `run`, or once `monitor` has returned something other than null. It's true if the user pressed the cancel button or escape.

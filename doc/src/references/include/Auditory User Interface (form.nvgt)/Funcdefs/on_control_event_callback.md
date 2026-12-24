# on_control_event_callback
The signature of a function that is called when something happens to a control.

`funcdef int on_control_event_callback(audio_form@ f, int c, control_event_type event, dictionary@ args);`

## Arguments:
* audio_form@ f: the form containing the control.
* int c: the index of the control.
* control_event_type event: what happened.
* dictionary@ args: more information, which depends on the event (see `control_event_type`).

## Returns:
int: 0 to let the control carry on, 1 to cancel the action where this is possible.

## Remarks:
Callbacks are meant for reactions that must happen at once or that change the behavior of a control. For everything else it's simpler to look at the state of the controls after calling `monitor`.

Set the callback with `audio_form::set_event_callback` or the `event_callback` property of the form, where you'll find examples.

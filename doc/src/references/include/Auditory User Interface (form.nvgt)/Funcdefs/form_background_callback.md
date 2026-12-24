# form_background_callback
The signature of a function that is called at the start of every call to `audio_form::monitor`.

`funcdef bool form_background_callback(audio_form@ f);`

## Arguments:
* audio_form@ f: the form that is being monitored.

## Returns:
bool: true to stop the form from doing anything more during this call, false to let it continue. True is only respected while no key is down.

## Remarks:
See the `background_callback` property of `audio_form` for an example.

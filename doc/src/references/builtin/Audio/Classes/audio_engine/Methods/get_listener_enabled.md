# get_listener_enabled
Check whether a listener is enabled.

`bool audio_engine::get_listener_enabled(int index) const;`

## Arguments:
* int index: the number of the listener, starting at 0. An engine has only one listener, so this is always 0.

## Returns:
bool: true if the listener is enabled.

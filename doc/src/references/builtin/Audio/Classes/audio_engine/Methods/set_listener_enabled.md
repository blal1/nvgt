# set_listener_enabled
Enable or disable a listener.

`void audio_engine::set_listener_enabled(int index, bool enabled);`

## Arguments:
* int index: the number of the listener, starting at 0. An engine has only one listener, so this is always 0.
* bool enabled: whether sounds are heard from this listener.

## Remarks:
While the listener is disabled, sounds in 3D space are silent, though they continue to run. Sounds without spatialization aren't affected.

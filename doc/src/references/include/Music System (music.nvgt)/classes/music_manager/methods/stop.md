# stop
Stop the music.

`void music_manager::stop(int fade_ms = 0, bool blocking = false);`

## Arguments:
* int fade_ms = 0: how long the music takes to fade out, in milliseconds.
* bool blocking = false: if true, do not return until the music has faded out. Use this before your game exits.

## Remarks:
Unless blocking is true, you must keep calling `loop()` for the music to be unloaded after the fade.

This does nothing if no music is playing, which includes music that is paused.

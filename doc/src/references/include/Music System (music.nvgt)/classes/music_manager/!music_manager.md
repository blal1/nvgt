# music_manager
Plays one music track at a time and switches between tracks.

`music_manager();`

## Remarks:
Nothing is heard until you call `loop()`, and you must keep calling it for as long as music plays. It starts tracks, loops them and completes fades.

The include also contains a `music_track` class, which represents a single track and has a page of its own. The manager creates these for you. Its `main_track` and `next_track` properties hold the current and the upcoming track, or null.

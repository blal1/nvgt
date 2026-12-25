# playing
Whether the mixer is playing.

`const bool mixer::playing;`

## Remarks:
A mixer is playing as soon as it is created, and stops when `stop()` is called. For a sound, this is whether the sound itself is playing, which becomes false when it reaches its end unless it is looping. For a sound in a stopped mixer this stays true, even though the sound stands still and isn't heard until the mixer is played again.

# playing
Whether music is playing right now.

`const bool music_manager::playing;`

## Remarks:
This is false before the first call to `loop()` after `play()`, while a track waits because of its predelay option, when the music is paused, and after a stinger has finished. While music fades out it remains true until the fade is complete.

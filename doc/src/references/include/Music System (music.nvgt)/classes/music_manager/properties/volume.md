# volume
The volume of all music played by this manager, from -100 (silent) to 0 (original volume). The default is 0.

`float music_manager::volume;`

## Remarks:
This is the volume of the mixer that all tracks play through, so it stays the same when the track changes and is not affected by fades. The v option of a track is applied in addition to it. This makes it a good place to store the music volume that the player has chosen.

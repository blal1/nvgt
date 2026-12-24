# loop
Update the music. Call this on every iteration of your game loop.

`void music_manager::loop(uint64 t = ticks());`

## Arguments:
* uint64 t = ticks(): the current time in milliseconds. There is normally no reason to pass this.

## Remarks:
If this is not called often enough, tracks start late, and the change from an intro to its main track has a gap. If your game has several loops, such as one for the menu and one for the map, call it in each of them.

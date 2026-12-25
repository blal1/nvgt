# stop
Stop playing the mixer.

`bool mixer::stop();`

## Returns:
bool: true if the mixer was stopped, false otherwise.

## Remarks:
Everything in a stopped mixer stands still, including the sounds of mixers inside of it. The sounds keep their positions, fades that are in progress wait as well, and all of it continues from the same place when `play()` is called. This makes a mixer that holds all sounds of the game world an easy way to pause them, while a menu plays its sounds through another one.

The `playing` property of the sounds stays true in the meantime, so don't wait for one of them to end while its mixer is stopped.

Stopping a sound also moves it back to its start, use `sound::pause()` to keep its position.

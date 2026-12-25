# sound_is_active
Determine whether a sound is still in use.

`bool sound_pool::sound_is_active(int slot);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.

## Returns:
bool: true if the sound loops or is playing, false otherwise.

## Remarks:
A looping sound is active until it is destroyed, even when it is paused or too far away to be heard. A sound that does not loop is active only while it is playing, so this returns false once it has finished or been paused, including when it is persistent.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Beacon");
	sound_pool pool;
	pool.max_distance = 20;
	int beacon = pool.play_2d("beacon.ogg", 0, 0, 30, 0, true);
	// The beacon exists but is too far away, so this displays active true, playing false.
	alert("Beacon", "active " + pool.sound_is_active(beacon) + ", playing " + pool.sound_is_playing(beacon));
	pool.update_listener_2d(25, 0);
	alert("Beacon", "active " + pool.sound_is_active(beacon) + ", playing " + pool.sound_is_playing(beacon)); // Now both are true.
}
```

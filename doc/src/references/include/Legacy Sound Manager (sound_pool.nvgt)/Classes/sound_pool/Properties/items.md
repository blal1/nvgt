# items
The sounds of the pool, one object for each slot.

`sound_pool_item[] sound_pool::items;`

## Remarks:
The index is the slot number that the play methods return. The array is longer than the number of sounds and is enlarged when needed. Never change its size.

Use this for what the methods of the pool don't offer, such as finding out which file a slot plays, or seeking with `pool.items[slot].handle.seek(5000);`. Make sure that the slot is in use first, for example with `sound_is_active()`: a slot is given to another sound after its own has finished, unless the sound is persistent.

The pool sets the pitch and the position of the sound again whenever the listener or the sound moves, so don't change these through the handle.

These are the properties of a `sound_pool_item`:
* `sound@ handle`: the sound itself, or null if the slot is free.
* `string filename`: the name of the file.
* `pack_interface@ packfile`: the pack that the file came from, or null.
* `string owner`: the owner, see `set_sound_owner()`.
* `float x`, `float y` and `float z`: the position.
* `float theta`: the rotation, see `set_sound_rotation()`.
* `vector pivit`: the pivot point passed along with the rotation.
* `int left_range`, `int right_range`, `int backward_range`, `int forward_range`, `int lower_range` and `int upper_range`: how far the area of the sound extends in each direction.
* `bool looping`, `bool paused`, `bool persistent` and `bool stationary`: the state of the sound. A stationary sound has no position.
* `bool is_3d`: true for all sounds that the pool plays.
* `bool y_is_elevation` and `bool occlude`: copied from the pool or the arguments when the sound was started.
* `float pan_step`, `float volume_step` and `float behind_pitch_decrease`: the same.
* `float start_pan`, `float start_volume` and `float start_pitch`: the values that the position is added to. Change them with `update_sound_start_values()`.
* `double start_offset`: where the sound begins when it is loaded, in milliseconds.
* `int priority`: not used by the pool.
* `string extra_data`: a text of your own. The pool never reads it, but empties it when the slot is freed.

Changes to the position or the ranges are only heard at the next update, so use the update methods for these instead.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	sound_pool pool;
	int[] slots = {pool.play_2d("river.ogg", 0, 0, 3, 0, true), pool.play_2d("wind.ogg", 0, 0, -10, 5, true)};
	string report;
	for (uint i = 0; i < slots.length(); i++) {
		if (!pool.sound_is_active(slots[i])) continue; // The file could not be played.
		sound_pool_item@ item = pool.items[slots[i]];
		report += item.filename + " plays at " + item.x + ", " + item.y + "\n";
	}
	alert("Sounds", report.empty() ? "Nothing is playing." : report);
	pool.destroy_all();
}
```

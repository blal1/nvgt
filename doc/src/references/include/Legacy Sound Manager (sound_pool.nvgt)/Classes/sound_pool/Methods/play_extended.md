# play_extended
Play a sound with control over every setting. The other play methods all call this one.

`int sound_pool::play_extended(int dimension, string filename, pack_interface@ packfile, float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, double rotation, int left_range, int right_range, int backward_range, int forward_range, int lower_range, int upper_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null, bool start_playing = true, double theta = 0);`

## Arguments:
* int dimension: the number of dimensions, from 1 to 3, or 0 for a stationary sound.
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from, or null to use the `pack_file` property of the pool.
* float listener_x, listener_y, listener_z: the position of the listener.
* float sound_x, sound_y, sound_z: the position of the sound.
* double rotation: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees.
* int left_range, right_range, backward_range, forward_range, lower_range, upper_range: how many units the sound extends in each direction from its position.
* bool looping: whether the sound should repeat until it is destroyed.
* double offset: the position in the sound to start from, in milliseconds.
* float start_pan: the pan of the sound, from -100 (left) to 100 (right). 0 is the center.
* float start_volume: the volume of the sound, from -100 (silent) to 0 (original volume).
* float start_pitch: the pitch of the sound in percent, where 100 is the original pitch.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.
* mixer@ mix = null: the mixer to play the sound through. If this is null, the `mixer` property of the pool is used.
* string[]@ fx = null: ignored, see the remarks.
* bool start_playing = true: if false, the sound is loaded but paused.
* double theta = 0: stored with the sound, but currently has no audible effect.

## Returns:
int: the slot of the sound, -1 if the sound could not be loaded or no slot is free, or -2 if the sound does not loop and is further away than `max_distance`. -2 is only returned for 2 and 3 dimensions.

## Remarks:
The ranges turn the sound from a point into a box. Inside of the box, the sound is heard at full volume without a direction. Outside of it, the sound comes from the nearest edge. Use them for things that cover several tiles, such as a river or a room full of machines.

If a looping sound goes out of range and comes back, it starts again from offset.

A sound that is created with start_playing set to false is started with `resume_sound()`.

The fx argument was a list of effects in the older sound system. It is accepted but has no effect with the current engine.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Press space to start the machine");
	sound_pool pool;
	// 2 dimensions, 4 tiles ahead, covering one tile to each side, a little quieter and lower. It is loaded now but doesn't play yet.
	int machine = pool.play_extended(2, "machine.ogg", null, 0, 0, 0, 0, 4, 0, 0, 1, 1, 0, 0, 0, 0, true, 0, 0, -5, 90, false, null, null, false);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) pool.resume_sound(machine);
	}
}
```

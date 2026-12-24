# play_extended_1d
Play a sound on a line, with a range and starting values.

1. `int sound_pool::play_extended_1d(string filename, pack_interface@ packfile, float listener_x, float sound_x, int left_range, int right_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`
2. `int sound_pool::play_extended_1d(string filename, float listener_x, float sound_x, int left_range, int right_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* float listener_x: the position of the listener.
* float sound_x: the position of the sound.
* int left_range, right_range: how many units the sound extends to the left and right of its position.
* bool looping: whether the sound should repeat until it is destroyed.
* double offset: the position in the sound to start from, in milliseconds.
* float start_pan: the pan of the sound, from -100 (left) to 100 (right). 0 is the center.
* float start_volume: the volume of the sound, from -100 (silent) to 0 (original volume).
* float start_pitch: the pitch of the sound in percent, where 100 is the original pitch.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.
* mixer@ mix = null: the mixer to play the sound through. If this is null, the `mixer` property of the pool is used.
* string[]@ fx = null: ignored, see the remarks.

## Returns:
int: the slot of the sound, or -1 if the sound could not be loaded or no slot is free.

## Remarks:
See `play_extended()` for what a range does. The fx argument was a list of effects in the older sound system. It is accepted but has no effect with the current engine.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("River");
	sound_pool pool;
	pool.max_distance = 30;
	int x = 0;
	// A river that covers tiles 10 to 16, played a little quieter than the original.
	pool.play_extended_1d("river.ogg", x, 10, 0, 6, true, 0, 0, -10, 100);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x -= 1;
		if (key_pressed(KEY_RIGHT)) x += 1;
		pool.update_listener_1d(x);
	}
}
```

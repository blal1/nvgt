# play_extended_2d
Play a sound in 2 dimensions, with a range and starting values.

1. `int sound_pool::play_extended_2d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float sound_x, float sound_y, double rotation, int left_range, int right_range, int backward_range, int forward_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`
2. `int sound_pool::play_extended_2d(string filename, float listener_x, float listener_y, float sound_x, float sound_y, double rotation, int left_range, int right_range, int backward_range, int forward_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`
3. `int sound_pool::play_extended_2d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float sound_x, float sound_y, int left_range, int right_range, int backward_range, int forward_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`
4. `int sound_pool::play_extended_2d(string filename, float listener_x, float listener_y, float sound_x, float sound_y, int left_range, int right_range, int backward_range, int forward_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
* float listener_x, listener_y: the position of the listener.
* float sound_x, sound_y: the position of the sound.
* double rotation: the direction the listener faces, in radians. Use `calculate_theta()` to convert from degrees. Without this argument the listener faces north.
* int left_range, right_range, backward_range, forward_range: how many units the sound extends in each direction from its position.
* bool looping: whether the sound should repeat until it is destroyed.
* double offset: the position in the sound to start from, in milliseconds.
* float start_pan: the pan of the sound, from -100 (left) to 100 (right). 0 is the center.
* float start_volume: the volume of the sound, from -100 (silent) to 0 (original volume).
* float start_pitch: the pitch of the sound in percent, where 100 is the original pitch.
* bool persistent = false: whether the slot stays reserved after the sound has finished, until you call `destroy_sound()`.
* mixer@ mix = null: the mixer to play the sound through. If this is null, the `mixer` property of the pool is used.
* string[]@ fx = null: ignored, see the remarks.

## Returns:
int: the slot of the sound, -1 if the sound could not be loaded or no slot is free, or -2 if the sound does not loop and is further away than `max_distance`.

## Remarks:
See `play_extended()` for what a range does. The fx argument was a list of effects in the older sound system. It is accepted but has no effect with the current engine.

The position does not have to be the center of the area. If your map stores rectangles, pass the lowest coordinates as the position, 0 for the left and backward ranges, and the width and height for the right and forward ranges. As the ranges are counted from the position, a rectangle from tile 5 to tile 15 has a right range of 10.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Lake");
	sound_pool pool;
	pool.max_distance = 40;
	int x = 0, y = 0;
	// The lake covers the tiles 5 to 15 on the x axis and 8 to 12 on the y axis. Its position is the southwestern corner.
	pool.play_extended_2d("waves.ogg", x, y, 5, 8, 0, 0, 10, 0, 4, true, 0, 0, -5, 100);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x--;
		if (key_pressed(KEY_RIGHT)) x++;
		if (key_pressed(KEY_UP)) y++;
		if (key_pressed(KEY_DOWN)) y--;
		pool.update_listener_2d(x, y);
	}
}
```

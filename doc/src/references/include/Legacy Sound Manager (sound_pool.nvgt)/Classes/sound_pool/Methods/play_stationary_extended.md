# play_stationary_extended
Play a sound that has no position, with starting values.

1. `int sound_pool::play_stationary_extended(string filename, pack_interface@ packfile, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`
2. `int sound_pool::play_stationary_extended(string filename, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null);`

## Arguments:
* string filename: the sound to play.
* pack_interface@ packfile: the pack to load the sound from. Leave it out or pass null to use the `pack_file` property of the pool.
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
The fx argument was a list of effects in the older sound system. It is accepted but has no effect with the current engine.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Footsteps");
	sound_pool pool;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		// A slightly different pitch each time makes one recording sound less repetitive.
		if (key_pressed(KEY_SPACE))
			pool.play_stationary_extended("step.ogg", false, 0, 0, -5, random(95, 105));
	}
}
```

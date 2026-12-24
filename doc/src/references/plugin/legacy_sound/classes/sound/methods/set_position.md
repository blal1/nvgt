# set_position
Position a sound in relation to a listener.

`bool sound::set_position(float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, float rotation = 0.0, float pan_step = 1.0, float volume_step = 1.0);`

## Arguments:
* float listener_x, listener_y, listener_z: the position of the listener. X increases to the right, y forward and z upward.
* float sound_x, sound_y, sound_z: the position of the sound.
* float rotation = 0.0: the direction the listener faces, in radians, clockwise from north. Do not pass negative values.
* float pan_step = 1.0: how strongly direction affects the sound.
* float volume_step = 1.0: how quickly the sound becomes quieter with distance. At 1, the volume drops by 0.8 decibels for each whole unit of distance.

## Returns:
bool: always true.

## Remarks:
Call this again each time the listener or the sound moves. The `sound_pool` class in legacy_sound_pool.nvgt does this for you.

Without HRTF, the sound is panned by 0.8 for each unit that it is to the side, multiplied by pan_step. With HRTF, pan_step determines how quickly a sound that moves away from the listener gets its full direction.

A mixer has a method with the same name, for which all arguments are required.

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	show_window("Legacy positioning");
	sound s;
	if (!s.load("beacon.ogg")) return;
	float x = 0;
	s.set_position(x, 0, 0, 10, 5, 0);
	s.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) x -= 1;
		if (key_pressed(KEY_RIGHT)) x += 1;
		s.set_position(x, 0, 0, 10, 5, 0);
	}
}
```

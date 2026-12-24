# mixer
The mixer class of the legacy_sound plugin. It controls all sounds and other mixers that play through it.

`mixer();`

## Remarks:
Connect a sound or another mixer with its `set_mixer()` method. To send all new sounds to a mixer, assign it to the global `sound_default_mixer`.

The class has these members, which work like those of the legacy `sound` class:
* `float volume;`, `float pan;` and `float pitch;`
* `bool slide_volume(float volume, uint time);`, `bool slide_pan(float pan, uint time);` and `bool slide_pitch(float pitch, uint time);`
* `const bool sliding;`, `const bool volume_sliding;`, `const bool pan_sliding;` and `const bool pitch_sliding;`
* `bool set_fx(const string&in fx, int index = -1);`
* `bool set_position(float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, float rotation, float pan_step, float volume_step);`
* `bool set_mixer(mixer@ mixer = null);`
* `void set_hrtf(bool enable = true);`

## Example:
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound

void main() {
	show_window("Legacy mixer");
	mixer music;
	music.volume = -40;
	sound s;
	s.set_mixer(music);
	if (!s.load("music.ogg")) return;
	s.play_looped();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP) and music.volume < 0) music.volume += 5;
		if (key_pressed(KEY_DOWN) and music.volume > -100) music.volume -= 5;
	}
}
```

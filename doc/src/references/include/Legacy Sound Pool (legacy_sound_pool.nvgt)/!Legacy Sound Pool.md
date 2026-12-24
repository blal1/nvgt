# Legacy Sound Pool
This include is the version of the `sound_pool` class for the legacy_sound plugin, which provides the BASS based sound system that NVGT used before version 0.90.0. Use it only to keep an older project running. Everything else should use sound_pool.nvgt.

The plugin is required, along with the namespace line that is shown in the example, because the include uses its `pack` class and its version of the `sound` class. Do not include sound_pool.nvgt in the same project, as both define the same class names.

The class has the same methods and properties as the one in sound_pool.nvgt, so see the documentation of that include. This includes the limits of `pause_sound()` and `resume_sound()` for sounds that do not loop. These are the differences:
* Packs are of type `pack@` instead of `pack_interface@`.
* `pan_step` and `volume_step` are passed to the `set_position()` method of the legacy sound. At a volume step of 1, a sound loses 0.8 decibels for each unit of distance.
* The start_volume argument is a percentage from -100 to 0 instead of a number of decibels.
* The fx arguments of the extended play methods work. They take effects in the format of `set_fx()`.
* The amp argument of `set_sounds_amp()` is a level where 1 is unchanged and each 0.01 less is one decibel quieter.
* `set_sound_rotation()` and `set_sounds_rotation()` do have an effect. The rotation of the sound is subtracted from that of the listener. The pivit argument is still ignored.

It also has two methods for sounds whose data arrives in parts, such as voice chat. Pass an empty filename to a play method to get a slot for such a sound.
* `bool sound_push_memory(int slot, string mem, bool stream_end = false, int pcm_rate = 0, int pcm_chans = 0);`: add data to the sound, see `push_memory()` in the legacy `sound` class.
* `double sound_last_memory_push_time(int slot);`: how many milliseconds ago data was last added.

## Example
```NVGT
#pragma namespace sound new_audio
#pragma plugin legacy_sound
#include "legacy_sound_pool.nvgt"

void main() {
	show_window("Legacy Sound Pool Demo");
	sound_pool pool;
	pool.max_distance = 40;
	int x = 0, y = 0;
	pool.play_2d("ambient.ogg", x, y, 10, 10, true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_UP)) y += 1;
		if (key_pressed(KEY_DOWN)) y -= 1;
		if (key_pressed(KEY_LEFT)) x -= 1;
		if (key_pressed(KEY_RIGHT)) x += 1;
		pool.update_listener_2d(x, y);
	}
	pool.destroy_all();
}
```

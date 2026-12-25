# set_sound_default_3d_attenuator
Set the attenuator that sounds and mixers use when they are first positioned in 3d.

`void set_sound_default_3d_attenuator(int attenuator_id);`

## Arguments:
* int attenuator_id: the attenuator to use, a value of the audio_attenuator enum or one provided by a plugin.

## Remarks:
An attenuator decides how a positioned sound gets quieter with distance. The built in ones are `audio_attenuator_basic`, which is the default, and `audio_attenuator_hrtf`, which follows the same distance curve and also dulls distant sounds as air does. Plugins such as nvgt_phonon can provide more.

A sound or mixer takes the default the first time `set_position_3d()` is called on it and keeps it from then on, so set this before positioning anything, such as at the start of the game. Use `mixer::set_3d_attenuator()` to change one that is already positioned.

The current default can be read from the `sound_default_3d_attenuator` property. To switch the panner and the attenuator together, use `set_sound_global_hrtf()` or `sound_set_spatialization()`.

## Example:
```NVGT
void main() {
	set_sound_default_3d_attenuator(audio_attenuator_hrtf); // Distant sounds are dulled, but still panned simply.
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	for (int distance = 1; distance <= 31; distance += 10) {
		s.set_position_3d(0, distance, 0);
		s.play_wait();
	}
}
```

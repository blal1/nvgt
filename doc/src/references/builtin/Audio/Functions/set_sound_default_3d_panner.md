# set_sound_default_3d_panner
Set the panner that sounds and mixers use when they are first positioned in 3d.

`void set_sound_default_3d_panner(int panner_id);`

## Arguments:
* int panner_id: the panner to use, a value of the audio_panner enum or one provided by a plugin.

## Remarks:
A panner decides how a positioned sound is placed between the speakers. The built in ones are `audio_panner_basic`, which is the default and only changes the volume of the left and right channels, and `audio_panner_hrtf`, which makes sounds seem to come from a direction around the listener and works best with headphones. Plugins such as nvgt_phonon can provide more.

A sound or mixer takes the default the first time `set_position_3d()` is called on it and keeps it from then on, so set this before positioning anything, such as at the start of the game. Use `mixer::set_3d_panner()` to change one that is already positioned.

The current default can be read from the `sound_default_3d_panner` property. To switch the panner and the attenuator together, use `set_sound_global_hrtf()` or `sound_set_spatialization()`.

## Example:
```NVGT
void main() {
	set_sound_default_3d_panner(audio_panner_hrtf); // Before anything is positioned.
	mixer m;
	m.set_position_3d(3, 0, 0);
	alert("Panner", m.get_3d_panner() == audio_panner_hrtf ? "The mixer uses the HRTF panner." : "The mixer uses another panner.");
}
```

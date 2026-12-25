# set_sound_3d_panner_enabled
Enable or disable a panner, which decides whether mixers may use it.

`void set_sound_3d_panner_enabled(int panner_id, bool enabled);`

## Arguments:
* int panner_id: the panner, a value of the audio_panner enum or one provided by a plugin.
* bool enabled: whether mixers may use it.

## Remarks:
Mixers that are using a panner when it is disabled switch to the first panner that is still enabled, and switch back if it is enabled again. This can be used to stop all sounds using an expensive panner, such as an HRTF, at once. The built in panners are enabled to begin with.

## Example:
```NVGT
// H switches the HRTF of the whole game off and on without touching any sound.
void main() {
	show_window("Press H to switch, escape to quit");
	set_sound_global_hrtf(true);
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	s.set_position_3d(-5, 5, 0);
	s.play_looped();
	bool enabled = true;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_H)) {
			enabled = !enabled;
			set_sound_3d_panner_enabled(audio_panner_hrtf, enabled);
		}
	}
}
```

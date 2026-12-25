# set_sound_global_hrtf
Enable or disable HRTF processing for sound positioning.

`bool set_sound_global_hrtf(bool enabled);`

## Arguments:
* bool enabled: true to position sounds with HRTF, false to use basic panning.

## Returns:
bool: true if the setting was applied (or was already in effect), false if HRTF could not be enabled.

## Remarks:
HRTF (Head Related Transfer Function) processing makes positioned sounds seem to come from a direction around the listener, including in front, behind, above and below. It works best with headphones. When disabled, sounds are positioned with simple left and right panning and distance attenuation.

Only sounds and mixers that are positioned for the first time afterwards are affected. One that has already been positioned keeps the panner and attenuator it was given, even when it moves, so call this at the start of the game or set `mixer::hrtf` on the sounds that already exist.

Enabling HRTF sets `sound_default_3d_panner` to `audio_panner_hrtf` and `sound_default_3d_attenuator` to `audio_attenuator_hrtf`, and disabling it sets them to the basic ones. The HRTF is NVGT's own, derived from the Synthizer library.

If you'd rather use Steam Audio's HRTF, load the nvgt_phonon plugin and call `sound_set_spatialization(audio_panner_phonon_hrtf, audio_attenuator_phonon)`.

The global property `sound_global_hrtf` can be read to check the current state.

## Example:
```NVGT
void main() {
	set_sound_global_hrtf(true); // Before anything is positioned.
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	s.set_position_3d(0, 5, 0); // In front of the listener.
	s.play_wait();
	s.set_position_3d(0, -5, 0); // Behind, which basic panning can't tell from the front.
	s.play_wait();
}
```

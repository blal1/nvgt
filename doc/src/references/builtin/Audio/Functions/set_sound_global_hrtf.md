# set_sound_global_hrtf
Enable or disable HRTF processing for sound positioning.

`bool set_sound_global_hrtf(bool enabled);`

## Arguments:
* bool enabled: true to position sounds with HRTF, false to use basic panning.

## Returns:
bool: true if the setting was applied (or was already in effect), false if HRTF could not be enabled.

## Remarks:
HRTF (Head Related Transfer Function) processing makes positioned sounds seem to come from a direction around the listener, including in front, behind, above and below. It works best with headphones. When disabled, sounds are positioned with simple left and right panning and distance attenuation.

Enabling HRTF sets `sound_default_3d_panner` to `AUDIO_PANNER_HRTF` and `sound_default_3d_attenuator` to `AUDIO_ATTENUATOR_HRTF`. The HRTF is NVGT's own, derived from the Synthizer library.

If you'd rather use Steam Audio's HRTF, load the nvgt_phonon plugin and set `sound_default_3d_panner` and `sound_default_3d_attenuator` to its values directly.

The global property `sound_global_hrtf` can be read to check the current state.

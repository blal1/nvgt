# set_sound_default_3d_panner
Set the default 3D panner used for newly created sounds.

`void set_sound_default_3d_panner(int panner_id);`

## Arguments:
* int panner_id: the panner to use, a value from the audio_panner enum or one provided by a plugin.

## Remarks:
This sets the default panner for 3D positioned sounds. When a new sound or mixer is created, it uses this panner unless you specify a different one.

Panners control how sounds are positioned in the stereo or surround field. The built-in panners are:
* `AUDIO_PANNER_NONE` - no panning
* `AUDIO_PANNER_PAN` - simple stereo panning
* `AUDIO_PANNER_STEREO_BALANCE` - stereo balance adjustment
* `AUDIO_PANNER_HRTF` - HRTF-based binaural panning

Plugins such as nvgt_phonon may provide additional panners. Use `get_sound_default_3d_panner()` to read the current setting, and see also `set_sound_default_3d_attenuator()` and `set_sound_global_hrtf()`.

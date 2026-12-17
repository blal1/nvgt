# set_sound_default_3d_attenuator
Set the default 3D attenuator used for newly created sounds.

`void set_sound_default_3d_attenuator(int attenuator_id);`

## Arguments:
* int attenuator_id: the attenuator to use, a value from the audio_attenuator enum or one provided by a plugin.

## Remarks:
This sets the default distance attenuator for 3D positioned sounds. When a new sound or mixer is created, it uses this attenuator unless you specify a different one.

Attenuators control how sounds get quieter with distance. The built-in attenuators are:
* `AUDIO_ATTENUATOR_NONE` - no distance attenuation
* `AUDIO_ATTENUATOR_INVERSE` - inverse distance attenuation
* `AUDIO_ATTENUATOR_LINEAR` - linear distance attenuation
* `AUDIO_ATTENUATOR_EXPONENTIAL` - exponential distance attenuation
* `AUDIO_ATTENUATOR_HRTF` - HRTF-based distance attenuation

Plugins such as nvgt_phonon may provide additional attenuators. Use `get_sound_default_3d_attenuator()` to read the current setting, and see also `set_sound_default_3d_panner()` and `set_sound_global_hrtf()`.

# Global sound properties
The global properties that the legacy_sound plugin registers for sound output and input.

* `bool SOUND_AVAILABLE;`: whether the sound system could be initialized. This is read only.
* `float sound_master_volume;`: the volume of all sounds, from -100 (silent) to 0 (full volume). Like the volume of a sound, this is a percentage.
* `pack@ sound_default_pack;`: the pack that sounds are loaded from if none is given.
* `mixer@ sound_default_mixer;`: the mixer that sounds play through if none was set, or null for the main output.
* `bool sound_global_hrtf;`: whether HRTF is used. When this is false, no sound uses it, whatever its own setting.
* `uint sound_output_device;` and `uint sound_input_device;`: the number of the current device.
* `uint sound_output_device_count;` and `uint sound_input_device_count;`: the number of devices. These are read only.
* `string[]@ sound_output_devices;` and `string[]@ sound_input_devices;`: the names of the devices. These are read only.

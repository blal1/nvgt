# sound_environment
Simulates walls and rooms, so that sounds are muffled by obstacles and have reverb. This is the older version of the class of the same name in the nvgt_phonon plugin, which you should use in new projects.

`sound_environment();`

## Methods
* `bool add_material(const string&in name, float absorption_low, float absorption_mid, float absorption_high, float scattering, float transmission_low, float transmission_mid, float transmission_high, bool replace_if_existing = false);`: define what a surface is made of. The values go from 0 to 1. This returns false if the material exists and is not replaced.
* `bool add_box(const string&in material, float min_x, float max_x, float min_y, float max_y, float min_z, float max_z);`: add a box made of a material. This returns false if there is no such material.
* `sound@ new_sound();` and `mixer@ new_mixer();`: create a sound or mixer that belongs to the environment. Position it with `set_position()`.
* `void set_listener(float x, float y, float z, float rotation);`: move the listener. The rotation is in radians.
* `void update();`: calculate what is between the listener and the sounds. Call this in your game loop.

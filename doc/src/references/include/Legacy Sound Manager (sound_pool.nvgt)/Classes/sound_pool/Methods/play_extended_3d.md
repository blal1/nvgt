# play_extended_3d
Play a sound in 3 dimensions, with a range and starting values.

1. `int sound_pool::play_extended_3d(string filename, pack_interface@ packfile, float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, double rotation, int left_range, int right_range, int backward_range, int forward_range, int lower_range, int upper_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null, bool start_playing = true, double theta = 0);`
2. `int sound_pool::play_extended_3d(string filename, float listener_x, float listener_y, float listener_z, float sound_x, float sound_y, float sound_z, double rotation, int left_range, int right_range, int backward_range, int forward_range, int lower_range, int upper_range, bool looping, double offset, float start_pan, float start_volume, float start_pitch, bool persistent = false, mixer@ mix = null, string[]@ fx = null, bool start_playing = true, double theta = 0);`

## Arguments:
The arguments are those of `play_extended()` without the dimension.

## Returns:
int: the slot of the sound, -1 if the sound could not be loaded or no slot is free, or -2 if the sound does not loop and is further away than `max_distance`.

## Remarks:
See `play_extended()`.

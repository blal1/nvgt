# update_sound_start_values
Change the pan, volume and pitch of a sound.

`bool sound_pool::update_sound_start_values(int slot, float start_pan, float start_volume, float start_pitch);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* float start_pan: the new pan, from -100 (left) to 100 (right).
* float start_volume: the new volume, from -100 (silent) to 0 (original volume).
* float start_pitch: the new pitch in percent, where 100 is the original pitch.

## Returns:
bool: true if the values were changed, false if the slot is not in use.

## Remarks:
Despite its name, this method also affects a sound that is already playing. The effects of distance and direction are applied on top of these values.

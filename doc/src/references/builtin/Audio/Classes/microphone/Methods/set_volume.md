# set_volume
Set the recording volume.

`void microphone::set_volume(float volume);`

## Arguments:
* float volume: the volume in decibels, where 0 is unchanged and lower values are quieter. Values above 0 are not accepted, so this can't amplify a quiet microphone.

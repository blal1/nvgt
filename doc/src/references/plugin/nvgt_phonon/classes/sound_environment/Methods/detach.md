# detach
Remove a sound or mixer from this environment.

1. `void sound_environment::detach(mixer@ sound_or_mixer);`
2. `void sound_environment::detach(sound@ snd);`

## Arguments:
* mixer@ sound_or_mixer: the mixer to detach (1).
* sound@ snd: the sound to detach (2).

## Remarks:
Nothing happens if the object is not attached to this environment.

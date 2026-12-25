# output_mixer
The mixer that the environment's reflections and pathed sound are sent to.

`mixer@ output_mixer;`

## Remarks:
Sounds and mixers attached to the environment keep playing into their own mixers, only the reverberation the environment adds is routed here. Set it to a mixer of your own to apply effects or volume to all of an environment's reflections together.

## Example:
```NVGT
#pragma plugin nvgt_phonon

void main() {
	sound_environment env;
	mixer reverb;
	@env.output_mixer = reverb;
	reverb.volume = -6; // All reflections are quieter now, while the sounds themselves keep their volume.
}
```

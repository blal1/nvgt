# occlusion_type
How occlusion of this sound is determined.

`sound_environment_occlusion_type occlusion_type;`

## Remarks:
The default is `SOUND_ENVIRONMENT_OCCLUSION_RAYCAST`. See the `sound_environment_occlusion_type` enum for the difference.

## Example:
```NVGT
#pragma plugin nvgt_phonon

void main() {
	sound_environment env;
	mixer@ truck = env.new_mixer();
	sound_environment_source@ source = env.get_source(truck);
	source.occlusion_type = SOUND_ENVIRONMENT_OCCLUSION_VOLUMETRIC;
	source.occlusion_radius = 2; // A large object, which appears gradually from behind a corner.
}
```

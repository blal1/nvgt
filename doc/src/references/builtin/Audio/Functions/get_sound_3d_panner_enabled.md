# get_sound_3d_panner_enabled
Check whether a panner is enabled.

`bool get_sound_3d_panner_enabled(int panner_id);`

## Arguments:
* int panner_id: the panner to check.

## Returns:
bool: true if the panner exists and is enabled.

## Example:
```NVGT
void main() {
	set_sound_3d_panner_enabled(audio_panner_hrtf, false);
	if (!get_sound_3d_panner_enabled(audio_panner_hrtf)) alert("HRTF panner", "Sounds now use simple panning, whatever they were set to.");
	set_sound_3d_panner_enabled(audio_panner_hrtf, true);
}
```

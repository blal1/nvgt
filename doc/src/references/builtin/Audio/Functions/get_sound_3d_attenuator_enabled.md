# get_sound_3d_attenuator_enabled
Check whether an attenuator is enabled.

`bool get_sound_3d_attenuator_enabled(int attenuator_id);`

## Arguments:
* int attenuator_id: the attenuator to check.

## Returns:
bool: true if the attenuator exists and is enabled.

## Example:
```NVGT
void main() {
	string state = get_sound_3d_attenuator_enabled(audio_attenuator_hrtf) ? "enabled" : "disabled";
	alert("HRTF attenuator", "The HRTF attenuator is " + state); // Enabled unless a script has disabled it.
}
```

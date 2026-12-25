# set_voice
Select a voice.

`bool tts_voice::set_voice(int index);`

## Arguments:
* int index: the index of the voice, from 0 to one less than `voice_count`.

## Returns:
bool: true if the voice was selected, false if the index is invalid or the voice can't be used, for example because it was uninstalled since the list of voices was last refreshed. The previous voice stays selected in that case.

## Remarks:
The current rate, pitch and volume are applied to the new voice, without their fractions.

If you save the choice of the player, save the name of the voice and look up its index when the game starts. The index of a voice can change when voices are installed or removed.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	tts_voice v;
	for (int i = 0; i < v.voice_count; i++) {
		v.set_voice(i);
		v.speak_wait("This is " + v.get_voice_name(i));
	}
}
```

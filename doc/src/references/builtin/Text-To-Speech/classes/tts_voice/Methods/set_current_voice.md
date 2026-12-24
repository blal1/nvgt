# set_current_voice
Set the currently active voice by index.

`bool tts_voice::set_current_voice(int index);`

## Arguments:
* int index: the index of the voice to select (0-based).

## Returns:
bool: true if the voice was successfully set, false if the index was invalid or the voice can't be used.

## Remarks:
This method is an alias for `set_voice()` provided for compatibility with legacy BGT code. When switching voices, the current rate, pitch, and volume settings are applied to the new voice, without their fractions.

## Example:
```nvgt
void main() {
	tts_voice v;
	if (v.voice_count > 1) {
		v.set_current_voice(1);
		v.speak("I am now using a different voice.");
		while (v.speaking) wait(5);
	}
}
```

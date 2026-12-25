# refresh
Refreshes the list of TTS voices installed on the system this object knows about.

`bool tts_voice::refresh();`

## Returns:
bool: true if at least one voice is available after the refresh, false otherwise.

## Remarks:
A tts_voice object builds its list of voices when it is created, and that list, including the index of each voice, stays the same until this method is called. Voices installed or removed while your program is running will not appear or disappear until then. After a refresh, the current voice is selected again by name if it is still installed. If it has been uninstalled, the voice the system speech engine is currently using is selected instead, or failing that, the first available voice. Other voice indices may also have changed, so look voices up again with list_voices or get_voice_name rather than reusing indices from before the refresh, and check the voice property if your program needs to know whether its chosen voice survived.

On Linux, it can take a good part of a second to list the voices of Speech Dispatcher, so this happens only for the first tts_voice object. Later ones begin with the same list, or with that of the last refresh.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Press F5 after installing a voice");
	tts_voice v;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_F5)) continue;
		int previous = v.voice_count;
		v.refresh();
		v.speak_interrupt((v.voice_count - previous) + " new voices");
	}
}
```

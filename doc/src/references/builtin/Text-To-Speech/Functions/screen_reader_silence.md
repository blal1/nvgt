# screen_reader_silence
Stop any speech currently being spoken by the screen reader.

`bool screen_reader_silence();`

## Returns:
bool: true if the speech was successfully stopped, false on failure.

## Remarks:
This function silences any speech currently being spoken through the screen reader. It is useful when you need to interrupt ongoing speech, such as when the user performs an action that makes the previous speech irrelevant.

This requires that a screen reader is available; check `SCREEN_READER_AVAILABLE` before calling.

## Example:
```NVGT
void main() {
	if (!SCREEN_READER_AVAILABLE) {
		alert("Error", "No screen reader available.");
		return;
	}
	screen_reader_speak("This is a long message that will be interrupted.", false);
	wait(500);
	screen_reader_silence();
	screen_reader_speak("Interrupted!", false);
}
```

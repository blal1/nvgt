# speak_wait
Speak text and wait until speech completes before returning.

`bool tts_voice::speak_wait(const string&in text, bool interrupt = false);`

## Arguments:
* const string&in text: the text to be spoken.
* bool interrupt = false: whether to interrupt any currently playing speech before speaking.

## Returns:
bool: true if speech was successful, false otherwise.

## Remarks:
This method is a blocking version of `speak()`. It will not return until the speech has finished playing, and your game loop does not run in the meantime, so use it for scenes in which nothing else happens. If interrupt is false (the default), the method will wait for any queued speech to finish before playing, then wait for this speech to finish. If interrupt is true, it will stop current speech immediately.

On Linux, this depends on the events that Speech Dispatcher sends, see `tts_voice`. The method also returns if the text is canceled, or if the connection to Speech Dispatcher is lost.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```nvgt
void main() {
	tts_voice v;
	v.speak_wait("First message.");
	// This line executes only after "First message" finishes
	v.speak_wait("Second message.");
	alert("Done", "All speech has completed.");
}
```

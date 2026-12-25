# speak_interrupt_wait
Interrupt any current speech and speak new text, waiting until speech completes.

`bool tts_voice::speak_interrupt_wait(const string&in text);`

## Arguments:
* const string&in text: the text to be spoken.

## Returns:
bool: true if speech was successful, false otherwise.

## Remarks:
This method combines the interrupt behavior of `speak_interrupt()` with the blocking behavior of `speak_wait()`. It will stop any currently playing speech, begin speaking the new text, and block until the new speech completes. This is useful when you need to deliver an urgent message that cannot wait for previous speech to finish.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```nvgt
void main() {
	tts_voice v;
	v.speak("This is a long sentence that will be interrupted...");
	wait(500);
	v.speak_interrupt_wait("Urgent message!");
	// At this point, the urgent message has finished speaking
	v.speak_wait("And now we continue.");
}
```

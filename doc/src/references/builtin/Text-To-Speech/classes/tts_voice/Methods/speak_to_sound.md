# speak_to_sound
Get spoken text as a sound object, instead of playing it.

`sound@ tts_voice::speak_to_sound(const string&in text);`

## Arguments:
* const string&in text: the text to synthesize.

## Returns:
sound@: a sound that contains the speech and is not playing yet, or null on failure.

## Remarks:
Use this to give speech a position in the game world, or to change it in any other way that a sound supports. The text is synthesized before the method returns, so prepare long texts in advance if a pause would be noticeable.

Silence at the beginning and end is removed. This fails if the engine cannot provide its audio, which is the case for the speechd engine on Linux.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	show_window("Speaking robot");
	tts_voice v;
	sound@ robot = v.speak_to_sound("I am walking from your left to your right.");
	if (@robot == null) {
		alert("Error", "The text could not be synthesized.");
		return;
	}
	float x = -5;
	robot.set_position_3d(x, 2, 0);
	robot.play();
	while (robot.playing) {
		wait(20);
		x += 0.08;
		robot.set_position_3d(x, 2, 0);
	}
}
```

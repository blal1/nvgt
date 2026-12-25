# pause
Stop playing the sound, keeping its position so that `play()` continues from where it was.

`bool sound::pause();`

## Returns:
bool: true if the sound was paused, false if nothing is loaded or it is being streamed with `stream_pcm()`.

## Remarks:
`stop()` instead moves the sound back to its start. To continue a sound that was looping, call `play_looped()` or `play(false)`, as `play()` turns looping off.

Pausing a sound that isn't playing also returns true and sets `paused`.

## Example:
```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/tada.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	s.play();
	wait(500);
	s.pause();
	alert("Paused", "At " + s.position + " of " + s.length + " milliseconds. Press OK to continue.");
	s.play();
	while (s.playing) wait(5);
}
```

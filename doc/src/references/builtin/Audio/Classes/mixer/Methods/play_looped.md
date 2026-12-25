# play_looped
Start playing the mixer, repeating from the start every time it reaches its end.

`bool mixer::play_looped();`

## Returns:
bool: true if the mixer started playing, false otherwise.

## Remarks:
Looping only matters to a sound, as a mixer has no end. A sound that is being fed audio with `sound::stream_pcm()` can't be looped, and this returns false.

## Example:
```NVGT
void main() {
	sound ambience;
	if (!ambience.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	ambience.play_looped();
	wait(5000);
	ambience.play(false); // Already playing, and false leaves it looping.
	wait(2000);
	ambience.looping = false; // Now it plays to its end and stops by itself.
	while (ambience.playing) wait(5);
}
```

# play_wait
Play the sound and wait for it to finish before returning.

`bool sound::play_wait();`

## Returns:
bool: true if the sound played to its end, false if it couldn't be played.

## Remarks:
Your script stops at this call until the sound ends, though the window stays responsive. The game loop doesn't run in the meantime, so the player can't move, skip the sound or do anything else. This suits logos, simple programs and examples. To let the player skip, call `play()` and check `playing` and the keyboard in a loop of your own.

Looping is turned off first, so this always returns when the sound ends. A sound being streamed with `stream_pcm()` can't be waited for, and one opened with `stream_url()` may never end.

## Example:
```NVGT
void main() {
	show_window("Logo");
	sound logo;
	if (!logo.load("C:/Windows/media/tada.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	logo.play_wait(); // Nothing else happens until it ends.
	// The same, but the player can skip it with enter.
	logo.play();
	while (logo.playing && !key_pressed(KEY_RETURN)) wait(5);
	logo.stop();
}
```

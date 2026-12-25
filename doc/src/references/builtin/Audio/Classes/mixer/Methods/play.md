# play
Start playing the mixer, or start it again after `stop()`.

`bool mixer::play(bool reset_loop_state = true);`

## Arguments:
* bool reset_loop_state = true: if true, turn off looping, so that a sound that was playing looped plays to its end once. Pass false to keep it looping.

## Returns:
bool: true if the mixer started playing, false otherwise.

## Remarks:
A mixer is already playing when it is created, so this is only needed after it has been stopped. A sound plays from its current position, so it continues where it was paused, or from the start if it was stopped or played to its end.

Calling this on a sound that is already playing does not restart it. To play a sound again from the start each time something happens, such as a gunshot, call `stop()` or `seek(0)` first.

This returns straight away while the sound plays. Use `sound::play_wait()` to wait for it, or check `playing` in your game loop.

## Example:
```NVGT
void main() {
	show_window("Press space to fire, escape to quit");
	sound shot;
	if (!shot.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			shot.stop(); // Without this, pressing space during the sound would do nothing.
			shot.play();
		}
	}
}
```

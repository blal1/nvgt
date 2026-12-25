# pause_fade
Fade the sound out and then pause it.

`bool sound::pause_fade(const uint64 length);`

## Arguments:
* const uint64 length: how long the fade takes, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.

## Returns:
bool: true if the fade was started.

## Remarks:
Pausing with a short fade, such as 50 milliseconds, avoids the click that cutting a sound off suddenly can make. Playing the sound again continues from where it was paused, at full volume unless you set another fade in the meantime. For example, call `set_fade(-100, 0, 500)` just before playing to fade back in.

## Example:
```NVGT
void main() {
	sound music;
	if (!music.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	music.play_looped();
	wait(2000);
	music.pause_fade(500);
	while (music.playing) wait(5); // It keeps playing until the fade is done.
	wait(1000);
	music.play_looped();
	wait(2000);
}
```

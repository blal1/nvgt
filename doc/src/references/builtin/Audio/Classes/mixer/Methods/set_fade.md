# set_fade
Fade the volume of the mixer from one level to another over time.

`void mixer::set_fade(float start_volume, float end_volume, uint64 length);`

## Arguments:
* float start_volume: the volume to start the fade from. Pass FLOAT_MAX to start from the current volume of the fade.
* float end_volume: the volume to end at.
* uint64 length: how long the fade takes, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.

## Remarks:
The fade is applied on top of `volume`, so it doesn't change that property, and its current level can be read with `current_fade_volume`. The volume stays at `end_volume` after the fade ends. In the default engine the volumes are in decibels, so 0 is full volume and -100 is silence, and in an engine you create without AUDIO_ENGINE_PERCENTAGE_ATTRIBUTES they are linear gains from 0 to 1. This differs from `sound::set_timed_fade()`, which schedules a fade for later and always takes linear gains.

This returns straight away and the fade happens in the background. The sound keeps playing, silently, after it has faded out, so stop it yourself or use `sound::pause_fade()`.

Fading a mixer to silence is a smooth way to quiet a whole group of sounds, such as when leaving an area.

## Example:
```NVGT
void main() {
	sound music;
	if (!music.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	music.play_looped();
	music.set_fade(-100, 0, 2000); // Fade in from silence over two seconds.
	wait(4000);
	music.set_fade(FLOAT_MAX, -100, 2000); // Fade out from whatever the volume is now.
	wait(2000);
	music.stop();
}
```

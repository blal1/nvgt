# set_timed_fade
Schedule a fade of the sound's volume to start at a time on the engine's clock.

`void sound::set_timed_fade(float start_volume, float end_volume, uint64 length, uint64 absolute_time);`

## Arguments:
* float start_volume: the volume to start the fade from, as a linear gain where 1 is full volume, or FLOAT_MAX or a negative number to start from the current volume.
* float end_volume: the volume to end at, as a linear gain.
* uint64 length: how long the fade takes, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.
* uint64 absolute_time: when the fade starts on the engine's clock, see `audio_engine::time_in_milliseconds`, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.

## Remarks:
Unlike `set_fade()`, the volumes here are always linear gains, even in the default engine, whose `volume` is in decibels. Passing decibels here makes the sound far too loud. This lets fades be lined up precisely with music or with other scheduled sounds.

## Example:
```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) return;
	s.play_looped();
	s.set_timed_fade(1, 0, 1000, sound_default_engine.time_in_milliseconds + 2000); // In two seconds, fade out for one second.
	wait(4000);
}
```

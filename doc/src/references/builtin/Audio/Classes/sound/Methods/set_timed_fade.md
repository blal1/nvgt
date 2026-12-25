# set_timed_fade
Schedule a fade of the sound's volume to start at a time on the engine's clock.

`void sound::set_timed_fade(float start_volume, float end_volume, uint64 length, uint64 absolute_time);`

## Arguments:
* float start_volume: the volume to start the fade from, as a linear gain where 1 is full volume, or FLOAT_MAX or a negative number to start from the current volume.
* float end_volume: the volume to end at, as a linear gain.
* uint64 length: how long the fade takes, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.
* uint64 absolute_time: when the fade starts on the engine's clock, see `audio_engine::time_in_milliseconds`, in milliseconds unless the engine was created with AUDIO_ENGINE_DURATIONS_IN_FRAMES, in which case it is in PCM frames.

## Remarks:
This lets fades be lined up precisely with music or with other scheduled sounds.

It differs from `set_fade()` in two ways. That one starts at once, and its volumes are in the units of the engine, which are decibels in the default engine. Here the volumes are always linear gains, whatever the engine: 0 is silence, 0.5 is half the amplitude and 1 is full volume. Don't pass decibels. A negative start volume means the current one, a negative end volume makes the sound louder again after it has reached silence, and a positive number of decibels multiplies the volume by that number.

To convert decibels to a linear gain use `pow(10, db / 20)`, so -6 decibels is about 0.5 and -20 decibels is 0.1.

A sound only has one fade at a time. Setting this one replaces any other, and until it starts the sound is heard without a fade, so at full volume if an earlier fade had lowered it.

## Example:
```NVGT
float db_to_gain(float db) {
	return pow(10, db / 20);
}
void main() {
	sound s;
	if (!s.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	s.play_looped();
	s.set_timed_fade(db_to_gain(0), db_to_gain(-20), 1000, sound_default_engine.time_in_milliseconds + 2000); // In two seconds, take one second to fade down by 20 decibels.
	wait(4000);
	s.set_fade(-20, 0, 1000); // Fade back up right away. This method takes decibels in the default engine.
	wait(2000);
}
```

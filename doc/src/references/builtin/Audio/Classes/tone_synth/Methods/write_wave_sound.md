# write_wave_sound
Get the generated audio as a sound object ready for playback.

`sound@ tone_synth::write_wave_sound();`

## Returns:
sound@: a sound object containing the generated audio, or null if there is nothing to write.

## Remarks:
This method creates a sound object from the generated audio data. The sound is ready to play immediately, and is independent of the synth, which can be reset and used for something else.

The sound belongs to the default engine, and is put into `sound_default_mixer` if one is set. Call `set_mixer()` on it to use another mixer.

Fails if nothing has been written. If only rests have been written, it fails unless `allow_silent_output` is true.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.waveform_type = 3; // Sine wave
	synth.note("A4", 1); // Concert A, 440 Hz
	synth.rest(1);
	sound@ s = synth.write_wave_sound();
	if (s !is null) {
		s.play();
		while (s.playing) wait(10);
	}
}
```

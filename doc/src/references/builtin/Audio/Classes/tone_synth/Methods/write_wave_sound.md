# write_wave_sound
Get the generated audio as a sound object ready for playback.

`sound@ write_wave_sound();`

## Returns:
sound@: a sound object containing the generated audio, or null on failure.

## Remarks:
This method creates a sound object from the generated audio data. The sound is ready to play immediately.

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

# freq_ms
Write a tone of a given frequency with a length in milliseconds.

`bool tone_synth::freq_ms(double freq, int ms);`

## Arguments:
* double freq: the frequency in hertz, from 20 to 20000.
* int ms: the length of the tone in milliseconds.

## Returns:
bool: true on success, false if the frequency is out of range or the length is not above 0.

## Remarks:
This is the same as `freq()`, but takes its length in milliseconds. The cursor does not move, so call `rest_ms()` with the same length before writing what comes next, or write another one straight away to make a chord.

## Example:
```NVGT
void main() {
	// A menu beep made of two short tones.
	tone_synth synth;
	synth.waveform_type = 3;
	synth.freq_ms(600, 60);
	synth.rest_ms(60);
	synth.freq_ms(900, 90);
	sound@ beep = synth.write_wave_sound();
	if (beep !is null) beep.play_wait();
}
```

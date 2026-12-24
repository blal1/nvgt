# freq_bend_ms
Write a tone whose frequency slides to another one, with times in milliseconds.

`bool tone_synth::freq_bend_ms(double freq, int bend_amount, int length, int bend_start, int bend_length);`

## Arguments:
* double freq: the frequency in hertz to start from, from 20 to 20000.
* int bend_amount: how far to bend in hertz, up if positive and down if negative.
* int length: the length of the whole tone in milliseconds.
* int bend_start: when the bend begins, in milliseconds from the start of the tone.
* int bend_length: how long the bend takes in milliseconds.

## Returns:
bool: true on success, false if a length is not usable or either frequency is outside 20 to 20000 Hz.

## Remarks:
This is the same as `freq_bend()`, but takes its times in milliseconds. Give a bend length above 0, as a bend with no length produces invalid audio.

## Example:
```NVGT
void main() {
	// A laser, falling quickly from 2000 to 200 hertz.
	tone_synth synth;
	synth.waveform_type = 1;
	synth.volume = -10;
	synth.freq_bend_ms(2000, -1800, 300, 0, 250);
	sound@ laser = synth.write_wave_sound();
	if (laser !is null) laser.play_wait();
}
```

# seek
Move the cursor to a position in beats.

`bool tone_synth::seek(double position);`

## Arguments:
* double position: the position to move to, in beats from the start.

## Returns:
bool: true if the cursor was moved, false if the position is negative or not before the end of what has been written, in which case the cursor stays where it was.

## Remarks:
What you write next starts at the new position and is mixed with anything already there. The position must be before the end of the tune, see `length`. To move past the end, use `rest()`, which makes the tune longer.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.waveform_type = 3;
	string[] melody = {"E5", "G5", "C6", "G5"};
	for (uint i = 0; i < melody.length(); i++) {
		synth.note(melody[i], 1);
		synth.rest(1);
	}
	synth.seek(0); // Back to the start to add a bass line.
	synth.waveform_type = 4;
	synth.note("C3", 2);
	synth.seek(2); // The third beat.
	synth.note("G2", 2);
	sound@ s = synth.write_wave_sound();
	if (s !is null) s.play_wait();
}
```

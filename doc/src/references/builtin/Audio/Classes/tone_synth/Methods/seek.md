# seek
Move the cursor to a position in beats.

`bool tone_synth::seek(double position);`

## Arguments:
* double position: the position to move to, in beats from the start.

## Returns:
bool: true if the cursor was moved, false otherwise.

## Remarks:
What you write next starts at the new position and is mixed with anything already there. Because of a fault in the current version, almost every position other than 0 is refused and false is returned, leaving the cursor where it was. To reach any other point, call `seek(0)` and then `rest()` for the distance from the start.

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
	synth.rest(2);
	synth.note("G2", 2);
	sound@ s = synth.write_wave_sound();
	if (s !is null) s.play_wait();
}
```

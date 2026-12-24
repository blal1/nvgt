# rewind
Move the cursor backward by a number of beats.

`bool tone_synth::rewind(double amount);`

## Arguments:
* double amount: the number of beats to move back by.

## Returns:
bool: true if the cursor was moved, false if the amount is negative or goes back further than the start, in which case the cursor stays where it was.

## Remarks:
This lets you write over something you have just written, for example to add a second voice to the last bar. The new notes are mixed with those that are already there.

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
	synth.rewind(2); // Back by two beats, to add a low note to the second half.
	synth.waveform_type = 4;
	synth.note("C3", 2);
	synth.rest(2);
	sound@ s = synth.write_wave_sound();
	if (s !is null) s.play_wait();
}
```

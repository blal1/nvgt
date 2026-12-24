# note
Write a note with a length in beats.

`bool tone_synth::note(string note, double length);`

## Arguments:
* string note: the note, such as "C4", "F#3" or "Bb5".
* double length: the length of the note in beats.

## Returns:
bool: true on success, false if the note is not valid or out of range, or the length is not above 0.

## Remarks:
The cursor does not move, so call `rest()` with the same length before writing what comes next, or write another one straight away to make a chord.

See the remarks of the tone_synth class for how notes are written. Only one note can be given, so unlike in BGT a list such as `"C4, E4, G4"` fails. Use `note_ms()` to give the length in milliseconds instead.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.waveform_type = 4;
	string[] chord = {"C4", "E4", "G4"};
	for (uint i = 0; i < chord.length(); i++) synth.note(chord[i], 2); // Together.
	synth.rest(2);
	for (uint i = 0; i < chord.length(); i++) { // One after another.
		synth.note(chord[i], 1);
		synth.rest(1);
	}
	sound@ s = synth.write_wave_sound();
	if (s !is null) s.play_wait();
}
```

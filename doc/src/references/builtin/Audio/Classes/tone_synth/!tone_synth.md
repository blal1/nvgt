# tone_synth
The tone_synth class creates tunes and sound effects from simple waveforms, and stores them as a sound, a wave file or raw samples.

`tone_synth();`

## Remarks:
This is not an instrumental synthesizer but a waveform synthesizer, and its output resembles an old game console. It supports four waveforms, sawtooth, square, sine and triangle, chosen with `waveform_type`.

### Lengths
Lengths are given in beats, or in milliseconds with the versions of the methods that end in `_ms`. The length of a beat follows from `tempo`, in beats per minute. 1 is one beat, 0.5 is half a beat, 0.25 a quarter of one and so on. At the default tempo of 120, a beat lasts 500 milliseconds.

### The cursor
Everything is written at a cursor, which starts at 0. Writing a note does not move the cursor. Only `rest()` does, so a tune is written by following each note with a rest as long as the note. A second note written without a rest in between starts at the same time as the first, which is how chords are made.

After going back to the start with `seek(0)` you can write over what is already there. The new notes are mixed with the old ones, so a melody can be written first and its bass line afterwards.

### Notes
A note is a letter from A to G in uppercase, then `#` for a sharp or `b` for a flat if needed, then the number of the octave from 0 to 9. Middle C is `C4`, and the A above it, at 440 Hz, is `A4`. Notes from `E0` to `G9` can be played. Lowercase letters are not recognized as errors, but give the wrong pitch.

Each call takes a single note or frequency. Frequencies are in hertz, from 20 to 20000.

### Settings
`waveform_type`, `volume`, `pan`, `tempo`, `note_transpose`, `freq_transpose` and the edge fades apply to what is written after they are changed, and can be changed between any two notes. A value outside a property's range is ignored.

If the finished tune is too loud, such as when many notes overlap, the whole of it is made quieter so that it doesn't distort.

### Coming from BGT
* Lists of notes such as `"C4, E4, G4"` are not supported and make the method return false. Call `note()` once for each note without a rest in between.
* A new object uses a sine wave rather than sawtooth. Set `waveform_type` yourself to be sure.
* There are no reverb properties. Play the sound through an audio_freeverb_node or audio_fdn_reverb_node instead.
* If nothing can be written, `write_wave_sound()` returns null rather than an inactive sound.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.tempo = 120;
	// A C major chord, three notes that start together.
	synth.waveform_type = 2; // Square wave.
	synth.volume = -10;
	synth.note("C4", 1);
	synth.note("E4", 1);
	synth.note("G4", 1);
	synth.rest(1);
	// Then a melody, with a rest after each note.
	synth.waveform_type = 3; // Sine wave.
	string[] melody = {"C5", "E5", "G5", "C6"};
	for (uint i = 0; i < melody.length(); i++) {
		synth.note(melody[i], 0.5);
		synth.rest(0.5);
	}
	sound@ s = synth.write_wave_sound();
	if (s is null) return;
	s.play_wait();
}
```

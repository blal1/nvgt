# tone_synth
The tone_synth class creates tunes and stores them as PCM wave sounds.

`tone_synth();`

## Remarks:
The tone_synth class lets you create musical tunes programmatically. These tunes can be as simple or complex as you like, with single notes or chords using multiple waveform types. When your tune is finished, you can save it as a wave file, get it as a sound object for playback, or retrieve the raw samples.

This is not an instrumental synth but rather a waveform synth. The sound output is similar to that of an older game console. The four basic waveform types supported are sine, square, sawtooth and triangle.

When creating a tune, lengths can be specified either in beats or in milliseconds using the `_ms` versions of methods. When specifying lengths in beats, the synth automatically calculates the appropriate milliseconds based on the `tempo` property, which is in beats per minute.

To specify a length in beats: 1 is one beat, 0.5 is half a beat, 0.666 is a swing beat, and so on.

Notes are written as the note letter from A to G (uppercase), followed by the octave number. To sharpen a note, add `#` after the letter and before the number. To flatten it, use `b` (lowercase). Middle C is `C4`. Valid notes range from `C0` to `D#8` (or `Eb8`). Multiple notes can be played together as a chord by separating them with a comma and space: `"C4, E4, G4"`.

Frequencies are specified directly in Hz, from 1 to 20000. Like notes, multiple frequencies can be listed together to create a chord.

The `note_bend` and `freq_bend` methods create pitch bends, sliding from one pitch to another during the note.

## Example:
```NVGT
void main() {
	tone_synth synth;
	synth.tempo = 120;
	synth.waveform_type = 2; // Square wave
	// Play a C major chord
	synth.note("C4", 1);
	synth.note("E4", 1);
	synth.note("G4", 1);
	synth.rest(1);
	// Play a melody with a sine wave
	synth.waveform_type = 3; // Sine wave
	synth.note("C5", 0.5);
	synth.rest(0.5);
	synth.note("E5", 0.5);
	synth.rest(0.5);
	synth.note("G5", 0.5);
	synth.rest(0.5);
	synth.note("C6", 1);
	synth.rest(1);
	// Play it back
	sound@ s = synth.write_wave_sound();
	if (s !is null) {
		s.play();
		while (s.playing) wait(10);
	}
}
```

# Soundtrack Manager
This include provides a synthesizer-based music composition system using MML (Music Macro Language) style commands. Originally from BGT, it allows you to create multi-channel music programmatically and export it to WAV files or play it directly.

`#include "soundtrack.nvgt"`

## Example

```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Soundtrack Demo");
	soundtrack music;
	
	// Add a simple melody
	music.add_channel("t120 o4 l4 CDEFGAB>C2");
	
	// Play the generated sound
	sound@ s = music.write_sound();
	if (@s != null) {
		s.play();
		while (s.playing) wait(5);
	}
}
```

## MML Command Reference

The soundtrack class uses a Music Macro Language (MML) inspired syntax:

### Notes
* `A` to `G`: Play notes (can be followed by `+` for sharp or `-` for flat)
* Notes can include length (e.g., `C4` for quarter note, `C8` for eighth note)
* `.` after a note makes it dotted (1.5x length)
* `&` ties to the next note

### Octave Control
* `o1` to `o6`: Set octave (default: 4)
* `<`: Decrease octave by 1
* `>`: Increase octave by 1

### Timing
* `l1` to `l64`: Set default note length
* `t60` to `t240`: Set tempo in BPM (default: 120)
* `p1` to `p64`: Insert pause/rest

### Sound Settings
* `@1` to `@4`: Set instrument/waveform type
* `v0` to `v100`: Set volume
* `q1` to `q100`: Set quantization (note duration ratio)
* `a0` to `a100`: Set attack time
* `r0` to `r100`: Set release time

### Transpose
* `u1` to `u11`: Transpose up by semitones
* `d1` to `d11`: Transpose down by semitones
* `n`: Reset transpose to 0

### Loops
* `[...]N`: Repeat content N times (2 to 100)

## Remarks
The soundtrack class uses NVGT's built-in `tone_synth` for audio generation. Each call to `add_channel` processes MML commands and adds them to the synthesizer buffer.

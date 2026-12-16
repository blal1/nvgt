# soundtrack
A class for creating synthesized music using MML-style commands.

`soundtrack();`

## Remarks:
The soundtrack class allows you to compose multi-channel music programmatically. Add channels with MML commands, then export to a WAV file or play directly as a sound.

The class uses an internal `tone_synth` object to generate audio.

## Example:

```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Soundtrack Demo");
	soundtrack music;
	
	// Bass line
	music.add_channel("@1 o2 l4 t100 CGCG CGCG");
	
	// Melody
	music.add_channel("@2 o4 l8 t100 CDEF GABC");
	
	sound@ s = music.write_sound();
	if (@s != null) {
		s.play();
		while (s.playing) wait(5);
	}
}
```

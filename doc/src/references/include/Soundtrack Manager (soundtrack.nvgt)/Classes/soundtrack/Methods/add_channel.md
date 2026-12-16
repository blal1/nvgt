# add_channel
Adds a new music channel with the given MML commands.

`void soundtrack::add_channel(string commands);`

## Arguments:
* string commands: MML-style command string defining the notes and settings for this channel.

## Remarks:
Each call to `add_channel` creates a new audio channel. All channels are mixed together when you call `write` or `write_sound`.

The channel settings are reset to defaults at the start of each call:
* Default length: 4 (quarter note)
* Default octave: 4
* Instrument: 1
* Tempo: 120 BPM
* Quantization: 8
* Volume: 100
* Attack: 1
* Release: 1
* Transpose: 0

If a syntax error is found in the commands, an error dialog is shown and the script exits.

## Example:

```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Add Channel Demo");
	soundtrack s;
	s.add_channel("t140 o4 l8 CDEFGAB>C");  // Fast scale
	s.add_channel("@3 o3 l2 CGC");          // Slow bass
	sound@ snd = s.write_sound();
	if (@snd != null) {
		snd.play();
		while (snd.playing) wait(5);
	}
}
```

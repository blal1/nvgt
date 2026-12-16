# write_sound
Returns a sound object containing the generated music.

`sound@ soundtrack::write_sound();`

## Returns:
sound@: a handle to a sound object containing the generated audio, or null on failure.

## Remarks:
This method creates an in-memory sound from the synthesized music. The returned sound can be played immediately without writing to disk.

## Example:

```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Write Sound Demo");
	soundtrack music;
	music.add_channel("@2 t150 o5 l16 CEGCEGCEG l4 C");
	
	sound@ s = music.write_sound();
	if (@s != null) {
		s.play();
		while (s.playing) wait(5);
	}
}
```

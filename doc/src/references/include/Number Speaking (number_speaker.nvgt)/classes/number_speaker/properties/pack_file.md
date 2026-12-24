# pack
The pack that the sound files are loaded from, or null to load them from disk. The default is null.

`pack_file@ number_speaker::pack;`

## Remarks:
The global `sound_default_pack` is not used if this is null, so set this property if your number files are in a pack. When the legacy_sound plugin is active, the type of this property is `pack@` instead.

## Example:
```NVGT
#include "number_speaker.nvgt"

void main() {
	pack_file sounds;
	if (!sounds.open("sounds.dat")) {
		alert("Error", "Could not open sounds.dat");
		return;
	}
	number_speaker number;
	@number.pack = sounds;
	number.prepend = "numbers/";
	number.append = ".ogg";
	number.speak_wait(42);
}
```

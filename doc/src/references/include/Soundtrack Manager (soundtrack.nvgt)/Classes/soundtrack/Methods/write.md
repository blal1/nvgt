# write
Writes the generated music to a WAV file.

`bool soundtrack::write(string filename);`

## Arguments:
* string filename: the path to save the WAV file.

## Returns:
bool: true if the file was written successfully, false otherwise.

## Example:

```NVGT
#include "soundtrack.nvgt"

void main() {
	soundtrack music;
	music.add_channel("t120 o4 l4 CDEFGAB>C2");
	
	if (music.write("melody.wav")) {
		println("Music saved to melody.wav");
	} else {
		println("Failed to save music.");
	}
}
```

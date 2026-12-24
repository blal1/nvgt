# write
Save the music to a wave file.

`bool soundtrack::write(string filename);`

## Arguments:
* string filename: the file to write.

## Returns:
bool: true if the file was written, false otherwise.

## Remarks:
You can use this to generate the music of a game once, during development, and then load the resulting file like any other sound.

## Example:
```NVGT
#include "soundtrack.nvgt"
#pragma console

void main() {
	soundtrack music;
	music.add_channel("t120o4l4CDEFGAB>C2");
	if (music.write("melody.wav")) println("Music saved to melody.wav");
	else println("The file could not be written.");
}
```

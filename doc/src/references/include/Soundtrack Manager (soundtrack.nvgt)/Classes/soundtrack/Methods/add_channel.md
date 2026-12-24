# add_channel
Add a voice to the music.

`void soundtrack::add_channel(string commands);`

## Arguments:
* string commands: the notes and settings of this voice. See the introduction to this include for the commands.

## Remarks:
Every channel starts at the beginning of the music with the default settings. This includes the tempo, so set the same tempo in each channel.

If there is a mistake in the commands, a message box shows the channel, the column and the problem, and the program exits. Test all of your music before you release a game, and do not pass text to this method that a player has typed.

## Example:
```NVGT
#include "soundtrack.nvgt"

void main() {
	show_window("Chords");
	soundtrack music;
	// C major, F major and C major, with one channel for each note of the chord.
	music.add_channel("v90l2CCC1");
	music.add_channel("v90l2EFE1");
	music.add_channel("v90l2GAG1");
	sound@ s = music.write_sound();
	if (@s == null) return;
	s.play();
	while (s.playing) wait(5);
}
```

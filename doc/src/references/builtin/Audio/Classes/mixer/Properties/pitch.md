# pitch
The pitch and speed of everything in the mixer.

`float mixer::pitch;`

## Remarks:
In the default engine this is a percentage where 100 is normal, 50 is half speed and an octave lower and 200 twice the speed and an octave higher. In an engine you create it is a multiplier where 1 is normal. A mixer's pitch multiplies the pitches of the sounds in it.

Pitch and speed always change together, so a sound at 200 also lasts half as long. Values of 0 or less are ignored. To move by musical semitones, multiply by 2 to the power of the number of semitones divided by 12, so one semitone up from 100 is about 105.9.

On a sound that has nothing loaded, this is always the normal pitch.

## Example:
```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	for (int semitone = 0; semitone <= 12; semitone++) {
		s.pitch = 100 * pow(2, semitone / 12.0);
		s.play_wait();
	}
}
```

# volume
The volume of the mixer, applied to everything in it.

`float mixer::volume;`

## Remarks:
In the default engine this is in decibels, where 0 is full volume and lower values are quieter, and in an engine you create it is a linear gain where 1 is full volume and 0 is silent. A mixer's volume multiplies the volumes of the sounds and mixers in it, so a sound at -10 decibels in a mixer at -10 decibels is heard at -20.

Decibels are not a percentage. Every 6 decibels down halves the amplitude, so -6 is half, -12 a quarter and -20 a tenth, and a sound is hard to hear well before -60. This makes steps of 1 to 3 decibels right for a volume control, rather than steps of 10. The range from -100 to 0 is the same as in BGT. Values above 0 amplify the sound, which can distort it.

On a sound that has nothing loaded, this is always full volume.

## Example:
```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	for (int volume = 0; volume >= -30; volume -= 6) { // Each time at half the amplitude of the last.
		s.volume = volume;
		s.play_wait();
	}
}
```

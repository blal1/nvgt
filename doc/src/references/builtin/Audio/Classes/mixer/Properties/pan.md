# pan
The position of the mixer between the left and right speakers, for audio that isn't positioned in 3d.

`float mixer::pan;`

## Remarks:
In the default engine this goes from -100 for fully left to 100 for fully right, and in an engine you create from -1 to 1. 0 is centered. Pan is not meant to be combined with `set_position_3d()`, which pans the mixer itself. See also `pan_mode`.

Values between the ends of the default engine's range work like decibels: a pan of 6 lowers the left channel by about 6 decibels, to half its amplitude, and at 20 it is at a tenth. A sound is therefore well to one side long before 50. In an engine you create the range is linear, so 0.5 halves the opposite channel. Values outside the range are limited to it.

On a sound that has nothing loaded, this is always 0.

## Example:
```NVGT
void main() {
	sound s;
	if (!s.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	for (int pan = -100; pan <= 100; pan += 50) {
		s.pan = pan;
		s.play_wait();
	}
	s.pan = 6; // Only slightly to the right.
	s.play_wait();
}
```

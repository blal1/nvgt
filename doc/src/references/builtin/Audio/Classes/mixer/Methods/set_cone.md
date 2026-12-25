# set_cone
Make the mixer directional, so that it is quieter when it faces away from the listener.

`void mixer::set_cone(float inner_radians, float outer_radians, float outer_gain);`

## Arguments:
* float inner_radians: the angle of the cone around the mixer's `direction` within which it is at full volume.
* float outer_radians: the angle beyond which it is at `outer_gain`. Between the two angles the volume changes smoothly.
* float outer_gain: the volume as a linear gain, where 1 is full volume, of the mixer when the listener is outside the outer angle.

## Remarks:
A cone suits things that send sound in one direction, such as a loudspeaker, a person talking or the exhaust of a car. The angles are the whole width of the cone, so an inner angle of pi is a half circle facing the mixer's direction. The default cone has both angles at a full circle, which means no cone. Point it with `set_direction()`.

## Example:
```NVGT
void main() {
	sound speaker;
	if (!speaker.load("C:/Windows/media/ding.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	speaker.set_position_3d(0, 5, 0); // In front of the listener.
	speaker.set_cone(1.57, 3.14, 0.1); // Full volume within a quarter circle, a tenth outside a half circle.
	speaker.set_direction(0, -1, 0); // Facing the listener.
	speaker.play_wait();
	speaker.set_direction(0, 1, 0); // Facing away.
	speaker.play_wait();
}
```

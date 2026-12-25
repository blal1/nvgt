# set_velocity
Set how fast and in which direction the mixer is moving, for the doppler effect.

1. `void mixer::set_velocity(float x, float y, float z);`
2. `void mixer::set_velocity(const vector&in velocity);`

## Arguments:
* float x, float y, float z (1): the velocity in units per second along each axis.
* const vector&in velocity (2): the velocity.

## Remarks:
Setting a velocity doesn't move the mixer, it only changes its pitch as it moves towards or away from the listener, see `doppler_factor`. Keep it up to date along with the position.

## Example:
```NVGT
void main() {
	sound car;
	if (!car.load("C:/Windows/media/Ring05.wav")) return; // Comes with Windows, use a sound of your own on other systems.
	vector position(-40, 3, 0);
	vector velocity(20, 0, 0); // 20 units per second to the right.
	car.set_position_3d(position);
	car.set_velocity(velocity); // Without this the car would move but its pitch would never change.
	car.doppler_factor = 3; // Sound travels about 343 units per second, so at this speed the effect is small unless exaggerated.
	car.play_looped();
	timer t;
	while (position.x < 40) {
		wait(5);
		position += velocity * (t.elapsed / 1000.0);
		t.restart();
		car.set_position_3d(position);
	}
}
```

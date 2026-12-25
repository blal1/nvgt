# frequency
The frequency of the spring in hertz. The default is 0 for no spring, which makes the limits hard.

`float physics_distance_constraint::frequency;`

## Remarks:
With a frequency, the constraint pulls or pushes like a spring whenever the distance is outside of its range. The body then swings about this many times per second. A lower frequency makes a softer spring: something that hangs from it at rest stretches it by 9.81 / (2 * pi * frequency)^2 meters, which is 25 centimeters for 1 hertz. The mass makes no difference. The frequency should be less than half the number of updates per second.
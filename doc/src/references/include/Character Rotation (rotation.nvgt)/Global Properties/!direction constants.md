# direction constants
This is a list of the various direction constants present in the rotation include. Each constant will be listed, as well as what it represents.

* int north: 0 degrees.
* int northeast: 45 degrees.
* int east: 90 degrees.
* int southeast: 135 degrees.
* int south: 180 degrees.
* int southwest: 225 degrees.
* int west: 270 degrees.
* int northwest: 315 degrees.
* int half_up: 45 degrees (upwards).
* int straight_up: 90 degrees (upwards).
* int half_down: 135 degrees (downwards).
* int straight_down: 180 degrees (downwards).

## Remarks:
The compass directions can be used wherever a function of this include takes an angle. As the dir argument of move(), they also describe a step relative to the direction the character faces: north is forward, east is to the right, south is backward and west is to the left.

half_up and straight_up work as the vertical angle of move(). half_down and straight_down do not: a vertical angle of 180 degrees leads backward on the same level, not down. Use 315 for diagonally down and 270 for straight down instead.

# character rotation
This include contains functions for moving a rotating character in a 2D or 3D game.

Directions are given in degrees and work like those of a compass: 0 is north, which is the positive y axis, 90 is east, the positive x axis, 180 is south and 270 is west. Turning right increases the angle. The z axis points up.

A typical game keeps the direction the player is facing in a variable. It changes this variable with turnleft() and turnright(), passes it to move() to find out where the next step leads, and uses calculate_x_y_angle() to tell the player where something is as seen from the direction they are facing.

The include declares many global names, among them pi, move, north, south, east and west, so you can't use these for your own global functions and variables.

## Example:
```NVGT
#include "rotation.nvgt"

void main() {
	vector player(5, 5, 0);
	double facing = north;
	facing = turnright(facing, 45);
	for (int i = 0; i < 3; i++) player = move(player.x, player.y, facing);
	string info = "You are facing " + dir_to_string(int(facing)) + " and stand at " + round(player.x, 1) + ", " + round(player.y, 1) + ".";
	double angle = calculate_x_y_angle(player.x, player.y, 20, player.y, facing);
	info += "\nThe tree is " + calculate_x_y_string(angle) + ".";
	alert("Rotation", info); // northeast, at 7.1, 7.1. The tree is slightly in front and a fair distance off to the right.
}
```

## Disclaimer:
Though these have been improved over the years and though I do use this myself for Survive the Wild and my other games, it should be understood that I started writing this file in BGT when I was only 12 or 13 years old and it has only been getting improved as needed. The result is that anything from the math to the coding decisions may be less than perfect, putting it kindly. You have been warned!

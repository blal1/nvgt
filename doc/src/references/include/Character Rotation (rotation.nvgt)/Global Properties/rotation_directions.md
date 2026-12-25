# rotation_directions
The names of the 8 main directions in clockwise order, starting with north.

1. `const string[] rotation_directions;`
2. `const string[] detailed_rotation_directions;`

## Remarks:
The second array has 16 names, including those in between, such as north - northeast. Both are used by dir_to_string(). The arrays can't be changed, so to translate the names, write your own function that uses an array of yours.

## Example:
```NVGT
#include "rotation.nvgt"

string[] spanish_directions = {"norte", "noreste", "este", "sureste", "sur", "suroeste", "oeste", "noroeste"};

string direction_name(double facing) {
	// Adding half of 45 degrees rounds to the nearest direction instead of down.
	return spanish_directions[int(degree_limit(facing + 22.5) / 45)];
}

void main() {
	alert("Directions", direction_name(80) + ", " + direction_name(350)); // este, norte
}
```

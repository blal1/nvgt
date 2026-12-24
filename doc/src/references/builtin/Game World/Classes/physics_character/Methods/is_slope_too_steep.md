# is_slope_too_steep
Check whether a surface is too steep for the character to stand on.

`bool physics_character::is_slope_too_steep(const vector&in normal) const;`

## Arguments:
* const vector&in normal: the direction the surface faces.

## Returns:
bool: true if a surface with this normal is steeper than `max_slope_angle`.

## Example:
```NVGT
void main() {
	physics_world world;
	physics_character player(world, 1.8, 0.3, vector(0, 0, 0));
	for (int degrees = 30; degrees <= 60; degrees += 15) {
		double angle = degrees * 3.14159 / 180;
		vector normal(0, -sin(angle), cos(angle)); // Points straight out of the slope.
		alert(degrees + " degrees", player.is_slope_too_steep(normal) ? "Too steep" : "Can be walked on"); // The limit is 50 degrees unless you change it.
	}
}
```

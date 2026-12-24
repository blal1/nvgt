# get_distance_to_listener
Get the distance between the mixer and the listener that it is heard from.

`float mixer::get_distance_to_listener() const;`

## Returns:
float: the distance, or 0 if the mixer isn't positioned in 3d.

## Example:
```NVGT
void main() {
	mixer enemy;
	enemy.set_position_3d(3, 4, 0);
	sound_set_listener_position(0, 0, 0);
	alert("Enemy", enemy.get_distance_to_listener() + " units away"); // 5
}
```

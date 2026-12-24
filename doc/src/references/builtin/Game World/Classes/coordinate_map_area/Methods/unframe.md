# unframe
Remove the area from its map, so searches no longer find it.

`void coordinate_map_area::unframe();`

## Remarks:
This is how an area is deleted from a map. The area is destroyed once the script no longer holds a handle to it, or can be put back with reframe().

## Example:
```NVGT
void main() {
	coordinate_map map;
	map.add_area(0, 9, 0, 9, 0, 0, 0, null, "floor", "", "", 0);
	coordinate_map_area@ door = map.add_area(5, 5, 0, 0, 0, 0, 0, null, "closed door", "", "", 1);
	string info = "Before: " + map.get_area(5, 0, 0).data1; // closed door
	door.unframe();
	info += "\nOpened: " + map.get_area(5, 0, 0).data1; // floor
	door.reframe();
	info += "\nClosed again: " + map.get_area(5, 0, 0).data1; // closed door
	alert("Door", info);
}
```

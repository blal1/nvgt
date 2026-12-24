# get_areas
Get every area at a position, or within a box.

1. `array<coordinate_map_area@>@ coordinate_map::get_areas(float x, float y, float z, float d = 0.0, coordinate_map_filter_callback@ filter_callback = null, int64 required_flags = 0, int64 excluded_flags = 0) const;`
2. `array<coordinate_map_area@>@ coordinate_map::get_areas(float minx, float maxx, float miny, float maxy, float minz, float maxz, float d = 0.0, coordinate_map_filter_callback@ filter_callback = null, int64 required_flags = 0, int64 excluded_flags = 0) const;`

## Arguments:
* float x (1): the x coordinate of the position.
* float y (1): the y coordinate of the position.
* float z (1): the z coordinate of the position.
* float d = 0.0: how far around the position or box to search on each axis. Use 0 or at least 1, because values in between can miss areas.
* coordinate_map_filter_callback@ filter_callback = null: a function with the signature `bool filter(coordinate_map_area@ area)` called for each area found, returning true to include it or false to skip it, or null to include every area.
* int64 required_flags = 0: only include areas whose flags have all of these bits set.
* int64 excluded_flags = 0: skip areas whose flags have any of these bits set.
* float minx (2): the lowest x of the box to search.
* float maxx (2): the highest x of the box to search.
* float miny (2): the lowest y of the box to search.
* float maxy (2): the highest y of the box to search.
* float minz (2): the lowest z of the box to search.
* float maxz (2): the highest z of the box to search.

## Returns:
array<coordinate_map_area@>@: the areas found, sorted by priority with the lowest first, or an empty array if there are none.

## Remarks:
Searching with a distance is useful for finding what is near the player, such as walls to warn them about or objects they could pick up.

The two versions select areas differently. The first returns areas that contain the position or come within d of it. The second only returns areas lying entirely within the box expanded by d, so a floor that is larger than the box is not found. It ignores the rotation of the areas. This makes it suitable for counting the objects in a room, but not for asking what overlaps a rectangle.

With a distance below 1, the first version skips an area if it comes across it after one with a higher priority. Areas are normally looked at in the order in which they were added, so this happens if a floor is added after the rug on top of it. Add areas from the lowest priority to the highest to avoid it. Searches with a distance of 1 or more are not affected.

## Example:
```NVGT
void main() {
	coordinate_map map;
	map.add_area(0, 9, 0, 9, 0, 0, 0, null, "floor", "", "", 0);
	map.add_area(2, 2, 3, 3, 0, 0, 0, null, "key", "", "", 1);
	map.add_area(7, 7, 7, 7, 0, 0, 0, null, "lamp", "", "", 1);
	// What can be reached from 3, 4?
	string near;
	coordinate_map_area@[]@ areas = map.get_areas(3, 4, 0, 1);
	for (uint i = 0; i < areas.length(); i++) near += areas[i].data1 + " "; // floor key
	// What lies in the northeastern part of the room? The floor is too large to be included.
	string inside;
	@areas = map.get_areas(5, 9, 5, 9, 0, 0);
	for (uint i = 0; i < areas.length(); i++) inside += areas[i].data1 + " "; // lamp
	alert("Areas", "Within reach: " + near + "\nIn the northeast: " + inside);
}
```

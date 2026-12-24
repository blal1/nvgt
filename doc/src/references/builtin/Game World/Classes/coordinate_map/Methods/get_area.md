# get_area
Get the area with the highest priority at a position.

`coordinate_map_area@ coordinate_map::get_area(float x, float y, float z, int priority = -1, float d = 0.0, coordinate_map_filter_callback@ filter_callback = null, int64 required_flags = 0, int64 excluded_flags = 0) const;`

## Arguments:
* float x: the x coordinate of the position.
* float y: the y coordinate of the position.
* float z: the z coordinate of the position.
* int priority = -1: if 0 or more, only areas with a priority lower than this are considered, which finds what is under the top area. A negative value considers every area.
* float d = 0.0: how far around the position to search.
* coordinate_map_filter_callback@ filter_callback = null: a function with the signature `bool filter(coordinate_map_area@ area)` called for each area found, returning true to include it or false to skip it, or null to include every area.
* int64 required_flags = 0: only include areas whose flags have all of these bits set.
* int64 excluded_flags = 0: skip areas whose flags have any of these bits set.

## Returns:
coordinate_map_area@: the area, or null if there is none at the position.

## Remarks:
This is the usual way to find out what the player is standing on or in.

Finding what lies under an area by passing a priority relies on the areas having been added from the lowest priority to the highest, as explained on the page of get_areas().

## Example:
```NVGT
bool only_solid(coordinate_map_area@ area) {
	return area.data2 == "solid";
}

void main() {
	coordinate_map map;
	map.add_area(0, 20, 0, 20, 0, 0, 0, null, "wood", "", "", 0);
	map.add_area(5, 8, 5, 8, 0, 0, 0, null, "rug", "", "", 1);
	map.add_area(6, 6, 6, 6, 0, 0, 0, null, "table", "solid", "", 2);
	coordinate_map_area@ top = map.get_area(6, 6, 0);
	coordinate_map_area@ under = map.get_area(6, 6, 0, top.priority);
	coordinate_map_area@ obstacle = map.get_area(7, 7, 0, -1, 0.0, only_solid);
	string info = "On top: " + top.data1 + "\nUnder it: " + under.data1; // table and rug
	info += "\nObstacle at 7, 7: " + (@obstacle == null ? "none" : obstacle.data1); // none
	if (@map.get_area(30, 30, 0) == null) info += "\n30, 30 is outside the map";
	alert("Areas", info);
}
```

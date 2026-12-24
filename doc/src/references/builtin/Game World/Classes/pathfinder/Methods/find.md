# find
Find the cheapest path between two tiles.

1. `array<vector>@ pathfinder::find(int start_x, int start_y, int start_z, int end_x, int end_y, int end_z, any@ callback_data = null);`
2. `array<vector>@ pathfinder::find(int start_x, int start_y, int end_x, int end_y, string user_data = "");`

## Arguments:
* int start_x: the x coordinate to start from.
* int start_y: the y coordinate to start from.
* int start_z (1): the z coordinate to start from.
* int end_x: the x coordinate to go to.
* int end_y: the y coordinate to go to.
* int end_z (1): the z coordinate to go to.
* any@ callback_data = null (1): a value or handle passed to every call of the callback, such as the map or character the path is for.
* string user_data = "" (2): a string passed to every call of a legacy callback.

## Returns:
array<vector>@: the tiles of the path in order, not including the start but including the destination, or an empty array if there is no path.

## Remarks:
There is no path when the start and end are the same tile, the end can't be crossed, every route is blocked, the destination is beyond search_range, no callback has been set, or a search is already in progress. With a callback that doesn't take the parent tile, the start must be crossable too. total_cost holds the cost of the path found.

The 2D overload, which takes no z coordinates and a string of user data, is for code ported from BGT and only works with a legacy callback. With any other callback it returns null.

If the callback throws an exception, the tile counts as one that can't be crossed, and the error isn't reported. If no path is found where there should be one, call the callback directly with some coordinates to test it.

## Example:
```NVGT
int corridor(int x, int y, int z, any@ data) {
	if (y != 0 or z != 0 or x < 0 or x > 5) return 10; // Outside.
	return x == 3 ? 4 : 0; // Rubble at x 3.
}

void main() {
	pathfinder pf;
	pf.set_callback_function(corridor);
	vector[]@ path = pf.find(0, 0, 0, 5, 0, 0);
	string tiles;
	for (uint i = 0; i < path.length(); i++) tiles += int(path[i].x) + " ";
	alert("Path", tiles + "with a cost of " + pf.total_cost); // 1 2 3 4 5 with a cost of 9
}
```

# is_in_area
Find out whether a position is in the area.

`bool coordinate_map_area::is_in_area(float x, float y, float z, float d = 0.0, coordinate_map_filter_callback@ filter_callback = null, int64 required_flags = 0, int64 excluded_flags = 0) const;`

## Arguments:
* float x: the x coordinate of the position.
* float y: the y coordinate of the position.
* float z: the z coordinate of the position.
* float d = 0.0: how far outside the area the position may be and still count.
* coordinate_map_filter_callback@ filter_callback = null: a function with the signature `bool filter(coordinate_map_area@ area)` called with this area if the position is in it, returning false to make is_in_area() return false after all, or null for no such check.
* int64 required_flags = 0: bits that must all be set in the flags of the area.
* int64 excluded_flags = 0: bits none of which may be set in the flags of the area.

## Returns:
bool: true if the position is in the area, taking its rotation into account, and the area passes the filters, false otherwise.

## Remarks:
As in the map, the highest tile is included, so an area with minx 0 and maxx 9 contains every x from 0.0 up to but not including 10.0. This also works while the area is not framed.

If d is greater than 1 and the position is above or below the area, the x and y coordinates are only compared roughly, so an area may be reported that is further away than d.

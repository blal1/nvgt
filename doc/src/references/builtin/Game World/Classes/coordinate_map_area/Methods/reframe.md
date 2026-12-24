# reframe
Put an area that was removed with unframe() back into its map.

`void coordinate_map_area::reframe();`

## Remarks:
This also works after coordinate_map::reset(). It does nothing if the area is in its map already, or if the map no longer exists.

# coordinate_map_area
An area of a coordinate_map, a box of tiles with a priority, flags and data.

## Remarks:
Areas can't be created directly, they are created by coordinate_map::add_area(). Their bounds can only be changed with set(), set_area() and set_rotation(), which move them within the map.

An area remains in the map without the script holding a handle to it. Keep the handle returned by add_area() if you want to change the area later, such as a door.

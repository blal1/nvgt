# add_face
Add a triangle to the surface.

`void physics_soft_body_settings::add_face(uint vertex1, uint vertex2, uint vertex3);`

## Arguments:
* uint vertex1: the number of the first corner.
* uint vertex2: the number of the second corner.
* uint vertex3: the number of the third corner.

## Remarks:
Give the corners counter-clockwise, seen from the side that is the front. For a closed surface that is the outside. If all faces of a closed surface are the wrong way round, they are turned.

An exception is thrown if a vertex doesn't exist, if the corners lie in a line, or if there already is a face with the same corners.
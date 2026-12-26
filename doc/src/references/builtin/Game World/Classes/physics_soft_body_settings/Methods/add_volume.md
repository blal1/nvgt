# add_volume
Keep the space between four vertices as large as it is now.

`void physics_soft_body_settings::add_volume(uint vertex1, uint vertex2, uint vertex3, uint vertex4, float compliance = 0.0f);`

## Arguments:
* uint vertex1: the number of the first corner.
* uint vertex2: the number of the second corner.
* uint vertex3: the number of the third corner.
* uint vertex4: the number of the fourth corner.
* float compliance = 0.0f: how much the volume can be compressed, 0 for as little as possible.

## Remarks:
Fill something with such tetrahedrons to make it solid. For something hollow use `pressure` instead. An exception is thrown if a vertex doesn't exist or is given twice, or if all lie in a plane.
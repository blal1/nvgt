# shear_compliance
How much squares that consist of two faces can be pulled out of shape, 0 by default.

`float physics_soft_body_settings::shear_compliance;`

## Remarks:
It applies to both diagonals of such squares, which cloths consist of, like `edge_compliance` does to the sides. A negative value means that the diagonals don't resist, so that a cloth can be pulled to a point.
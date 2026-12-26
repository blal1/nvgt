# bend_compliance
How easily the surface can be folded, -1 by default.

`float physics_soft_body_settings::bend_compliance;`

## Remarks:
A negative value means that nothing resists bending, as in a thin cloth. 0 is the stiffest, for example for a sheet of metal. It applies to each edge between two faces.
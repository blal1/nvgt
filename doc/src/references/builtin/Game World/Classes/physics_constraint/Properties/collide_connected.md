# collide_connected
Whether the two bodies of the constraint can collide with each other. The default is false.

`bool physics_constraint::collide_connected;`

## Remarks:
If there are several constraints between the same two bodies, they only collide if this is true for all of them.
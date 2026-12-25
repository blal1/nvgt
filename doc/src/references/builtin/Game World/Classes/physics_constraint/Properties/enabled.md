# enabled
Whether the constraint has an effect.

`bool physics_constraint::enabled;`

## Remarks:
Set this to false to release the bodies for a while. When it is enabled again, bodies that have moved away are pulled back, which can be violent if they are far off. Bodies still ignore each other while the constraint between them is disabled, unless `collide_connected` is true.
# torque
The torque in newton meters that the constraint needed in the last update to keep its bodies from turning.

`const float physics_constraint::torque;`

## Remarks:
This includes the limits of a hinge, but not its motor and friction. It is always 0 for point, distance and pulley constraints, as they don't keep bodies from turning.
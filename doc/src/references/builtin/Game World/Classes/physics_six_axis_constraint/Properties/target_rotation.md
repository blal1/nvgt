# target_rotation
The rotation that the motors turn to around the axes whose motor state is PHYSICS_MOTOR_POSITION.

`quaternion@ physics_six_axis_constraint::target_rotation;`

## Remarks:
It is the rotation of the second body, compared with the moment the constraint was created, and is kept within the limits. An exception is thrown if it is not a valid rotation.
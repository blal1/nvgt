# damping
How much the spring is damped. The default is 0.

`float physics_distance_constraint::damping;`

## Remarks:
With 0 the bodies swing for a long time, with 1 they come to rest without swinging. This has no effect while `frequency` is 0.
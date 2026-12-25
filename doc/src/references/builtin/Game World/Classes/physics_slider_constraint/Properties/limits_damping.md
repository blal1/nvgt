# limits_damping
How much the spring of soft limits is damped. The default is 0.

`float physics_slider_constraint::limits_damping;`

## Remarks:
With 0 the bodies bounce back, with 1 they come to rest without bouncing. This has no effect while `limits_frequency` is 0.
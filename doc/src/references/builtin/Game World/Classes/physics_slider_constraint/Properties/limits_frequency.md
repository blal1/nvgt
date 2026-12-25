# limits_frequency
How soft the limits are, as the frequency of a spring in hertz. The default is 0 for hard limits.

`float physics_slider_constraint::limits_frequency;`

## Remarks:
A limit with a frequency gives way like a cushion, the more so the lower the frequency is. Values are usually between 1 and 20, and should be less than half the number of updates per second.
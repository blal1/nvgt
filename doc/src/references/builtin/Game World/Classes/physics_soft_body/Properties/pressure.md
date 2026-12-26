# pressure
How strongly the content of a closed soft body presses outwards.

`float physics_soft_body::pressure;`

## Remarks:
See `physics_soft_body_settings::pressure`. Lower it step by step to let the air out of a balloon. An exception is thrown if the value is negative, or if it is not 0 and the faces don't enclose a volume.
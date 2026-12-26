# gravity_factor
How strongly gravity pulls, where 1 is normal and the default.

`float physics_soft_body_settings::gravity_factor;`

## Remarks:
0 makes the soft body float and a negative value makes it rise, such as a balloon filled with helium. It can be changed later with `physics_world::set_gravity_factor()`.
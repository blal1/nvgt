# physics_soft_body_settings
The description of a soft body, which is given to `physics_world::create_soft_body()`.

`physics_soft_body_settings();`

## Remarks:
For a cloth, a ball or a rope, let `physics_soft_body_cloth_create()`, `physics_soft_body_ball_create()` or `physics_soft_body_rope_create()` make the settings, and then pin vertices and change properties. For anything else, start with empty settings, add all vertices with `add_vertex()`, and connect them:
* `add_face()` adds a triangle of the surface. Rays and shapes only find faces. The edges of the faces are created by themselves, and there is no need to add them.
* `add_edge()` keeps two vertices at the same distance, for things without a surface, or to make others stiffer.
* `add_volume()` keeps the space between four vertices the same, which makes something solid like rubber or jelly.

How much these connections give way is called compliance, the opposite of stiffness, in meters per newton. 0 is as stiff as possible, and useful values are often very small, such as 0.0001. `edge_compliance`, `shear_compliance` and `bend_compliance` apply to the edges of the faces.

The settings can be used for several soft bodies, which saves memory. Changing them afterwards has no effect on bodies that exist already.

A soft body can have up to 65536 vertices, but a few hundred are usually enough. A cloth with 400 vertices already sounds the same as one with 10000, and is far faster.
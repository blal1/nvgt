# physics_constraint_type
This is a list of the kinds of constraints, the value of `physics_constraint::type`.

* PHYSICS_CONSTRAINT_FIXED: a physics_fixed_constraint, which holds two bodies together as if they were glued.
* PHYSICS_CONSTRAINT_POINT: a physics_point_constraint, which holds them together at one point.
* PHYSICS_CONSTRAINT_HINGE: a physics_hinge_constraint, which lets them turn around one axis.
* PHYSICS_CONSTRAINT_SLIDER: a physics_slider_constraint, which lets them move along one axis.
* PHYSICS_CONSTRAINT_DISTANCE: a physics_distance_constraint, which keeps two points within a range of distances.
* PHYSICS_CONSTRAINT_CONE: a physics_cone_constraint, which holds them together at one point and limits how far they tilt.
* PHYSICS_CONSTRAINT_PULLEY: a physics_pulley_constraint, which connects them with a rope over two wheels.
* PHYSICS_CONSTRAINT_SIX_AXIS: a physics_six_axis_constraint, for which each axis is fixed, limited or free.
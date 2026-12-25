# physics_motor_state
This is a list of what the motor of a hinge or slider can do, the value of `physics_hinge_constraint::motor_state` and `physics_slider_constraint::motor_state`, and for each axis what is given to `physics_six_axis_constraint::set_motor_state()`.

* PHYSICS_MOTOR_OFF: there is no motor. The bodies move freely, slowed down by friction if there is any.
* PHYSICS_MOTOR_VELOCITY: the motor keeps up a speed.
* PHYSICS_MOTOR_POSITION: the motor moves to an angle or position and stays there.
* PHYSICS_MOTOR_POSITION_AND_VELOCITY: the motor moves to an angle or position, and aims for a speed at the same time. This is for programs that calculate both for each update, as in an animation.
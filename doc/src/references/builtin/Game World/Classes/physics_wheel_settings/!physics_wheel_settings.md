# physics_wheel_settings
The description of one wheel, which is given to `physics_world::create_vehicle()`.

1. `physics_wheel_settings();`
2. `physics_wheel_settings(const vector&in position);`

## Arguments (2):
* const vector&in position: where the suspension of the wheel is attached to the vehicle, see the `position` property.

## Remarks:
A wheel hangs from the vehicle on a spring, the suspension. Set the properties of each wheel before the vehicle is created, as changing them afterwards has no effect. The same object can be used for several vehicles.

By default a wheel is neither driven by the engine nor steered. For a normal car, set `driven` for two or four wheels, `max_steer_angle` for the front wheels and `max_hand_brake_torque` for the rear wheels.
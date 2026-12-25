# physics_vehicle
A car, truck or other vehicle with wheels, an engine and a gearbox. It belongs to a dynamic body of a physics_world, which moves by itself when the driver uses the throttle, the steering and the brakes. Create one with `physics_world::create_vehicle()`.

## Remarks:
The inputs `throttle`, `steering`, `brake` and `hand_brake` stay as they are until you change them. Everything else happens in `physics_world::update()`. The position and rotation of the vehicle are those of its body.

The state of the vehicle can be used for its sounds: `rpm` and `throttle` for the engine, `speed` for the wind, and for each wheel the material under it with `get_wheel_ground_material()`, skidding with `get_wheel_slip()`, and bumps with `get_wheel_suspension_length()` and `is_wheel_on_ground()`.

The wheels are not bodies. Rays and other bodies don't hit them, though they stand on whatever is below them and push it down if it can move.

How well the vehicle grips depends on the friction of the ground, which is 0.2 and thus slippery for a body whose shape has no material. Give the ground a material such as concrete, or use `physics_world::set_friction()`.

The world keeps its vehicles, so you only need to keep a handle for as long as you want to use one. `physics_world::get_vehicle()` finds it again. A vehicle is removed when you call `remove()`, when its body is removed or destroyed, and when the world is destroyed. After that its handles can still be used safely: `is_valid` is false, properties are 0, false or invalid, and changes do nothing. While the body is not dynamic, the vehicle does nothing.

Values that are not valid numbers and wheels that don't exist cause an exception.
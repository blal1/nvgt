# Basic character controller include

`basic_character_controller(const coordinate_handedness handedness = COORDINATE_HANDEDNESS_RIGHT);`
An abstract character controller that implements a complete framework for 3D character movement without relying on a full physics engine. It accepts input flags for moving forward, backward, strafing, turning, jumping, and toggling crouch, and maintains state flags for conditions such as being grounded, crouching, and running. Note that height is the y axis in this include, and that the character walks on the plane of x and z. This differs from the rest of NVGT, where z is height, as in the sound functions, physics_world, coordinate_map and rotation.nvgt. Swap the two coordinates when you pass the position on, as the example below does.

Internally, the class manages position, velocity, and orientation vectors along with previous states for these quantities.

It contains methods that update rotation by computing target and current yaw angles, adjusting the forward and right directional vectors accordingly. Vertical movement is handled by applying gravitational acceleration and jump impulses when grounded. Horizontal movement combines input-based directional movement with acceleration, deceleration, and different speed settings for walking, running, and crouching. The class also applies friction, which differs between ground and air, and computes step cycles based on distance traveled.

Additional features include methods for rotating the character by specific degrees, turning around, and snapping to preset angular increments, as well as helper functions that translate yaw values into directional text. Callbacks are provided for position, rotation, vertical and horizontal movement updates, and friction application.

## Usage

This class is an abstract base class (ABC). As such, it cannot be directly instantiated. To use it, create a class deriving from `basic_character_controller`. Be sure to call the superclasses constructor within the subclasses constructor, as the superclasses constructor initializes core state and computes general attributes to get you started.

In your subclass, you are strongly encouraged to override at least one of the callbacks enumerated below. The callbacks notify your application about state changes from within the class and allow you to intercept these changes. For all callbacks returning `bool`, excepting `should_run`, returning `false` will cause the operations performed before that callback is called to be undone. However, other operations performed for each frame will be unaffected unless explicitly specified.

Do not call any base class callback from within a callback. The behavior is unspecified if this occurs.

When instantiating your derived class, set any of the below input signals to cause the character controller to take an action. Clear the input signal to cause the action to be halted in the next frame.

You will also need to compute delta time. Delta time is the duration between frames, in seconds. Pass it to `update()` once per frame.

### Speeds

Position is measured in meters, speeds in meters per second and angles in degrees. By default a character reaches a walking speed of 3 meters per second within a second and a half, and makes a step every half meter. It turns by only 11.25 degrees per second, so that a turn to the right angle takes 8 seconds. Most games will want to set `rotation_speed` to a higher value in the constructor of the subclass.

These are the default values. Assign your own in the constructor of your subclass, after the call to `super()`:

* `walk_speed` 3, `run_speed` 15 and `crouch_speed` 1. 15 meters per second is faster than any person can run, so 5 or 6 may suit a realistic game better.
* `acceleration` 2, `ground_friction` 6 and `air_friction` 0.5, in meters per second gained or lost each second.
* `air_control` 0.3.
* `jump_force` 6 and `gravity` 9.81. The character rises by `jump_force * jump_force / (2 * gravity)`, about 1.8 meters, and lands after a second and a quarter.
* `walk_step_length` 0.5, `run_step_length` 0.7 and `crouch_step_length` 0.3.

### Running

To let the character run, for example while a key is held, override `should_run`. It is asked in every call to `update()` in which a movement signal is set and the character is not crouching. If you don't override it, you can instead set the field `is_running` from a method of your subclass, and it stays as you set it until the character crouches, which makes it false.

### A note on handedness

Handedness defines the orientation convention for three-dimensional coordinate systems. In a left-handed system, the forward direction is defined as the positive Z-axis and the right direction is computed by taking the cross product of the upward vector with the forward vector. In a right-handed system, the forward direction is defined as the negative Z-axis and the right direction is computed by reversing the order of the cross product used in a left-handed system. The controller defaults to a right-handed coordinate system.

The handedness can be controlled by using the `coordinate_handedness` enumeration. When inheriting from this class, implementors can either control the handedness at instantiation time by passing the mode to the superclasses constructor, or they can alter it on the fly by setting the `handedness` property to the desired mode.

## Input signals

The basic character controller is independent of any specific input system. This allows it to be used by both human and machine operators; for example, the player could have a character controller class, as could an AI character in your game.

To facilitate movement and other operations, you set any of the following input signals. As long as they are true, the appropriate action will be called per frame.

* `move_forward`: Causes the character to accelerate in the direction it is facing.
* `move_backward`: Causes the character to accelerate in the opposite direction to which it is facing.
* `turn_left`: Causes the character to rotate counterclockwise around its vertical axis.
* `turn_right`: Causes the character to rotate clockwise around its vertical axis.
* `strafe_left`: Causes the character to move sideways to the left relative to its facing direction.
* `strafe_right`: Causes the character to move sideways to the right relative to its facing direction.
* `jump`: Makes the character jump if it is on the ground. Clear it after the call to `update()`, otherwise the character jumps again as soon as it lands.

## Callbacks

This class implements several callbacks. Override them to change the behavior of the character.

* `on_position_changed`: Called after updating the character’s position. By default, this callback verifies the vertical coordinate and, if it is below zero, clamps the vertical position to zero, resets the vertical velocity to zero, and sets the grounded flag to true. If the callback returns false, the entire position update is reverted to the prior state.
* `on_rotation_changed`: Called after the rotation values (yaw, forward, and right vectors) have been updated. The default implementation does nothing and returns true. If a subclass returns false from this callback, the rotation update is undone and the previous orientation is restored.
* `on_vertical_movement`: Called following any modification to the vertical component of the velocity, such as when applying gravity or jump impulses. The default behavior is to return true and to do nothing. Returning false will revert the vertical component back to its previous value.
* `on_horizontal_movement`: Called after adjustments are made to the horizontal components of the velocity based on movement inputs. By default, the function returns true and does nothing. If it returns false, the horizontal movement update is restored to the previous horizontal velocity state.
* `on_friction_applied`: Called after friction is applied to the current velocity to dampen motion. The default implementation returns true and does nothing. If a subclass returns false, the velocity changes resulting from friction are undone, so the character keeps sliding at the same speed.
* `on_step_cycle`: Called when the cumulative horizontal distance traveled reaches a specified step threshold, typically used to signal step cycle events (such as footstep sounds). The default implementation is a no-op. Undoing this operation is not supported.
* `should_run`: Evaluated in every update in which the character is told to move and isn't crouching, to determine if it should be in a running state. The default behavior returns `is_running`, meaning that the state doesn't change. As it is false at first, the character walks. This callback is purely evaluative, does not modify state, and its return value affects only the choice of movement speed during horizontal motion calculations.

## Fields

When implementing callbacks or the constructor of a subclass, many fields are made available to grant you access to the internal state of the character. All of them are protected, so only your subclass can use them, except for `position`, `velocity`, `forward`, `up` and `right`, which are public. These fields are as follows:

* `is_grounded`: Boolean indicating whether the character is in contact with the ground.
* `is_crouching`: Boolean indicating whether the character is in a crouched state.
* `is_running`: Boolean indicating whether the character is in a running state.
* `position`: Vector representing the current position of the character in the game world.
* `velocity`: Vector representing the current rate of change of the character's position.
* `forward`: Vector representing the current forward direction of the character.
* `up`: Vector representing the upward direction relative to the character, commonly used as a vertical reference.
* `right`: Vector representing the rightward direction, computed as the normalized cross product of the up vector and the forward vector.
* `old_position`: Vector storing the character's position from the previous update cycle.
* `old_velocity`: Vector storing the character's velocity from the previous update cycle.
* `old_forward`: Vector storing the character's forward direction from the previous update cycle.
* `old_up`: Vector intended for the character's up direction from the previous update cycle. Currently unused internally.
* `old_right`: Vector storing the character's right direction from the previous update cycle.
* `max_speed`: Float representing the maximum speed that can be reached by the character. Currently unused internally.
* `walk_speed`: Float defining the target speed when the character is walking.
* `run_speed`: Float defining the target speed when the character is running.
* `crouch_speed`: Float defining the target speed when the character is crouching.
* `acceleration`: Float that defines the rate at which the character's velocity increases when movement input is applied.
* `deceleration`: Float that defines the rate at which the character's velocity decreases when movement input is not applied. Currently unused internally, see `ground_friction`.
* `air_control`: Float multiplier that scales both the acceleration and the target speed when the character is airborne, affecting maneuverability in the air.
* `rotation_speed`: Float that defines the rate of angular change (rotation) of the character's orientation, measured in radians per second.
* `current_speed`: Float representing the current magnitude of the character's horizontal movement speed.
* `jump_force`: Float representing the magnitude of the upward impulse applied when the character jumps.
* `gravity`: Float representing the acceleration due to gravity that affects the character's vertical velocity, measured in meters per second squared (`m/s^2`).
* `ground_friction`: Float representing the frictional force applied to the character while it is in contact with the ground, reducing its horizontal velocity when no movement signal is set.
* `air_friction`: Float representing the frictional force applied to the character while airborne, reducing its horizontal velocity when no movement signal is set.
* `player_height`: Float representing the current height of the character, which can be modified by actions like crouching. Currently unused internally.
* `crouch_height`: Float defining the character's height when in a crouched state. Currently unused internally.
* `stand_height`: Float defining the character's height when standing upright. Currently unused internally.
* `mass`: Float representing the character's mass, in kilograms. Currently unused internally.
* `step_distance`: Float intended as a measure for the step cycle. Currently unused internally, see `distance_traveled`.
* `distance_traveled`: Float accumulating the horizontal distance the character has moved since the last reset of the step cycle.
* `step_cycle`: Float representing the progress through the current step cycle, often normalized to a value between 0 and 1.
* `run_step_length`: Float defining the distance threshold for a single step cycle when the character is running.
* `walk_step_length`: Float defining the distance threshold for a single step cycle when the character is walking.
* `crouch_step_length`: Float defining the distance threshold for a single step cycle when the character is crouching.
* `yaw`: Float representing the current rotational angle (yaw) of the character around the vertical axis, in degrees. You should normally not need to change this field; doing so will cause an (unnatural) "snapping" effect, which you may not typically want.
* `target_yaw`: Float representing the desired yaw toward which the character is currently rotating, in degrees. To naturally rotate the character to a given yaw, set this field and allow the character to reach that yaw over time.
* `old_yaw`: Float storing the yaw angle from the previous update cycle.

## Walls

The controller knows nothing about your world, so without further work the character walks through everything. The place to stop it is `on_position_changed`. The new position is already in `position`, and the last one is in `old_position`. You could return false for a position inside a wall, but this undoes the whole movement, including the fall, and the character would stick to walls as if they were covered in glue. It feels better to check the two horizontal directions separately and to put back only the one that is blocked:

```NVGT
#include "basic_character_controller.nvgt"

const int64 SOLID = 1;

class walker : basic_character_controller {
	coordinate_map@ world;
	int bumps = 0;
	walker(coordinate_map@ world) {
		super();
		@this.world = world;
	}
	bool is_blocked(float x, float z) {
		return @world.get_area(x, -z, position.y, -1, 0.0, null, SOLID) != null;
	}
	bool on_position_changed() override {
		if (position.y < 0) { // The ground.
			position.y = 0;
			grounded = true;
		}
		// Look at the two directions one after the other, so that the character slides along a wall.
		bool bumped = false;
		if (is_blocked(position.x, old_position.z)) {
			position.x = old_position.x;
			bumped = true;
		}
		if (is_blocked(position.x, position.z)) {
			position.z = old_position.z;
			bumped = true;
		}
		if (bumped) bumps++; // A game would play a sound here, but not in every frame.
		return true;
	}
}

void main() {
	coordinate_map world;
	world.add_area(-10, 10, 5, 5, 0, 3, 0, null, "wall", "", "", 1, SOLID);
	walker w(world);
	w.move_forward = true;
	for (int i = 0; i < 300; i++) w.update(1.0 / 60);
	alert("Wall", "Stopped after " + round(-w.position.z, 1) + " meters"); // 5
}
```

Overriding `on_position_changed` replaces the default version, so the check for the ground has to be repeated. To support floors at different heights, find out the height of the floor below the character there and use it instead of 0.

## Example

This program walks a character forward for two seconds, turns it to the right and lets it jump.

```NVGT
#include "basic_character_controller.nvgt"

class player : basic_character_controller {
	int steps = 0;
	player() {
		super();
		rotation_speed = 3.14; // Half a turn per second.
	}
	void on_step_cycle() override {
		steps++; // A game would play a footstep here.
	}
	// The position with z as height, as sounds expect it. North, or yaw 0, is the negative z axis of the controller.
	vector get_sound_position() const property { return vector(position.x, -position.z, position.y); }
}

void simulate(player@ p, float seconds) {
	const float frame = 1.0 / 60;
	for (float t = 0; t < seconds; t += frame) p.update(frame);
}

void main() {
	player p;
	p.move_forward = true;
	simulate(p, 2);
	string info = "After walking for 2 seconds: " + round(p.sound_position.y, 1) + " meters to the north, " + p.steps + " steps";
	p.move_forward = false;
	p.rotate_right_by(90);
	simulate(p, 1);
	info += "\nNow facing " + translate_yaw_to_direction(p.yaw);
	p.jump = true;
	p.update(1.0 / 60);
	p.jump = false;
	simulate(p, 0.5);
	info += "\nHalf a second into the jump: " + round(p.sound_position.z, 1) + " meters above the ground";
	alert("Character", info);
}
```

# Physics Tutorial

## Introduction

In many audio games, the world is a grid of tiles and the game decides itself what happens on each of them. This is easy to understand and entirely sufficient for a side scroller or a role playing game. But suppose that you want a crate to fall off a ledge, a ball to bounce down a corridor or a player who jumps from one moving platform to the next. You could calculate all of this yourself, but it soon gets complicated. A physics engine does it for you. You tell it which objects exist, and it calculates how they fall, collide, bounce and slide.

NVGT contains the Jolt physics engine. This tutorial starts with a single falling ball and ends with a small playground in which you can walk around, jump and push crates.

If all you need is to know whether a player stands on grass or in front of a wall, use a `coordinate_map` instead. It is simpler. Both can also be used in the same game.

## The Parts of a Simulation

There are five kinds of objects you will deal with:

* `physics_world` is the simulation itself. It contains all the bodies and moves them.
* `physics_shape` describes a form, such as a ball with a radius of half a meter.
* A body is an object in the world. It has a shape, a position, a rotation and a speed. There is no body class. When you create one, the world gives you a `physics_body_id`, and you pass this id to the methods of the world.
* `physics_material` describes a surface: how slippery and how bouncy it is, and how it treats sound.
* `physics_character` is a special body for the player or for others who walk around.

## Coordinates and Units

Coordinates work as in the rest of NVGT. The x axis goes from left to right, the y axis from back to front, and the z axis from bottom to top. You can therefore pass positions straight to the functions that play sounds in 3D.

Distances are in meters, time is in seconds and mass is in kilograms. Speeds are thus in meters per second. Gravity is 9.81 meters per second squared downwards, or `vector(0, 0, -9.81)`, unless you change the `gravity` property of the world.

## A Falling Ball

Here is a complete simulation. A ball is dropped from a height of 5 meters, and we find out where it is after each half second.

```NVGT
void main() {
	physics_world world;
	// The floor: 20 by 20 meters wide and 1 meter thick.
	physics_shape@ floor_shape = physics_box_shape_create(vector(10, 10, 0.5));
	world.create_and_add_body(floor_shape, vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	// The ball.
	physics_shape@ ball_shape = physics_sphere_shape_create(0.5);
	physics_body_id ball = world.create_and_add_body(ball_shape, vector(0, 0, 5), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	string result;
	for (int i = 1; i <= 90; i++) {
		world.update(1.0 / 60);
		if (i % 30 == 0) result += "After " + i + " steps the ball is at a height of " + round(world.get_position(ball).z, 1) + "\n";
	}
	alert("Falling", result);
}
```

The result is about 3.7 after half a second, and 0.5 after one and after one and a half seconds. Let's go through the parts.

The box is created with its half extents. These are the distances from its center to its sides, so `vector(10, 10, 0.5)` makes a box of 20 by 20 by 1 meters. The position of a body is the position of its center as well. To have the top of the floor at a height of 0, its center must be half a meter below that. For the same reason the ball comes to rest at 0.5 rather than at 0: its center is one radius above the floor. If something in your game floats above the ground or is stuck in it, this is the first thing to check.

`create_and_add_body()` takes the shape, the position, the rotation, the type of the body and its layer. `IDENTITY_QUATERNION` means that the body isn't rotated. We will look at types and layers in a moment.

Nothing happens until `update()` is called. It moves the simulation forward by the time you give it, here a 60th of a second. There is no need to wait between the calls. As this program doesn't, a second and a half passes in the simulation in next to no time.

## Physics in the Game Loop

In a game, the simulation should run at the same speed as the real time. The obvious way is to measure how long the last iteration of the loop took and to pass that to `update()`. This works, but has disadvantages. The results depend on the speed of the computer, and if the program is held up for a second, objects move so far in a single step that they can pass through walls.

It is better to always use steps of the same size and to do as many of them as the elapsed time requires:

```NVGT
const float STEP = 1.0 / 60;

void main() {
	show_window("Falling ball");
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 0, 50), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	timer frame_timer;
	float unused_time = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		unused_time += frame_timer.elapsed / 1000.0;
		frame_timer.restart();
		if (unused_time > 0.25) unused_time = 0.25; // The program was held up. Don't try to catch up with all of it.
		while (unused_time >= STEP) {
			world.update(STEP);
			unused_time -= STEP;
		}
		if (key_pressed(KEY_SPACE)) screen_reader_speak(round(world.get_position(ball).z, 1) + " meters", true);
	}
}
```

Press space to hear how high the ball is. Time that isn't enough for a whole step is kept for the next iteration, so nothing gets lost.

## Shapes

These functions create the shapes that are available:

* `physics_box_shape_create()`: a box, given by its half extents. Good for floors, walls, crates and doors.
* `physics_sphere_shape_create()`: a ball, given by its radius.
* `physics_capsule_shape_create()`: a cylinder with rounded ends, given by half of the height of the cylinder and the radius. Good for people.
* `physics_cylinder_shape_create()`: a cylinder, such as a barrel.
* `physics_tapered_capsule_shape_create()` and `physics_tapered_cylinder_shape_create()`: the same with ends of different sizes.
* `physics_plane_shape_create()`: a flat surface with everything behind it solid. Good for the ground, as nothing can fall through it.
* `physics_height_field_shape_create()`: terrain, given by a grid of heights.
* `physics_convex_hull_shape_create()`: anything solid without dents, given by its corners, such as a rock or a ramp.
* `physics_mesh_shape_create()`: any other surface, given by triangles.
* `physics_compound_shape_create()`: several of these shapes in one, such as a table.

Capsules and cylinders lie along the y axis. To stand one up, rotate it by a quarter turn around the x axis when you create the body, with `quaternion_from_axis_angle(vector(1, 0, 0), 1.5708)` in place of `IDENTITY_QUATERNION`.

Boxes and cylinders have a further argument, the convex radius. The edges are rounded by this amount, which makes collisions more stable. The default of 5 centimeters is fine for most purposes.

The same shape can be used for as many bodies as you like. You can also ask it questions without any world:

```NVGT
void main() {
	physics_box_shape@ crate = physics_box_shape_create(vector(0.25, 0.25, 0.25));
	string info = "Volume: " + round(crate.volume, 3) + " cubic meters"; // 0.125
	info += "\nMass: " + round(crate.mass, 1) + " kilograms"; // 125
	crate.density = 200;
	info += "\nMass if made of light wood: " + round(crate.mass, 1) + " kilograms"; // 25
	physics_shape@ large = crate.scaled(vector(2, 2, 2));
	info += "\nVolume when twice as large: " + round(large.volume, 3) + " cubic meters"; // 1
	alert("Crate", info);
}
```

The mass is calculated from the volume and the density. The default density is that of water, 1000 kilograms per cubic meter, which is a lot: a crate with sides of half a meter weighs as much as a motorcycle. Set the density before you create the body, as the body takes its mass from the shape at that moment.

## Materials

A material has a friction and a restitution, along with its acoustic properties. Friction determines how soon a sliding object stops. Restitution determines how much of its speed an object keeps when it bounces, from 0 for none to 1 for all of it. The material is the last argument of the functions that create shapes.

Many materials are built in, such as wood, metal, concrete, grass, ice and rubber. `physics_material_get()` returns one by its name. You can also make your own with `physics_material_create()`. This program drops the same ball onto a floor with three different balls to compare them:

```NVGT
float bounce_height(physics_material@ ball_material) {
	physics_world world;
	physics_material@ concrete = physics_material_get("concrete");
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5), 0.05, concrete), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.2, ball_material), vector(0, 0, 2), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	float highest = 0;
	for (int i = 0; i < 180; i++) {
		world.update(1.0 / 60);
		// Only look at the way up, not at the initial fall.
		if (world.get_linear_velocity(ball).z > 0) highest = fmax(highest, world.get_position(ball).z);
	}
	return highest;
}

void main() {
	string result = "Concrete ball: " + round(bounce_height(physics_material_get("concrete")), 2);
	result += "\nRubber ball: " + round(bounce_height(physics_material_get("rubber")), 2);
	result += "\nSuper ball: " + round(bounce_height(physics_material_create(0.8, 0.95, "super ball")), 2);
	alert("Bounce height", result);
}
```

The concrete ball hardly leaves the floor, the rubber ball gets up to about 0.8 meters and the last one almost back to where it came from.

When two bodies touch, the engine combines their materials. For the bounce it uses the higher of the two restitution values. This is why the rubber ball bounces on concrete. For friction it takes the square root of the product, so one slippery surface is enough to make things slide.

You can change these values for a single body later with `set_friction()` and `set_restitution()` of the world.

## Types of Bodies

There are three types of bodies:

* `PHYSICS_BODY_STATIC`: never moves. Use it for the ground, for walls and for everything else that is part of the scenery.
* `PHYSICS_BODY_DYNAMIC`: is moved by the simulation. It falls, and it is pushed around by others. Use it for crates and balls.
* `PHYSICS_BODY_KINEMATIC`: moves only when your program says so, and pushes dynamic bodies out of its way. Nothing can stop it. Use it for lifts, moving platforms and doors.

Then there are two layers. Static bodies belong in `PHYSICS_LAYER_NON_MOVING`, and all the others in `PHYSICS_LAYER_MOVING`, which is the default. Bodies in the first layer aren't checked against each other, as walls don't collide with walls. Don't forget to give this argument for static bodies.

Kinematic bodies are moved with `move_kinematic()`. It takes the position the body should have at the end of the next step, and the length of that step. Here is a lift that carries a crate:

```NVGT
void main() {
	const float STEP = 1.0 / 60;
	physics_world world;
	physics_body_id lift = world.create_and_add_body(physics_box_shape_create(vector(1, 1, 0.1)), vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_KINEMATIC);
	physics_body_id crate = world.create_and_add_body(physics_box_shape_create(vector(0.25, 0.25, 0.25)), vector(0, 0, 0.35), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	float height = 0;
	for (int i = 0; i < 180; i++) {
		height += 1 * STEP; // 1 meter per second.
		world.move_kinematic(lift, vector(0, 0, height), IDENTITY_QUATERNION, STEP);
		world.update(STEP);
	}
	alert("After 3 seconds", "The lift is at " + round(world.get_position(lift).z, 1) + ", the crate at " + round(world.get_position(crate).z, 1)); // 3 and 3.3
}
```

If you used `set_position()` instead, the lift would jump from one place to the next. It would have no speed and would not carry anything properly.

To get rid of a body, call `remove_and_destroy_body()`. Its id is worthless afterwards.

## Setting Things in Motion

There are several ways to move a dynamic body, and it is worth knowing the differences:

* `add_force()` pushes for the duration of the next step. Call it before every step for as long as you want to push. This suits engines and wind.
* `add_impulse()` is a single kick that changes the speed at once. This suits explosions and hits.
* `add_linear_velocity()` changes the speed by the amount you say, no matter how heavy the body is.
* `set_linear_velocity()` replaces the speed, whatever it was before.

Forces and impulses depend on the mass, just like in reality. The change in speed is the impulse divided by the mass. An impulse of 125 gives a crate of 125 kilograms a speed of 1 meter per second, while a grand piano would barely notice. If you apply a force or an impulse and nothing seems to happen, it is most likely too small.

```NVGT
const float STEP = 1.0 / 60;

void main() {
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(100, 100, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	physics_shape@ shape = physics_box_shape_create(vector(0.25, 0.25, 0.25));
	float mass = shape.mass; // 125 kilograms.
	physics_body_id kicked = world.create_and_add_body(shape, vector(0, 0, 0.25), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_body_id pushed = world.create_and_add_body(shape, vector(5, 0, 0.25), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	// Enough for 4 meters per second to the north.
	world.add_impulse(kicked, vector(0, mass * 4, 0));
	string info = "Speed after the kick: " + round(world.get_linear_velocity(kicked).y, 1); // 4
	for (int i = 0; i < 120; i++) {
		// Enough for 4 meters per second more each second, less what the friction takes away.
		world.add_force(pushed, vector(0, mass * 4, 0));
		world.update(STEP);
	}
	info += "\nThe kicked crate is at " + round(world.get_position(kicked).y, 1) + " and moves with " + round(world.get_linear_velocity(kicked).y, 1);
	info += "\nThe pushed crate is at " + round(world.get_position(pushed).y, 1) + " and moves with " + round(world.get_linear_velocity(pushed).y, 1);
	alert("After 2 seconds", info);
}
```

The kicked crate starts fast, but friction stops it after about 4 meters. The pushed one starts slowly and is still gaining speed.

Bodies can also spin. The methods for this are `add_torque()`, `add_angular_impulse()` and `set_angular_velocity()`. They take a vector whose direction is the axis to turn around, so `vector(0, 0, 3.14)` is half a turn per second around the vertical axis.

A body that has come to rest falls asleep after a short while. The engine then leaves it alone until something touches it or until you give it a push. You don't have to do anything about this, but it matters for the collision events below.

## Looking Along a Line

What is the player facing, and how far away is it? Can the guard see the player? Such questions are answered with a ray, an invisible line that ends at the first body it hits. `cast_ray()` takes the starting point and a vector for the direction. The length of that vector is also the length of the ray.

```NVGT
physics_world world;
physics_body_id wall;

void look(vector from, vector direction, string name) {
	physics_body_id hit;
	float fraction;
	if (!world.cast_ray(from, direction, hit, fraction)) {
		alert(name, "Nothing there.");
		return;
	}
	vector point = from + direction * fraction;
	string what = hit == wall ? "The wall" : "Something else";
	alert(name, what + " is " + round(direction.length() * fraction, 1) + " meters away, at " + round(point.x, 1) + ", " + round(point.y, 1));
}

void main() {
	// A wall 4 meters wide and 1 meter thick, 5 meters to the north.
	wall = world.create_and_add_body(physics_box_shape_create(vector(2, 0.5, 2)), vector(0, 5, 2), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	vector ears(0, 0, 1.6);
	look(ears, vector(0, 20, 0), "North"); // The wall is 4.5 meters away.
	look(ears, vector(20, 0, 0), "East"); // Nothing there.
}
```

The fraction says how much of the ray was used, from 0 to 1. Multiply the direction by it and add the result to the starting point to get the point that was hit.

Be careful if the ray starts inside a body, because that body is then the first one to be hit. This happens when you cast a ray from the position of a player who has a body of their own. Start it a little outside of that body, or pass the id of the body as the last argument of `cast_ray()`, which then ignores it.

A ray has no width. To find out whether the player fits through a gap, move a whole shape with `cast_shape()`. To find everything within an area, such as the range of an explosion, use `get_overlapping_bodies()`.

## Characters

You could use a dynamic capsule as the player, but it would fall over and roll away. `physics_character` stays upright. It falls and collides like any other body, but you move it by setting its speed. It also finds out what it is standing on.

```NVGT
const float STEP = 1.0 / 60;

void main() {
	physics_world world;
	world.create_and_add_body(physics_box_shape_create(vector(50, 50, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	// A person 1.8 meters tall with a radius of 0.3 meters.
	physics_character player(world, 1.8, 0.3, vector(0, 0, 0));
	world.update(STEP);
	string info = "On the ground: " + (player.supported ? "yes" : "no");
	// Walk to the north for 2 seconds at 3 meters per second.
	for (int i = 0; i < 120; i++) {
		player.linear_velocity = vector(0, 3, player.linear_velocity.z);
		world.update(STEP);
	}
	info += "\nWalked to " + round(player.position.y, 1);
	// Jump.
	player.linear_velocity = vector(0, 3, 5);
	float highest = 0;
	for (int i = 0; i < 90; i++) {
		player.linear_velocity = vector(0, 3, player.linear_velocity.z);
		world.update(STEP);
		highest = fmax(highest, player.position.z);
	}
	info += "\nHeight of the jump: " + round(highest, 1);
	alert("Player", info);
}
```

The position of a character created with a height and a radius is the point between its feet, not its center. You don't have to add half of its height.

Look at how the speed is set. The z part is the speed at which the character falls or rises, and it is taken over from the current speed. If you set it to 0 in each step, the character would never pick up speed when falling, and it couldn't jump either.

Set the speed in every step while a key is held. As soon as you stop, friction slows the character down.

`supported` tells you whether the character has ground under its feet. Check it before a jump, unless you want players to be able to fly. It is also true on a slope that is too steep to stand on, so compare `ground_state` with `PHYSICS_GROUND_STATE_ON_GROUND` instead if players shouldn't be able to climb steep walls by jumping. More details are available from `ground_state`, `ground_body`, `ground_normal` and `ground_material`. The last one is useful for footsteps. If you give the floors materials with names, `player.ground_material.name` tells you which sound to play. It can be null, so check for that first.

Slopes steeper than `max_slope_angle` can't be stood on. The default is 50 degrees, given in radians. There is no special support for stairs. Low steps are no problem, as the round bottom of the capsule slides over their edge, but with a radius of 0.3 meters, steps of 0.3 meters are a wall. The easiest solution is to put an invisible ramp where the player hears stairs.

A character doesn't know which way it is facing. Keep the direction in a variable of your own. The functions in the rotation.nvgt include help you with that.

## Doors, Ropes and Terrain

So far, bodies only touch each other. With constraints you can connect them, or attach one of them to a place in the world. The world has a method for each kind:

* `create_hinge_constraint()`: a body turns around an axis, like a door.
* `create_slider_constraint()`: it moves along an axis, like a drawer or a lift.
* `create_distance_constraint()`: it hangs from a rope or a spring.
* `create_point_constraint()`: it is held at one point, like a pendulum.
* `create_fixed_constraint()`: it is glued on.
* `create_cone_constraint()`: it is held at one point and can only tilt so far, like a shoulder.
* `create_pulley_constraint()`: a rope over two wheels connects it to another body, like the buckets of a well.
* `create_six_axis_constraint()`: you choose how it can move and turn along each axis.

Each of them takes two bodies. To attach a body to the world itself, give `physics_body_id()` in place of the other. Points and axes are given as they are in the world at that moment.

For a landscape with hills, there is the height field. You give it the height of the ground at the points of a grid, and it makes a surface out of them.

This program has both. A ball rolls down a hill and pushes open a door that stands at the bottom:

```NVGT
void main() {
	physics_world world;
	// The ground: 5 points from left to right and 21 from back to front, 1 meter apart. It falls until y 10 and is flat from there on.
	float[] heights;
	for (int y = 0; y < 21; y++) {
		for (int x = 0; x < 5; x++) heights.insert_last(y < 10 ? (10 - y) * 0.3 : 0.0);
	}
	physics_shape@ ground = physics_height_field_shape_create(heights, 5, 21, 1, vector(-2, 0, 0));
	world.create_and_add_body(ground, vector(0, 0, 0), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	// The door: 1 meter wide and 2 meters high, 1 centimeter above the ground. Its hinges are at x -0.5.
	physics_box_shape@ door_shape = physics_box_shape_create(vector(0.5, 0.05, 1));
	door_shape.density = 100; // 20 kilograms.
	physics_body_id door = world.create_and_add_body(door_shape, vector(0, 12, 1.01), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	physics_hinge_constraint@ hinge = world.create_hinge_constraint(physics_body_id(), door, vector(-0.5, 12, 1.01), vector(0, 0, 1), -1.5, 1.5);
	hinge.max_friction_torque = 2; // So that it doesn't keep swinging.
	// The ball, at the top of the hill.
	physics_body_id ball = world.create_and_add_body(physics_sphere_shape_create(0.25), vector(0.2, 1, 3.1), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	string result;
	bool opened = false;
	for (int i = 1; i <= 300; i++) {
		world.update(1.0 / 60);
		if (!opened and hinge.angle > 0.05) {
			opened = true;
			result += "After " + round(i / 60.0, 1) + " seconds the ball hits the door.\n";
		}
	}
	result += "The door is open by " + round(hinge.angle * 180 / 3.14159, 0) + " degrees.\n";
	result += "The ball is at y " + round(world.get_position(ball).y, 1) + ".";
	alert("Hill", result);
}
```

Hinges and sliders can have a motor, for example to close a door by itself or to move a lift. A constraint can also break: set its `break_force`, and give a function to `set_constraint_listener()` to be told about it. See `physics_constraint` in the reference for all of this.

## Nets, Curtains and Balloons

Everything so far keeps its shape. A soft body doesn't: it consists of many small points, the vertices, which are held together and can bend, stretch and fold. There are functions that describe the most common ones: `physics_soft_body_cloth_create()` for nets, curtains and trampolines, `physics_soft_body_ball_create()` for balloons and beach balls, and `physics_soft_body_rope_create()`. The world turns such a description into a soft body with `create_soft_body()`.

A cloth falls down like anything else unless you pin some of its vertices, which then stay where they are. Pin the upper row of a curtain, or the whole border of a net. You can release them later, which is how you cut down a net or a rope.

In this program a tightrope walker falls into a safety net. What matters for the sounds of a game is when the net is touched, how far it is pushed down, and that it throws the walker up again:

```NVGT
void main() {
	physics_world world;
	// A net of 21 by 21 vertices, which is 5 meters wide, 3 meters above the ground and fixed at its border.
	uint size = 21;
	physics_soft_body_settings@ settings = physics_soft_body_cloth_create(size, size, 0.25, 40);
	settings.edge_compliance = settings.shear_compliance = 0.0001; // Rope that can be stretched a little.
	for (uint i = 0; i < size * size; i++) {
		uint x = i % size, y = i / size;
		if (x == 0 or y == 0 or x == size - 1 or y == size - 1) settings.pin_vertex(i);
	}
	physics_soft_body@ net = world.create_soft_body(settings, vector(0, 0, 3));
	physics_character walker(world, 1.8, 0.3, vector(0, 0, 8));
	string result;
	bool in_net = false;
	float deepest = 0;
	for (int i = 1; i <= 240; i++) {
		world.update(1.0 / 60);
		bool touching = world.were_bodies_in_contact(net.body, walker.body);
		float depth = net.get_contact_depth(walker.body);
		if (depth > deepest) deepest = depth;
		if (touching and !in_net) result += "After " + round(i / 60.0, 1) + " seconds the walker lands in the net.\n"; // The place for a sound.
		if (!touching and in_net) result += "After " + round(i / 60.0, 1) + " seconds it throws them up again.\n";
		in_net = touching;
	}
	result += "The net was pushed down by up to " + round(deepest, 1) + " meters. The walker is now " + round(walker.position.z, 1) + " meters above the ground.";
	alert("Safety net", result);
}
```

Only the vertices of a soft body collide, not what is between them. The distance between the vertices of the net is 0.25 meters and the radius of the walker 0.3, so they can't fall through. A small stone would. The net also needs enough mass, here 40 kilograms, as someone much heavier would push its vertices apart. Use as few vertices as this allows, as each takes time to calculate.

To swing a rope or to pull a curtain aside, move a pinned vertex with `move_vertex()` before each step. For a balloon, lower its `pressure` to let the air out, and compare its `volume` with that at the start to find out how much it is squeezed. The page of `physics_soft_body` in the reference tells what else soft bodies can and can't do.

## Collision Events

To play a sound when a crate hits the floor, you must know when this happens. Give the world up to three functions with `set_contact_listener()`. The first is called when two bodies begin to touch, the second in each step in which they still touch, and the third when they have separated. Pass null for those you don't need.

```NVGT
physics_world world;
physics_body_id crate;
float speed_before = 0;
string events;

void on_contact(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in normal, float depth) {
	if (body1 != crate and body2 != crate) return;
	if (speed_before < 0.5) events += "A gentle touch\n";
	else events += "A hit with " + round(speed_before, 1) + " meters per second\n";
}

void main() {
	world.create_and_add_body(physics_box_shape_create(vector(10, 10, 0.5)), vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	crate = world.create_and_add_body(physics_box_shape_create(vector(0.25, 0.25, 0.25), 0.05, physics_material_get("wood")), vector(0, 0, 3), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.set_contact_listener(on_contact, null, null);
	for (int i = 0; i < 180; i++) {
		speed_before = world.get_linear_velocity(crate).length();
		world.update(1.0 / 60);
	}
	alert("Contacts", events);
}
```

The callbacks are called at the end of `update()`, when the bodies have already bounced off each other. This is why the program notes the speed before each step. It is what tells a crash from a light touch, and a game would use it to choose the volume of the sound. Without such a check you will hear a lot of noise, because a body that comes to rest usually touches the ground several times.

Four more things to know:

* You can't rely on the order of the two bodies, so check both.
* For an area that nothing bumps into, such as a doorway that triggers something, make its body a sensor with `set_sensor()`. The first and third functions then tell you who enters and leaves.
* A sleeping body has no contacts. The third function is therefore also called when a crate that lies on the floor falls asleep, and the first one when it wakes up.
* If your function throws an exception, you won't see an error message. If nothing seems to happen, look there first.

## From Bodies to Game Objects

A callback or a ray gives you a body id. Your game needs to know that this is the goblin with 5 health points. Attach whatever you want to a body with `set_user_data()`, and get it back with `get_user_data()`:

```NVGT
class monster {
	string name;
	int health = 5;
	monster(string name) { this.name = name; }
}

void main() {
	physics_world world;
	monster goblin("goblin");
	physics_body_id body = world.create_and_add_body(physics_sphere_shape_create(0.5), vector(0, 5, 0), IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	world.set_user_data(body, any(@goblin));
	// The player shoots to the north.
	physics_body_id hit;
	float fraction;
	if (world.cast_ray(vector(0, 0, 0), vector(0, 50, 0), hit, fraction)) {
		any@ data = world.get_user_data(hit);
		monster@ target;
		if (@data != null and data.retrieve(@target)) {
			target.health -= 2;
			alert("Hit", "The " + target.name + " has " + goblin.health + " health points left."); // 3
		}
	}
}
```

As a handle was stored, `target` and `goblin` are the same object. Bodies without data, such as walls, return null, which is why this must be checked.

## Putting It All Together

Here is a playground in which you can try everything out. Walk with the arrow keys and jump with space. Press enter to kick what is in front of you, F to place a new crate there, L to hear what is in front of you, and P for your position. The left and right arrow keys step sideways, so you always face north.

```NVGT
const float STEP = 1.0 / 60;
const float WALK_SPEED = 4;
const float JUMP_SPEED = 5;

physics_world world;
physics_character@ player;
physics_shape@ crate_shape;
int crate_count = 0;

void say(string text) {
	screen_reader_speak(text, true);
}

physics_body_id add_static_box(string name, vector center, vector half_extents) {
	physics_body_id id = world.create_and_add_body(physics_box_shape_create(half_extents, 0.05, physics_material_get("concrete")), center, IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	world.set_user_data(id, any(name));
	return id;
}

void add_crate(vector position) {
	physics_body_id id = world.create_and_add_body(crate_shape, position, IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC);
	if (id.is_invalid) return; // The world is full.
	crate_count++;
	world.set_user_data(id, any("crate " + crate_count));
}

string name_of(physics_body_id body) {
	any@ data = world.get_user_data(body);
	string name;
	if (@data != null and data.retrieve(name)) return name;
	return "something";
}

void setup_world() {
	add_static_box("floor", vector(0, 0, -0.5), vector(20, 20, 0.5));
	add_static_box("north wall", vector(0, 20.5, 1.5), vector(21, 0.5, 1.5));
	add_static_box("south wall", vector(0, -20.5, 1.5), vector(21, 0.5, 1.5));
	add_static_box("east wall", vector(20.5, 0, 1.5), vector(0.5, 20, 1.5));
	add_static_box("west wall", vector(-20.5, 0, 1.5), vector(0.5, 20, 1.5));
	add_static_box("low platform", vector(5, 5, 0.4), vector(2, 2, 0.4)); // Jump onto it.
	physics_box_shape@ box = physics_box_shape_create(vector(0.4, 0.4, 0.4), 0.05, physics_material_get("wood"));
	box.density = 100;
	@crate_shape = box;
	for (int i = 0; i < 10; i++) add_crate(vector(random(-15, 15), random(3, 15), 3));
	@player = physics_character(world, 1.8, 0.3, vector(0, 0, 0));
}

// Find the body in front of the player, up to 3 meters away.
bool look_ahead(physics_body_id&out body, float&out distance) {
	vector direction(0, 3, 0);
	vector start = player.position + vector(0, 0.35, 0.5); // Just outside of the player's own body, at knee height.
	float fraction;
	if (!world.cast_ray(start, direction, body, fraction)) return false;
	distance = fraction * direction.length();
	return true;
}

void handle_actions() {
	if (key_pressed(KEY_SPACE) and player.supported) player.linear_velocity = player.linear_velocity + vector(0, 0, JUMP_SPEED);
	if (key_pressed(KEY_P)) say(round(player.position.x, 1) + ", " + round(player.position.y, 1) + ", " + round(player.position.z, 1));
	if (key_pressed(KEY_F)) {
		add_crate(player.position + vector(0, 1.5, 1));
		say("Crate " + crate_count);
	}
	physics_body_id body;
	float distance;
	if (key_pressed(KEY_L)) {
		if (look_ahead(body, distance)) say(name_of(body) + ", " + round(distance, 1) + " meters");
		else say("Nothing");
	}
	if (key_pressed(KEY_RETURN)) {
		if (look_ahead(body, distance) and distance < 1) {
			world.add_linear_velocity(body, vector(0, 6, 2)); // Has no effect on walls.
			say("You kick " + name_of(body));
		} else say("You kick the air");
	}
}

void walk() {
	vector direction(0, 0, 0);
	if (key_down(KEY_UP)) direction.y += 1;
	if (key_down(KEY_DOWN)) direction.y -= 1;
	if (key_down(KEY_RIGHT)) direction.x += 1;
	if (key_down(KEY_LEFT)) direction.x -= 1;
	if (direction.length() > 0) direction.normalize(); // Otherwise walking diagonally would be faster.
	player.linear_velocity = vector(direction.x * WALK_SPEED, direction.y * WALK_SPEED, player.linear_velocity.z);
}

void main() {
	setup_world();
	show_window("Playground");
	timer frame_timer;
	float unused_time = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		handle_actions();
		unused_time += frame_timer.elapsed / 1000.0;
		frame_timer.restart();
		if (unused_time > 0.25) unused_time = 0.25;
		while (unused_time >= STEP) {
			walk();
			world.update(STEP);
			unused_time -= STEP;
		}
	}
}
```

The kick uses `add_linear_velocity()`, so it works in the same way whatever the crates weigh. Note where the ray starts in `look_ahead()`: 0.35 meters in front of the player, whose radius is 0.3.

Here are a few ideas for what to add: footsteps that depend on `ground_material`, a sound for crates that hit something, a lift, and a goal area in which the player must collect all the crates.

## Physics and Sound

When a body makes a sound, move the sound along with it. After the simulation steps, pass the result of `get_position()` to the sound or its mixer. Move the listener to the position of the player's head in the same way.

A shape can also be given to `mixer::set_shape()`. The sound is then heard from the nearest point of the shape rather than from its center, which suits large sources such as a river. If you have the nvgt_phonon plugin, its `sound_environment` can use the physics world to muffle sounds behind walls and to calculate reflections. The acoustic properties of the materials are used for this. See the Audio and 3D Spatialization Tutorial.

## When Something Goes Wrong

* Objects fall through the floor: the floor may be too thin, the steps too large, or the object was created inside the floor. Use thick floors or a plane shape.
* A body doesn't appear at all: check `is_invalid` of the returned id. The world holds 1024 bodies unless you ask for more when you create it. A plane shape can't be used for a dynamic body.
* Pushes have no effect: the force or impulse is too small for the mass, or the body is static.
* The player can't move or jump: you may be overwriting the z part of the speed, or you may be setting the speed only once instead of in every step.
* A ray always hits something at a distance of 0: it starts inside a body, probably that of the player.
* Everything feels like on the moon: check that you use meters. A room 100 units wide is a hall in which everything seems to fall slowly.

The reference pages for `physics_world`, `physics_shape`, `physics_character` and `physics_material` describe all the methods and properties, including many that weren't mentioned here.

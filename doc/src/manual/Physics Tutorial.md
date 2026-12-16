# Physics Tutorial

## Introduction

NVGT integrates the Jolt Physics engine, a high-performance physics simulation library that provides rigid body dynamics, collision detection, and character controllers. Physics simulation is essential for creating realistic game worlds where objects fall, collide, bounce, and interact naturally.

This tutorial covers the fundamentals of physics in NVGT, from creating basic shapes and bodies to building interactive 3D environments. Physics can also integrate with NVGT's audio system through the `sound_environment` class for realistic acoustic simulation.

## Core Concepts

Before diving into code, let's understand the key components:

* **physics_world**: The container for all physics simulation. It manages bodies, performs collision detection, and steps the simulation forward.
* **physics_shape**: Defines the geometric form used for collision detection (boxes, spheres, capsules, etc.).
* **physics_body**: A rigid body in the simulation with position, rotation, velocity, and mass.
* **physics_material**: Defines surface properties like friction and restitution (bounciness).
* **physics_character**: A specialized controller for player movement with stairs, slopes, and collision handling.

## Coordinate System

NVGT's physics system uses a right-handed coordinate system:

* **X-axis**: Left/Right
* **Y-axis**: Forward/Backward
* **Z-axis**: Up/Down (gravity typically points in -Z direction)

This matches NVGT's audio system coordinate conventions, making it easy to integrate physics-based positioning with 3D audio.

## Creating a Physics World

Every physics simulation begins with a `physics_world`:

```nvgt
void main() {
	show_window("Physics Demo");
	
	physics_world world;
	
	// Set gravity (pointing down in -Z direction)
	world.gravity = vector(0, 0, -9.81);
	
	// Main loop
	timer t;
	while (true) {
		wait(5);
		
		// Step the simulation with the elapsed time
		float delta_time = t.elapsed / 1000.0;
		t.restart();
		
		// Step at most 1/30th of a second to avoid instability
		world.update(delta_time < 0.033 ? delta_time : 0.033);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## Physics Shapes

Shapes define the collision geometry of objects. NVGT provides several primitive shapes:

### Box Shape

```nvgt
// Create a box with half-extents (half width, half depth, half height)
// A half-extent of (1, 1, 1) creates a 2x2x2 meter box
physics_shape@ box = physics_box_shape_create(
	vector(1, 1, 0.5), // Half-extents: 2m x 2m x 1m tall
	0.05               // Convex radius for collision smoothing
);
```

### Sphere Shape

```nvgt
// Create a sphere with the given radius
physics_shape@ ball = physics_sphere_shape_create(0.5); // 0.5m radius
```

### Capsule Shape

```nvgt
// Create a capsule (cylinder with hemispherical ends)
// Great for character controllers
physics_shape@ capsule = physics_capsule_shape_create(
	0.9,  // Half-height of the cylindrical part
	0.3   // Radius
);
```

### Cylinder Shape

```nvgt
physics_shape@ cylinder = physics_cylinder_shape_create(
	1.0,  // Half-height
	0.5,  // Radius
	0.05  // Convex radius
);
```

### Plane Shape

```nvgt
// Create an infinite plane (useful for floors)
// The plane normal points in the direction objects should be on
plane p; // Default is Z-up plane at origin
physics_shape@ floor = physics_plane_shape_create(p, 100); // 100m half-extent
```

### Shape Properties

```nvgt
physics_shape@ box = physics_box_shape_create(vector(1, 1, 1), 0.05);

// Get shape information
float volume = box.volume;
float mass = box.mass;
vector center = box.center_of_mass;
bool must_be_static = box.must_be_static; // True for planes

// Scale a shape
physics_shape@ big_box = box.scaled(vector(2, 2, 2));
```

## Physics Materials

Materials define how surfaces interact:

```nvgt
// Get a built-in material by name
physics_material@ concrete = physics_material_get("concrete");
physics_material@ wood = physics_material_get("wood");
physics_material@ metal = physics_material_get("metal");
physics_material@ rubber = physics_material_get("rubber");

// Create a custom material
physics_material@ custom = physics_material_create(
	0.7,       // Friction (0-1, higher = more grip)
	0.3,       // Restitution (0-1, higher = more bounce)
	"bouncy"   // Name
);
```

### Built-in Materials

NVGT includes many preset materials with realistic friction, restitution, and acoustic properties:

| Material | Friction | Restitution | Description |
|----------|----------|-------------|-------------|
| generic | 0.50 | 0.10 | Default material |
| concrete | 0.60 | 0.10 | Hard, rough surface |
| wood | 0.50 | 0.20 | Medium grip, slight bounce |
| metal | 0.40 | 0.30 | Smooth, somewhat bouncy |
| rubber | 0.90 | 0.60 | High grip, very bouncy |
| ice | 0.05 | 0.10 | Very slippery |
| sand | 0.60 | 0.00 | Soft, no bounce |
| glass | 0.40 | 0.30 | Smooth surface |
| carpet | 0.70 | 0.05 | High friction, absorbs impact |

## Creating Bodies

Bodies are the objects that actually participate in the simulation:

### Body Types

* **PHYSICS_BODY_STATIC**: Never moves, used for terrain and walls
* **PHYSICS_BODY_DYNAMIC**: Fully simulated, affected by forces and gravity
* **PHYSICS_BODY_KINEMATIC**: Moves only when explicitly controlled, not affected by forces

### Object Layers

Bodies are assigned to layers for collision filtering:

* **PHYSICS_LAYER_NON_MOVING**: For static objects
* **PHYSICS_LAYER_MOVING**: For dynamic and kinematic objects

### Creating a Static Floor

```nvgt
void main() {
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Create a floor
	physics_material@ concrete = physics_material_get("concrete");
	physics_shape@ floor_shape = physics_box_shape_create(
		vector(50, 50, 0.5), 0.05, concrete
	);
	
	physics_body_id floor = world.create_and_add_body(
		floor_shape,
		vector(0, 0, -0.5),    // Position (center of box, so top is at z=0)
		IDENTITY_QUATERNION,   // No rotation
		PHYSICS_BODY_STATIC,
		PHYSICS_LAYER_NON_MOVING
	);
	
	// ... rest of simulation
}
```

### Creating a Dynamic Object

```nvgt
void main() {
	show_window("Falling Box");
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Floor
	physics_shape@ floor_shape = physics_box_shape_create(vector(10, 10, 0.5), 0.05);
	world.create_and_add_body(floor_shape, vector(0, 0, -0.5),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	// Falling box
	physics_shape@ box_shape = physics_box_shape_create(vector(0.5, 0.5, 0.5), 0.05);
	physics_body_id box = world.create_and_add_body(
		box_shape,
		vector(0, 0, 10),      // Start 10 meters up
		IDENTITY_QUATERNION,
		PHYSICS_BODY_DYNAMIC,
		PHYSICS_LAYER_MOVING
	);
	
	timer t;
	while (true) {
		wait(5);
		
		float dt = t.elapsed / 1000.0;
		t.restart();
		world.update(dt < 0.033 ? dt : 0.033);
		
		// Get the box position
		vector pos = world.get_position(box);
		println("Box Z: " + pos.z);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## Applying Forces and Impulses

You can interact with dynamic bodies by applying forces:

```nvgt
void main() {
	show_window("Forces Demo");
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Create floor and ball
	physics_shape@ floor = physics_box_shape_create(vector(10, 10, 0.5), 0.05);
	world.create_and_add_body(floor, vector(0, 0, -0.5),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	physics_shape@ ball_shape = physics_sphere_shape_create(0.5);
	physics_body_id ball = world.create_and_add_body(ball_shape, vector(0, 0, 1),
		IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC, PHYSICS_LAYER_MOVING);
	
	timer t;
	while (true) {
		wait(5);
		
		float dt = t.elapsed / 1000.0;
		t.restart();
		
		// Apply force when pressing arrow keys
		// Force is continuous - apply every frame
		if (key_down(KEY_UP)) world.add_force(ball, vector(0, 50, 0));
		if (key_down(KEY_DOWN)) world.add_force(ball, vector(0, -50, 0));
		if (key_down(KEY_LEFT)) world.add_force(ball, vector(-50, 0, 0));
		if (key_down(KEY_RIGHT)) world.add_force(ball, vector(50, 0, 0));
		
		// Apply impulse for instant velocity change (like a kick)
		if (key_pressed(KEY_SPACE)) {
			world.add_impulse(ball, vector(0, 0, 10)); // Jump!
		}
		
		world.update(dt < 0.033 ? dt : 0.033);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Force vs Impulse

* **Force**: Applied continuously over time, affected by mass. Use for things like wind or thrusters.
* **Impulse**: Instant change in momentum, like a collision or explosion. Use for jumps, hits, and explosions.

## Velocity Control

You can directly manipulate body velocities:

```nvgt
// Get current velocity
vector velocity = world.get_linear_velocity(body);
vector angular = world.get_angular_velocity(body);

// Set velocity directly
world.set_linear_velocity(body, vector(5, 0, 0)); // Move right at 5 m/s
world.set_angular_velocity(body, vector(0, 0, 3.14)); // Spin around Z
```

## Raycasting

Raycasting finds objects along a line, useful for line-of-sight checks, shooting, and more:

```nvgt
void main() {
	show_window("Raycast Demo");
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Create some obstacles
	physics_shape@ wall_shape = physics_box_shape_create(vector(2, 0.5, 2), 0.05);
	world.create_and_add_body(wall_shape, vector(0, 5, 2),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	while (true) {
		wait(5);
		
		// Cast a ray from the origin forward (direction magnitude is the max distance)
		vector origin(0, 0, 1);
		vector direction(0, 100, 0);
		
		physics_body_id hit_body;
		float hit_fraction = 0;
		if (world.cast_ray(origin, direction, hit_body, hit_fraction)) {
			println("Hit at distance: " + (hit_fraction * 100.0));
			// hit_body contains the physics_body_id that was hit
			// origin + direction * hit_fraction gives the hit point
		} else {
			println("No hit");
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## Character Controllers

For player movement, NVGT provides `physics_character`, a specialized controller that handles:

* Walking on surfaces
* Climbing stairs
* Sliding on slopes
* Collision with walls and obstacles

```nvgt
void main() {
	show_window("Character Controller");
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Create a floor
	physics_shape@ floor = physics_box_shape_create(vector(50, 50, 0.5), 0.05);
	world.create_and_add_body(floor, vector(0, 0, -0.5),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	// Create stairs
	for (int i = 0; i < 10; i++) {
		physics_shape@ step = physics_box_shape_create(vector(2, 0.5, 0.1), 0.05);
		world.create_and_add_body(step, vector(0, 5 + i * 0.5, i * 0.2),
			IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	}
	
	// Create the character controller
	// Parameters: world, height, radius, starting position
	physics_character@ player = physics_character(world, 1.8, 0.3, vector(0, 0, 0.1));
	
	timer t;
	while (true) {
		wait(5);
		
		float dt = t.elapsed / 1000.0;
		t.restart();
		
		// Get movement input
		vector move_direction(0, 0, 0);
		if (key_down(KEY_W) or key_down(KEY_UP)) move_direction.y += 1;
		if (key_down(KEY_S) or key_down(KEY_DOWN)) move_direction.y -= 1;
		if (key_down(KEY_A) or key_down(KEY_LEFT)) move_direction.x -= 1;
		if (key_down(KEY_D) or key_down(KEY_RIGHT)) move_direction.x += 1;
		
		// Normalize and scale by speed
		if (move_direction.length() > 0) {
			move_direction.normalize();
			move_direction *= 5; // 5 meters per second
		}
		
		// Jump
		if (key_pressed(KEY_SPACE) and player.supported) {
			player.linear_velocity = player.linear_velocity + vector(0, 0, 5);
		}
		
		// Update the character
		player.linear_velocity = vector(move_direction.x, move_direction.y, player.linear_velocity.z);
		
		// Step physics (updates characters automatically)
		world.update(dt < 0.033 ? dt : 0.033);
		
		// Get position for audio or other systems
		vector pos = player.position;
		println("Player position: " + pos.x + ", " + pos.y + ", " + pos.z);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Character Properties

```nvgt
physics_character@ c = physics_character(world, height, radius, start_pos);

// Check ground state
bool grounded = c.supported; // or c.ground_state == PHYSICS_GROUND_STATE_ON_GROUND

// Get/set position and velocity
vector pos = c.position;
vector vel = c.linear_velocity;
c.linear_velocity = new_velocity;

// For audio integration: characters can be acoustically transparent
// so their own footstep sounds pass through them
c.acoustically_transparent = true;
```

## Collision Events

You can receive callbacks when bodies collide:

```nvgt
physics_world world;

// Set up collision callbacks
world.set_contact_listener(on_collision, null, null);

void on_collision(const physics_body_id&in body1, const physics_body_id&in body2, 
                  const vector&in normal, float depth) {
	println("Collision detected!");
	println("Impact normal: " + normal.x + ", " + normal.y + ", " + normal.z);
	println("Penetration depth: " + depth);
	
	// Play collision sound, trigger damage, etc.
}
```

## User Data

You can attach custom data to bodies for game logic:

```nvgt
// When creating a body, store an identifier
physics_body_id enemy = world.create_and_add_body(...);
world.set_user_data(enemy, any("enemy_id_42"));

// In collision callback, retrieve the data
any@ data = world.get_user_data(body);
string id;
if (data.retrieve(id)) {
	println("Hit: " + id);
}
```

## Complete Example: Physics Playground

Here's a complete example combining multiple physics concepts:

```nvgt
#include "speech.nvgt"

physics_world world;
physics_character@ player;
physics_body_id[] boxes;

void main() {
	show_window("Physics Playground");
	setup_world();
	
	timer t;
	while (true) {
		wait(5);
		
		float dt = t.elapsed / 1000.0;
		t.restart();
		
		handle_input(dt);
		world.update(dt < 0.033 ? dt : 0.033);
		
		// Report position
		if (key_pressed(KEY_P)) {
			vector pos = player.position;
			speak("Position: " + round(pos.x, 1) + ", " + round(pos.y, 1) + ", " + round(pos.z, 1));
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}

void setup_world() {
	world.gravity = vector(0, 0, -9.81);
	
	// Materials
	physics_material@ concrete = physics_material_get("concrete");
	physics_material@ wood = physics_material_get("wood");
	
	// Floor
	physics_shape@ floor = physics_box_shape_create(vector(50, 50, 0.5), 0.05, concrete);
	world.create_and_add_body(floor, vector(0, 0, -0.5),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	// Walls around the perimeter
	physics_shape@ wall = physics_box_shape_create(vector(50, 1, 3), 0.05, concrete);
	world.create_and_add_body(wall, vector(0, 50, 3),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	world.create_and_add_body(wall, vector(0, -50, 3),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	physics_shape@ wall2 = physics_box_shape_create(vector(1, 50, 3), 0.05, concrete);
	world.create_and_add_body(wall2, vector(50, 0, 3),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	world.create_and_add_body(wall2, vector(-50, 0, 3),
		IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING);
	
	// Scatter some boxes
	physics_shape@ box_shape = physics_box_shape_create(vector(0.5, 0.5, 0.5), 0.05, wood);
	for (int i = 0; i < 20; i++) {
		float x = random(-20, 20);
		float y = random(-20, 20);
		boxes.insert_last(world.create_and_add_body(
			box_shape, vector(x, y, 0.5),
			IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC, PHYSICS_LAYER_MOVING
		));
	}
	
	// Player character
	@player = physics_character(world, 1.8, 0.3, vector(0, 0, 0.1));
	player.acoustically_transparent = true;
}

void handle_input(float dt) {
	// Movement
	vector move(0, 0, 0);
	if (key_down(KEY_W)) move.y += 1;
	if (key_down(KEY_S)) move.y -= 1;
	if (key_down(KEY_A)) move.x -= 1;
	if (key_down(KEY_D)) move.x += 1;
	
	if (move.length() > 0) {
		move.normalize();
		move *= 5;
	}
	
	// Jump
	float vertical = player.linear_velocity.z;
	if (key_pressed(KEY_SPACE) and player.supported) {
		vertical = 5;
	}
	
	player.linear_velocity = vector(move.x, move.y, vertical);
	
	// Push boxes with a raycast
	if (key_pressed(KEY_E)) {
		physics_body_id hit_body;
		float hit_fraction = 0;
		vector pos = player.position;
		if (world.cast_ray(pos, vector(0, 3, 0), hit_body, hit_fraction)) {
			world.add_impulse(hit_body, vector(0, 20, 5));
			speak("Push!");
		}
	}
	
	// Spawn new box
	if (key_pressed(KEY_F)) {
		vector pos = player.position;
		physics_shape@ box = physics_box_shape_create(vector(0.5, 0.5, 0.5), 0.05);
		boxes.insert_last(world.create_and_add_body(
			box, vector(pos.x, pos.y + 2, pos.z + 1),
			IDENTITY_QUATERNION, PHYSICS_BODY_DYNAMIC, PHYSICS_LAYER_MOVING
		));
		speak("Box spawned");
	}
}
```

## Integration with Audio

Physics shapes can be used as sound shapes for spatial audio:

```nvgt
physics_shape@ room = physics_box_shape_create(vector(5, 5, 3), 0.05);
mixer@ ambient = mixer();
ambient.set_position_3d(0, 0, 1.5);
ambient.set_shape(room); // The sound fills this box region
```

For full acoustic simulation with occlusion and reflections, see the Audio and 3D Spatialization Tutorial's section on `sound_environment`.

## Performance Tips

1. **Use simple shapes**: Primitive shapes (boxes, spheres, capsules) are much faster than complex meshes.

2. **Static bodies are free**: Static bodies don't cost simulation time, so use them generously for terrain and structures.

3. **Limit dynamic bodies**: Each dynamic body costs simulation time. Pool and reuse them when possible.

4. **Appropriate step size**: Don't step the simulation more than necessary. 60 Hz (0.016s) is usually sufficient.

5. **Layer filtering**: Use layers to avoid unnecessary collision checks between objects that shouldn't interact.

## Conclusion

NVGT's physics system provides a solid foundation for creating interactive 3D worlds. From simple falling objects to complex character controllers, the Jolt Physics integration handles the mathematics of motion and collision while you focus on game design.

For more details on specific classes and methods, consult the reference documentation for `physics_world`, `physics_shape`, `physics_character`, and related types.

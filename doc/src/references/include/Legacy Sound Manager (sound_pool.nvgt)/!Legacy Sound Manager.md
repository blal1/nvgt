# Legacy Sound Manager
The sound pool plays the sounds of a one, two or three dimensional game world and keeps them positioned around the player. It comes from BGT, where it was the usual way to make a map audible, and most BGT code that uses it works with few changes.

`#include "sound_pool.nvgt"`

## How it works
You create one `sound_pool` object, usually for as long as a map is loaded. Each call to one of its play methods loads a sound into a free slot and returns the number of that slot. Keep this number if you want to move, pause or destroy the sound later. In your game loop, call `update_listener_1d()`, `update_listener_2d()` or `update_listener_3d()` with the player's position so that everything is heard from the right place.

Positions are in the units of your map, usually tiles. X increases to the right (east) and y increases forward (north). Z increases upward. If y is the vertical axis in your game, as in a side-scroller, set `sound_pool_default_y_elevation` to true.

## Rotation
The rotation argument of every method is the direction that the listener faces, in radians, clockwise from north. The `calculate_theta()` function converts degrees to radians. It is part of the rotation.nvgt include, which sound_pool.nvgt includes for you, along with `move()`, `turnleft()` and `turnright()`.

## Example
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Find the campfire");
	sound_pool pool;
	pool.max_distance = 40; // Tiles. Sounds further away than this are not heard.
	vector me(0, 0, 0);
	double facing = 0; // Degrees, 0 is north and 90 is east.
	int fire = pool.play_2d("campfire.ogg", me.x, me.y, 10, 15, calculate_theta(facing), true);
	timer step_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) facing = turnleft(facing, 45);
		if (key_pressed(KEY_RIGHT)) facing = turnright(facing, 45);
		if (key_down(KEY_UP) and step_timer.elapsed >= 300) {
			step_timer.restart();
			me = move(me.x, me.y, facing);
			pool.play_stationary("step.ogg", false);
		}
		if (key_pressed(KEY_DELETE)) pool.destroy_sound(fire); // Put the fire out.
		pool.update_listener_2d(me.x, me.y, calculate_theta(facing));
	}
}
```

## The listener of the engine
The pool works out for itself where each sound is as seen from the player, and places it around the point 0, 0, 0. This only works while the listener of the sound engine stays at that point and faces north, which it does by default. So don't call `set_listener_position()` or `set_listener_direction()` of `sound_default_engine` in a game that uses a sound pool: every sound of the pool would be displaced or even inaudible.

## Slot numbers
When a sound that does not loop has finished, its slot is free and the next sound may take it. The number you kept then belongs to a different sound. If you need to refer to a non-looping sound after starting it, pass true for the persistent argument. The slot then stays yours until you call `destroy_sound()`. Looping sounds always keep their slot until they are destroyed.

## Differences from BGT
* `pan_step` and `volume_step` keep their names but no longer mean a fixed amount of pan and decibels per tile. They are passed to the engine as the directional attenuation factor and the rolloff of each sound, so maps tuned for BGT may need new values.
* Sounds are positioned with HRTF unless the `hrtf` property is set to false.
* There are 3 dimensional versions of the play and update methods, and a rotation for the listener.
* Sounds can be given an owner, so that all sounds made by one object can be moved or destroyed together. See `set_sound_owner()`.
* A pool can send its sounds to a mixer with the `mixer` property.
* Volumes are the same as in BGT: 0 is the original volume and -100 is silent.
* The fx arguments are accepted so that older code compiles, but they do nothing with the current sound engine.

For the version of this class that goes with the older BASS sound system, see the legacy_sound_pool.nvgt include.

## Learning more
The cookbook article Positional Audio with the Sound Pool builds up a small game world step by step, from a corridor to three dimensions, with sounds that it creates itself.

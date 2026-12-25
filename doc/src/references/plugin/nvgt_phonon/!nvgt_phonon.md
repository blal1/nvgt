# nvgt_phonon
The nvgt_phonon plugin brings Steam Audio's world simulation to NVGT. Its main feature is the sound_environment class, which makes sounds in a physics_world sound like they are really there, muffled and quieter behind walls, sometimes heard through them, and with reverb that fits the size and materials of the room. It also provides Steam Audio's HRTF as an alternative to NVGT's built in one, and a phonon_binaural_node for applying it manually.

NVGT's own HRTF, used by `set_sound_global_hrtf()`, is derived from the Synthizer library by Austin Hicks (camlorn) and needs no plugin. You only need this plugin if you want sound_environment or Steam Audio's HRTF specifically.

To activate it, add the following line to your script:

`#pragma plugin nvgt_phonon`

A compiled game that uses the plugin will ship with the plugin's library (nvgt_phonon) and, where Steam Audio is built as a shared library (rare these days), with phonon too. See the section about shared libraries in the documentation on compiling your project for distribution if in doubt of what might get distributed with a game. If you are an advanced user who does not want to ship nvgt_phonon.dll or libnvgt_phonon.so with your games, you can compile the plugin statically instead.

The plugin adds these to the script engine:
* the `sound_environment` and `sound_environment_source` classes, with the `sound_environment_reflection_type` and `sound_environment_occlusion_type` enums,
* the `audio_panner_phonon_hrtf` and `audio_attenuator_phonon` values for selecting Steam Audio's panner and attenuator,
* the `phonon_binaural_node` class.

## Requirements
The plugin works on all platforms except iOS, where games can't load plugins. Call `update()` of your `sound_environment` in every pass of your game loop. The simulation and the audio effects run in other threads. If you only select the panner or attenuator, or use a `phonon_binaural_node`, there is nothing to call.

Steam Audio is under the Apache License 2.0, which allows its use in commercial games. When you distribute a game with this plugin, include the text of that license and the notices of the libraries that Steam Audio contains. They are in the file 3rd_party_licenses.html in the lib directory of NVGT, see the section on crediting open source libraries in the documentation on compiling your project for distribution.

## Quick Start Example
This example demonstrates the basic workflow: create a physics world with some geometry, set up a sound_environment, and play a sound that responds to walls.

```NVGT
#pragma plugin nvgt_phonon
void main() {
	show_window("Sound Environment Demo");
	
	// Create a physics world with a floor and a wall
	physics_world world;
	// Floor (concrete)
	world.create_and_add_body(
		physics_box_shape_create(vector(20, 20, 0.5), 0.05, physics_material_get("concrete")),
		vector(0, 0, -0.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING
	);
	// Wall splitting the room (brick)
	world.create_and_add_body(
		physics_box_shape_create(vector(0.2, 10, 3), 0.05, physics_material_get("brick")),
		vector(0, 0, 1.5), IDENTITY_QUATERNION, PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING
	);
	
	// Create the sound environment and connect it to the physics world
	sound_environment env;
	env.set_raycaster(world);
	
	// Position the listener
	float lx = -5, ly = 0, lz = 1.5;
	sound_default_engine.set_listener_position(0, lx, ly, lz);
	
	// Create a sound through the environment (auto-attaches it)
	sound@ s = env.new_sound();
	s.load("music.ogg"); // Replace with your audio file
	s.set_position_3d(5, 0, 1.5); // On the other side of the wall
	s.play_looped();
	
	// Get source info for debugging
	sound_environment_source@ info = env.get_source(s);
	
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		
		// Move listener with arrow keys
		if (key_repeating(KEY_LEFT)) lx -= 0.1;
		if (key_repeating(KEY_RIGHT)) lx += 0.1;
		if (key_repeating(KEY_UP)) ly += 0.1;
		if (key_repeating(KEY_DOWN)) ly -= 0.1;
		sound_default_engine.set_listener_position(0, lx, ly, lz);
		
		// Update the environment simulation
		env.update();
		
		// Press O to hear current occlusion value
		if (key_pressed(KEY_O)) {
			screen_reader_speak("Occlusion: " + round(info.occlusion * 100, 0) + "%", true);
		}
		
		// Press C for coordinates
		if (key_pressed(KEY_C)) {
			screen_reader_speak(round(lx, 1) + ", " + round(ly, 1), true);
		}
	}
}
```

Move around with arrow keys and notice how the sound changes when you're on the same side of the wall versus the opposite side. Press O to hear the current occlusion percentage.

# Audio and 3D Spatialization Tutorial

## Introduction

NVGT provides a powerful and comprehensive audio system built on miniaudio, with optional Steam Audio integration for realistic 3D spatial audio. This tutorial covers everything from playing simple sounds to creating immersive audio environments with HRTF (Head-Related Transfer Function), reverb, occlusion, and reflections.

The audio system is designed to be accessible and intuitive while still offering professional-grade features for those who need them. Whether you're making a simple audio game or a complex 3D simulation, NVGT's audio APIs have you covered.

## Basic Audio Concepts

Before diving into code, let's understand the key components of NVGT's audio system:

* **audio_engine**: The central component that manages all audio processing. NVGT provides a default global engine, but you can create custom engines for special purposes.
* **sound**: Represents a single audio source that can be played, positioned, and controlled.
* **mixer**: Groups sounds together for collective volume control, effects processing, and bus routing.
* **audio_node_chain**: Allows inserting DSP (Digital Signal Processing) effects into the audio path.
* **audio_decoder**: Reads and decodes audio files into raw PCM data.
* **sound_environment**: Provides Steam Audio integration for realistic room simulation, occlusion, and reflections.

## Playing Your First Sound

The simplest way to play audio in NVGT is with the global `sound_play` function:

```nvgt
void main() {
	show_window("Audio Demo");
	sound@ s = sound_play("explosion.ogg");
	// Wait for the sound to finish
	while (s.playing) wait(5);
}
```

This loads the sound, plays it immediately, and returns a handle you can use to control it. The sound automatically cleans up when it finishes playing.

## The sound Class

For more control, you can create and manage sound objects directly:

```nvgt
void main() {
	show_window("Sound Control Demo");
	sound s;
	
	// Load a sound file
	if (!s.load("music.ogg")) {
		alert("Error", "Failed to load sound");
		return;
	}
	
	// Wait for asynchronous loading to complete
	while (!s.load_complete) wait(5);
	
	// Set properties before playing
	s.volume = -6.0; // Volume in decibels
	s.pitch = 1.0;   // Normal pitch
	s.pan = 0.0;     // Center pan
	
	// Play the sound
	s.play();
	
	// Main loop with controls
	while (true) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			if (s.playing) s.pause();
			else s.play();
		}
		if (key_pressed(KEY_LEFT)) s.pitch -= 0.1;
		if (key_pressed(KEY_RIGHT)) s.pitch += 0.1;
		if (key_pressed(KEY_UP)) s.volume += 1.0;
		if (key_pressed(KEY_DOWN)) s.volume -= 1.0;
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Loading Methods

The `sound` class provides several ways to load audio:

* `load(filename)`: Load an entire sound file into memory (best for short sounds).
* `stream(filename)`: Stream from disk (best for long music files).
* `stream_url(url)`: Stream from a network URL.
* `load_pcm(data, sample_rate, channels)`: Load raw PCM data from memory.

```nvgt
void main() {
	show_window("Loading Methods");
	sound short_sfx;
	sound music;
	
	// Load short sound effects into memory for low-latency playback
	short_sfx.load("footstep.wav");
	
	// Stream long music to save memory
	music.stream("background_music.ogg");
	
	while (!short_sfx.load_complete or !music.load_complete) wait(5);
	music.play_looped();
	
	while (true) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			short_sfx.seek(0); // Restart from beginning
			short_sfx.play();
		}
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Essential sound Properties

| Property | Type | Description |
|----------|------|-------------|
| `playing` | bool | True if the sound is currently playing |
| `paused` | bool | True if the sound is paused |
| `volume` | float | Volume in decibels (0.0 is full volume) |
| `pitch` | float | Playback speed multiplier (1.0 is normal) |
| `pan` | float | Stereo pan (-1.0 left, 0.0 center, 1.0 right) |
| `position` | uint64 | Current playback position in PCM frames |
| `length` | uint64 | Total length in PCM frames |
| `load_complete` | bool | True when asynchronous loading is finished |
| `looping` | bool | True if the sound loops when it reaches the end |

### Fading

NVGT supports smooth volume transitions:

```nvgt
void main() {
	show_window("Fade Demo");
	sound s;
	s.stream("music.ogg");
	while (!s.load_complete) wait(5);
	
	s.volume = -60; // Start very quiet
	s.play();
	
	// Fade in over 2 seconds
	s.set_fade(-60, 0, 2000);
	
	wait(5000); // Let it play for a bit
	
	// Fade out and pause
	s.pause_fade(2000);
	
	// When ready to resume, it will fade back in
	wait(2000);
	s.play();
}
```

## Mixers and Bus Routing

Mixers let you group sounds together and apply collective processing. This is essential for managing game audio, like having separate volume controls for music, sound effects, and voice.

```nvgt
void main() {
	show_window("Mixer Demo");
	
	// Create mixers for different sound categories
	mixer@ music_bus = mixer();
	mixer@ sfx_bus = mixer();
	mixer@ master_bus = mixer();
	
	// Route category mixers to the master bus
	music_bus.set_mixer(master_bus);
	sfx_bus.set_mixer(master_bus);
	
	// Create sounds and assign them to mixers
	sound music;
	music.stream("music.ogg");
	music.set_mixer(music_bus);
	
	sound footstep;
	footstep.load("footstep.wav");
	footstep.set_mixer(sfx_bus);
	
	while (!music.load_complete or !footstep.load_complete) wait(5);
	
	music.play_looped();
	
	while (true) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			footstep.seek(0);
			footstep.play();
		}
		// Adjust category volumes
		if (key_pressed(KEY_1)) music_bus.volume -= 3;
		if (key_pressed(KEY_2)) music_bus.volume += 3;
		if (key_pressed(KEY_3)) sfx_bus.volume -= 3;
		if (key_pressed(KEY_4)) sfx_bus.volume += 3;
		// Adjust master volume
		if (key_pressed(KEY_UP)) master_bus.volume += 3;
		if (key_pressed(KEY_DOWN)) master_bus.volume -= 3;
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## 3D Spatial Audio

NVGT provides powerful 3D audio positioning. Sounds can be placed in virtual 3D space, and the audio engine calculates proper panning and attenuation based on the listener's position.

### Basic 3D Positioning

```nvgt
void main() {
	show_window("3D Audio Demo");
	
	sound ambient;
	ambient.load("fountain.ogg");
	while (!ambient.load_complete) wait(5);
	
	// Position the sound in 3D space (x, y, z)
	// NVGT uses Y-forward, Z-up coordinate system
	ambient.set_position_3d(5, 10, 0);
	ambient.play_looped();
	
	// Listener position and rotation
	float listener_x = 0, listener_y = 0, listener_z = 0;
	float listener_facing = 0; // Angle in radians
	
	while (true) {
		wait(5);
		
		// Move with arrow keys
		if (key_down(KEY_UP)) {
			listener_y += 0.1 * cos(listener_facing);
			listener_x += 0.1 * sin(listener_facing);
		}
		if (key_down(KEY_DOWN)) {
			listener_y -= 0.1 * cos(listener_facing);
			listener_x -= 0.1 * sin(listener_facing);
		}
		if (key_down(KEY_LEFT)) listener_facing -= 0.05;
		if (key_down(KEY_RIGHT)) listener_facing += 0.05;
		
		// Update listener position and direction
		sound_default_engine.set_listener_position(0, listener_x, listener_y, listener_z);
		sound_default_engine.set_listener_direction(0, sin(listener_facing), cos(listener_facing), 0);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### HRTF (Head-Related Transfer Function)

HRTF provides more realistic spatial audio by simulating how sound reaches each ear differently depending on direction. NVGT includes a built-in HRTF processor:

```nvgt
void main() {
	show_window("HRTF Demo");
	
	sound s;
	s.load("alarm.ogg");
	while (!s.load_complete) wait(5);
	
	// Enable HRTF for this sound
	s.hrtf = true;
	
	// Position it to the right of the listener
	s.set_position_3d(3, 0, 0);
	s.play_looped();
	
	// You can also set the 3D panner type explicitly
	// audio_panner_hrtf uses the HRTF panner
	// audio_panner_basic uses simple stereo panning
	s.set_3d_panner(audio_panner_hrtf);
	
	float angle = 0;
	while (true) {
		wait(5);
		
		// Move the sound in a circle around the listener
		if (key_down(KEY_SPACE)) {
			angle += 0.02;
			s.set_position_3d(5 * sin(angle), 5 * cos(angle), 0);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

The HRTF attenuator also simulates air absorption, making distant sounds duller, which adds to the realism.

### Sound Shapes

Sound shapes allow a sound to occupy a region rather than a single point. This is useful for ambient sounds like a river or a noisy machine:

```nvgt
void main() {
	show_window("Sound Shape Demo");
	
	mixer@ river = mixer();
	river.set_position_3d(0, 0, 0);
	
	// Create an AABB shape: the sound fills a box region
	// Parameters: left_range, right_range, backward_range, forward_range, lower_range, upper_range
	sound_aabb_shape@ shape = sound_aabb_shape(10, 10, 50, 50, 5, 5);
	river.set_shape(shape);
	
	sound water;
	water.load("water_flow.ogg");
	water.set_mixer(river);
	while (!water.load_complete) wait(5);
	water.play_looped();
	
	float listener_y = -60;
	while (true) {
		wait(5);
		
		if (key_down(KEY_UP)) listener_y += 0.2;
		if (key_down(KEY_DOWN)) listener_y -= 0.2;
		
		sound_default_engine.set_listener_position(0, 0, listener_y, 0);
		
		// When inside the shape, you hear the sound as if you're right at it
		// When outside, the sound comes from the nearest point on the shape
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

## Audio DSP Effects

NVGT provides a variety of built-in audio filters and effects that can be inserted into the audio path using `audio_node_chain`.

### Available Filters

* `audio_low_pass_filter`: Removes high frequencies
* `audio_high_pass_filter`: Removes low frequencies
* `audio_band_pass_filter`: Keeps only a specific frequency range
* `audio_notch_filter`: Removes a specific frequency
* `audio_peak_filter`: Boosts or cuts a specific frequency
* `audio_low_shelf_filter`: Boosts or cuts low frequencies
* `audio_high_shelf_filter`: Boosts or cuts high frequencies
* `audio_fdn_reverb_node`: Feedback Delay Network reverb
* `audio_splitter_node`: Splits audio to multiple outputs

### Using Filters

```nvgt
void main() {
	show_window("DSP Effects Demo");
	
	// Create an effect chain
	audio_node_chain chain(null, sound_default_engine.endpoint, sound_default_engine);
	
	// Add a low pass filter (cutoff frequency 1000Hz, order 2)
	audio_low_pass_filter@ lowpass = audio_low_pass_filter(1000, 2, sound_default_engine);
	chain.add_node(lowpass);
	
	// Add reverb
	audio_fdn_reverb_node@ reverb = audio_fdn_reverb_node(sound_default_engine);
	reverb.dry = 0.7;
	reverb.wet = 0.3;
	reverb.t60 = 1.5; // Reverb time in seconds
	chain.add_node(reverb);
	
	// Create a sound and route it through the chain
	sound s;
	s.load("voice.ogg");
	s.set_mixer(null); // Disconnect from default mixer
	s.attach_output_bus(0, chain.first, 0);
	
	while (!s.load_complete) wait(5);
	s.play();
	
	while (true) {
		wait(5);
		// Adjust filter cutoff
		if (key_down(KEY_LEFT)) lowpass.cutoff_frequency = clamp(lowpass.cutoff_frequency - 50.0, 100.0, 10000.0);
		if (key_down(KEY_RIGHT)) lowpass.cutoff_frequency = clamp(lowpass.cutoff_frequency + 50.0, 100.0, 10000.0);
		// Adjust reverb
		if (key_down(KEY_UP)) reverb.wet = clamp(reverb.wet + 0.01, 0.0, 1.0);
		if (key_down(KEY_DOWN)) reverb.wet = clamp(reverb.wet - 0.01, 0.0, 1.0);
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Chain Operators

The `audio_node_chain` class supports convenient operators:

```nvgt
void main() {
	show_window("Chain Operators");
	
	audio_node_chain chain(null, sound_default_engine.endpoint, sound_default_engine);
	
	audio_low_pass_filter@ lp = audio_low_pass_filter(2000, 2, sound_default_engine);
	audio_high_pass_filter@ hp = audio_high_pass_filter(100, 2, sound_default_engine);
	
	// Use += to add nodes
	chain += lp;
	chain += hp;
	
	// Or add multiple at once
	audio_notch_filter@ notch = audio_notch_filter(60, 5, sound_default_engine);
	audio_peak_filter@ peak = audio_peak_filter(1000, 3, 1, sound_default_engine);
	chain += {notch, peak};
	
	// Use -= to remove
	chain -= notch;
	
	// Access nodes by index
	audio_node@ first = chain[0];
	audio_node@ last = chain.last;
	
	// Find a node's position
	int pos = chain.find(lp);
}
```

## Audio Decoders and Encoders

For advanced audio processing, you can decode audio files directly and work with raw PCM data.

### Decoding Audio

```nvgt
void main() {
	show_window("Decoder Demo");
	
	// Create an engine without a device for offline processing
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 44100, 2);
	
	audio_decoder decoder(engine);
	if (!decoder.open("input.ogg")) {
		alert("Error", "Failed to open file");
		return;
	}
	
	// Get format information
	println("Sample rate: " + decoder.sample_rate);
	println("Channels: " + decoder.channels);
	println("Length: " + decoder.length_frames + " frames");
	
	// Read the entire file
	float[]@ frames = decoder.read(decoder.length_frames);
	
	// Process the audio data...
	for (uint i = 0; i < frames.length(); i++) {
		frames[i] *= 0.5; // Halve the volume
	}
	
	// Create a new sound from the processed data
	sound result;
	result.load_pcm(frames, decoder.sample_rate, decoder.channels);
}
```

### Encoding to WAV

```nvgt
void main() {
	show_window("Encoder Demo");
	
	audio_engine engine(AUDIO_ENGINE_NO_DEVICE, 44100, 2);
	
	// Generate a simple sine wave
	float[] frames(44100 * 2); // 1 second, stereo
	for (uint i = 0; i < frames.length() / 2; i++) {
		float sample = sin(2 * 3.14159 * 440 * i / 44100.0) * 0.5;
		frames[i * 2] = sample;     // Left
		frames[i * 2 + 1] = sample; // Right
	}
	
	// Encode to WAV
	audio_wav_encoder wav(engine);
	wav.open(44100, 2, AUDIO_ENCODER_WAV_S16); // 16-bit signed
	wav.write(frames);
	wav.close();
	
	// Save to file
	string data = wav.read();
	file f;
	f.open("output.wav", "wb");
	f.write(data);
	f.close();
}
```

## Steam Audio Integration (sound_environment)

For the most realistic spatial audio, NVGT integrates with Steam Audio through the phonon plugin. This provides:

* **Occlusion**: Sounds are muffled when walls block the direct path
* **Transmission**: Sound passing through materials
* **Reflections**: Room reverb based on actual geometry
* **Pathing**: Sound finding its way around obstacles

### Setting Up sound_environment

```nvgt
#pragma plugin nvgt_phonon

void main() {
	show_window("Sound Environment Demo");
	
	// Create a physics world for the room geometry
	physics_world world;
	world.gravity = vector(0, 0, -9.81);
	
	// Get materials with acoustic properties
	physics_material@ concrete = physics_material_get("concrete");
	physics_material@ wood = physics_material_get("wood");
	
	// Create a simple room: floor, ceiling, and four walls
	// Floor
	world.create_and_add_body(
		physics_box_shape_create(vector(10, 10, 0.25), 0.05, concrete),
		vector(0, 0, -0.25), IDENTITY_QUATERNION,
		PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING
	);
	// Ceiling
	world.create_and_add_body(
		physics_box_shape_create(vector(10, 10, 0.25), 0.05, concrete),
		vector(0, 0, 4.25), IDENTITY_QUATERNION,
		PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING
	);
	// Walls (simplified - add all four in practice)
	world.create_and_add_body(
		physics_box_shape_create(vector(0.25, 10, 2), 0.05, wood),
		vector(-10.25, 0, 2), IDENTITY_QUATERNION,
		PHYSICS_BODY_STATIC, PHYSICS_LAYER_NON_MOVING
	);
	
	// Create the sound environment
	sound_environment env(sound_default_engine);
	env.set_raycaster(world);
	
	// Position the listener
	sound_default_engine.set_listener_position(0, 0, 0, 1.6);
	
	// Create a sound through the environment
	sound@ s = env.new_sound();
	s.load("alarm.ogg");
	s.set_position_3d(5, 5, 1.5);
	
	while (!s.load_complete) wait(5);
	s.play_looped();
	
	while (true) {
		wait(5);
		env.update(); // Important: call this each frame
		
		// Move listener with arrow keys...
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Environment Source Properties

Each sound in the environment gets a `sound_environment_source` that exposes simulation results:

```nvgt
sound_environment_source@ src = env.get_source(my_sound);
if (src !is null and src.simulated) {
	println("Occlusion: " + src.occlusion); // 0.0 = fully blocked, 1.0 = clear
	println("Transmission low: " + src.transmission_low);
	println("Transmission mid: " + src.transmission_mid);
	println("Transmission high: " + src.transmission_high);
	
	if (src.reflections_simulated) {
		println("Reverb time: " + src.reverb_time_mid);
	}
}
```

### Reflection Types

The environment supports different reflection simulation modes:

```nvgt
// Most realistic but most expensive
env.reflection_type = SOUND_ENVIRONMENT_REFLECTIONS_CONVOLUTION;

// Balanced quality and performance
env.reflection_type = SOUND_ENVIRONMENT_REFLECTIONS_HYBRID;

// Fastest but least accurate
env.reflection_type = SOUND_ENVIRONMENT_REFLECTIONS_PARAMETRIC;
```

### Baking Reverb

For static scenes, you can pre-compute (bake) reverb data for faster runtime performance:

```nvgt
#pragma plugin nvgt_phonon

void main() {
	// Set up world and environment as before...
	sound_environment env(sound_default_engine);
	env.set_raycaster(world);
	
	// Generate probe points throughout the room
	int probe_count = env.generate_probes(
		vector(-10, -10, 0),  // Min bounds
		vector(10, 10, 4),    // Max bounds
		2,                     // Spacing in meters
		1.5                    // Height above floor
	);
	println("Generated " + probe_count + " probes");
	
	// Bake the reverb data (this takes time)
	if (env.bake()) {
		// Save for later use
		string baked_data = env.save_baked_data();
		file_put_contents("room_acoustics.dat", baked_data);
	}
	
	// Later, in your game:
	string data = file_get_contents("room_acoustics.dat");
	env.load_baked_data(data);
	env.use_baked_reverb = true;
}
```

## Audio Device Management

NVGT automatically handles audio device selection, but you can enumerate and switch devices:

```nvgt
void main() {
	// Refresh the device list
	refresh_audio_devices();
	
	// Get available output devices
	string[]@ outputs = get_sound_output_devices();
	for (uint i = 0; i < outputs.length(); i++) {
		println(i + ": " + outputs[i]);
	}
	
	// Get available input devices
	string[]@ inputs = get_sound_input_devices();
	
	// Switch to a specific output device
	// int device_index = ...;
	// sound_default_engine.device = device_index;
}
```

## Custom Audio Engines

For special purposes like offline rendering or testing, you can create audio engines without output devices:

```nvgt
void main() {
	// Create an engine for offline processing
	// AUDIO_ENGINE_NO_DEVICE: No audio device
	// 48000: Sample rate
	// 2: Channels
	audio_engine offline(AUDIO_ENGINE_NO_DEVICE, 48000, 2);
	
	// Create sounds using this engine
	sound@ s = offline.sound();
	s.load("input.ogg");
	while (!s.load_complete) wait(5);
	s.play();
	
	// Manually read audio frames
	float[]@ output = offline.read(48000); // Read 1 second
	
	// Process or save the output...
}
```

## Best Practices

### Memory and Performance

1. **Use streaming for music**: Large audio files should use `stream()` instead of `load()` to avoid consuming too much memory.

2. **Reuse sounds**: Instead of creating new sound objects constantly, reuse them by calling `seek(0)` and `play()`.

3. **Limit simultaneous sounds**: Too many sounds playing at once can cause performance issues and auditory confusion.

4. **Use mixers**: Organize sounds into mixers for easier volume control and processing.

### 3D Audio Tips

1. **Consistent coordinate system**: NVGT uses Y-forward, Z-up. Keep this consistent throughout your game.

2. **Appropriate rolloff**: Adjust the `rolloff` property on sounds to control how quickly they fade with distance.

3. **Use HRTF for important sounds**: HRTF provides better spatialization but costs more CPU. Use it for key sounds, not ambient noise.

4. **Update listener position smoothly**: Sudden jumps in listener position can cause audio artifacts.

### Sound Environment Tips

1. **Call `env.update()` every frame**: This is essential for the simulation to work properly.

2. **Keep geometry simple**: Complex physics shapes are expensive to raycast. Use simplified acoustic geometry when possible.

3. **Use appropriate materials**: Choose materials that match your environment for realistic acoustic behavior.

4. **Consider baking**: For static environments, baked reverb data provides consistent quality at lower runtime cost.

## Conclusion

NVGT's audio system provides everything from simple sound playback to realistic 3D acoustic simulation. Start with the basics, and add complexity as your project requires. The layered API means you can achieve great results quickly while having access to advanced features when needed.

For more details on specific classes and methods, consult the reference documentation for `sound`, `mixer`, `audio_engine`, `audio_node_chain`, and `sound_environment`.

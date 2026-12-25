# attach
Attach an existing sound or mixer to this environment.

1. `bool sound_environment::attach(mixer@ sound_or_mixer);`
2. `bool sound_environment::attach(sound@ snd);`

## Arguments:
* mixer@ sound_or_mixer: the mixer to attach (1).
* sound@ snd: the sound to attach (2).

## Returns:
bool: true if the object is now attached to this environment, false otherwise.

## Remarks:
An object can only belong to one environment (or reverb3d) at a time, attaching it to this one removes it from the previous one. The environment is applied before the sound is panned, so that what it simulates is the sound itself.

Everything that plays through an attached mixer is covered by the mixer's simulation, including sounds that are added to it later.

## Example:
```NVGT
#pragma plugin nvgt_phonon

void main() {
	physics_world world;
	// ... create level ...
	sound_environment env;
	env.set_raycaster(world);
	mixer enemy; // An ordinary mixer that your game already has.
	enemy.set_position_3d(4, 6, 1.5);
	if (!env.attach(enemy)) alert("Error", "The mixer could not be attached.");
	sound growl;
	growl.set_mixer(enemy);
	if (growl.load("growl.ogg")) growl.play_looped();
	show_window("Attached mixer");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		sound_default_engine.set_listener_position(0, 0, 0, 1.5);
		env.update();
	}
}
```

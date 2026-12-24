# set_sound_owner
Give a sound an owner, so that you can find it or control it together with other sounds without keeping its slot number.

`bool sound_pool::set_sound_owner(int slot, string owner, int priority = 0);`

## Arguments:
* int slot: the slot of the sound, as returned by one of the play methods.
* string owner: any text that identifies the owner, such as the name of a character.
* int priority = 0: a number that tells apart the sounds of one owner. `get_sound_by_owner()` and `set_sounds_amp()` only match sounds with the priority they are given.

## Returns:
bool: true if the owner was set, false if the slot is not in use.

## Remarks:
The methods that take an owner compare only the beginning of the text. "enemy1" therefore also matches "enemy10". End your names with a character that is not used elsewhere in them, such as "enemy1.", to avoid this. The advantage is that you can address groups: with owners like "enemy.1." and "enemy.2.", the text "enemy." matches all enemies.

## Example:
```NVGT
#include "sound_pool.nvgt"

void main() {
	show_window("Robot");
	sound_pool pool;
	vector me(0, 0, 0);
	vector robot(-10, 3, 0);
	pool.set_sound_owner(pool.play_3d("motor.ogg", me, robot, 0, true), "robot.");
	pool.set_sound_owner(pool.play_3d("beeping.ogg", me, robot, 0, true), "robot.");
	while (robot.x < 10) {
		wait(250);
		robot.x += 1;
		pool.update_sounds_3d("robot.", robot); // Moves both sounds.
	}
	pool.destroy_sounds("robot.");
}
```

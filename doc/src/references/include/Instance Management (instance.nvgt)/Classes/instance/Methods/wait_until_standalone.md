# wait_until_standalone
Waits until no other copy of the program is running.

`void instance::wait_until_standalone();`

## Remarks:
If no other copy is running, this returns immediately. Otherwise your script is blocked until the other copy closes, however long this takes. A game window doesn't respond during this time, so call this before you show one.

## Example:
```NVGT
#include "instance.nvgt"

instance game_instance("com.example.my_game");

void main() {
	game_instance.wait_until_standalone();
	alert("My game", "This is now the only copy that is running.");
}
```

# instance
Detects other running copies of your program.

`instance(const string&in app_id = "");`

## Arguments:
* const string&in app_id = "": a name that all copies of your program share, and no other program uses. Always give one. If you leave it out, other games that do so as well and use the same version of NVGT count as copies of yours.

## Remarks:
Create one object of this class when your program starts, and keep it for as long as the program runs, for example as a global variable. The first copy holds a lock with this name, which the operating system releases when the program ends, even if it crashes.

The name also contains the version of NVGT. A copy compiled with another version of NVGT is therefore not detected.

This class exists in BGT too. There, it only worked in compiled games. In NVGT it also works when you run the script from source.

## Example:
```NVGT
#include "instance.nvgt"

instance game_instance("com.example.my_game");

void main() {
	if (game_instance.is_already_running) {
		alert("My game", "The game is already running.");
		exit();
	}
	alert("My game", "Start the game again while this message is open to see what happens.");
}
```

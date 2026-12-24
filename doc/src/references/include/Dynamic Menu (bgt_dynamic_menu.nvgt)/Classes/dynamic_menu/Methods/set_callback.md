# set_callback
Sets a function that is called over and over while the menu is running.

`bool dynamic_menu::set_callback(menu_callback@ callback, string user_data);`

## Arguments:
* menu_callback@ callback: the function to call, or null for none.
* string user_data: a string of your choice that is passed to the function.

## Returns:
bool: true on success, false if the menu is running.

## Remarks:
Since `run` blocks your program, this is the way to do something at the same time, such as changing the volume of the music, giving help, or handling a network connection. The function is called about every 5 milliseconds, so it must not take long.

If the function returns 0 the menu goes on. Any other value closes it and is returned by `run`. Choose values that can't be mistaken for an item, such as numbers above 1000.

Items can't be added from inside the function, because the menu is running.

## Example
```NVGT
#include "bgt_dynamic_menu.nvgt"

int check_keys(dynamic_menu@ m, string data) {
	if (key_pressed(KEY_F1)) return 1001; // Close the menu with a result of our own.
	return 0;
}

void main() {
	show_window("Callback menu");
	dynamic_menu m;
	m.set_callback(check_keys, "");
	m.add_item_tts("Play");
	m.add_item_tts("Exit");
	int result;
	while ((result = m.run("Main menu, press F1 for help", true)) == 1001)
		alert("Help", "Use the arrow keys to move and enter to choose.");
}
```

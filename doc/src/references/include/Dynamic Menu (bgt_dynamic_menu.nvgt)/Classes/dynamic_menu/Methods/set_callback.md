# set_callback
Sets a callback function that is called each frame while the menu runs.

`bool dynamic_menu::set_callback(menu_callback@ callback, string user_data);`

## Arguments:
* menu_callback@ callback: function handle with signature `int callback(dynamic_menu@, string)`.
* string user_data: data passed to the callback.

## Returns:
bool: true on success, false if menu is currently running.

## Remarks:
The callback is invoked each frame. Return 0 to continue menu operation, or any other value to exit the menu with that value as the result.

The callback funcdef is: `funcdef int menu_callback(dynamic_menu@, string);`

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

int my_callback(dynamic_menu@ m, string data) {
	// Check for special key
	if (key_pressed(KEY_F1)) {
		alert("Help", "This is the help menu!");
	}
	return 0; // Continue menu
}

void main() {
	show_window("Callback Menu");
	
	dynamic_menu m;
	m.set_callback(my_callback, "");
	m.add_item_tts("Option 1");
	m.add_item_tts("Option 2");
	
	m.run("Press F1 for help", true);
}
```

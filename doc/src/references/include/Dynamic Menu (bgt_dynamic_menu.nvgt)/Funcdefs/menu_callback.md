# menu_callback
Function signature for dynamic_menu callbacks.

`funcdef int menu_callback(dynamic_menu@, string);`

## Arguments:
* dynamic_menu@: handle to the menu being processed.
* string: user data passed to `set_callback`.

## Returns:
int: return 0 to continue menu operation, any other value to exit with that value.

## Remarks:
Use `set_callback` to register a function matching this signature. The callback is invoked each frame while the menu runs.

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

int handle_menu(dynamic_menu@ m, string data) {
	if (key_pressed(KEY_SPACE)) {
		return 999; // Exit with custom code
	}
	return 0;
}

void main() {
	show_window("Callback Demo");
	
	dynamic_menu m;
	m.set_callback(handle_menu, "my_data");
	m.add_item_tts("Option");
	
	int result = m.run("Menu", true);
	if (result == 999) {
		alert("Info", "Space was pressed!");
	}
}
```

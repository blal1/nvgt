# background_callback
A function that is called every time `monitor` is, or null.

`menu_callback@ menu::background_callback;`

## Remarks:
The function has the signature `void function(menu@ m, string data)`, where `data` is the value of the `background_callback_data` property, a string that you can use for anything.

Use this to add keys to a menu that is run with `run`, or to keep something going such as music that fades or a network connection. The function can't close the menu. If you need that, write a loop with `monitor` instead.

## Example
```NVGT
#include "menu.nvgt"

void help_key(menu@ m, string data) {
	if (key_pressed(KEY_F1)) speak(data);
}

void main() {
	show_window("Callback");
	menu m;
	m.intro_text = "Main menu, press F1 for help";
	@m.background_callback = help_key;
	m.background_callback_data = "Use the arrow keys, then press enter.";
	m.add_items({"Play", "Exit"});
	m.run();
}
```

# reset
Clears all menu items and optionally resets all settings.

`bool dynamic_menu::reset(bool completely);`

## Arguments:
* bool completely: if true, also resets all settings to defaults.

## Returns:
bool: true on success, false if menu is currently running.

## Remarks:
When `completely` is true, the following are reset:
* wrap = true
* allow_escape = true
* enable_home_and_end = false
* speech_output = 0
* All object handles (tts, sound, callback, joystick) are cleared

## Example:

```NVGT
#include "bgt_dynamic_menu.nvgt"

void main() {
	show_window("Reset Menu");
	
	dynamic_menu m;
	m.add_item_tts("Item 1");
	m.add_item_tts("Item 2");
	
	m.run("First run", true);
	
	m.reset(false); // Keep settings
	m.add_item_tts("New Item 1");
	m.add_item_tts("New Item 2");
	
	m.run("Second run", true);
}
```

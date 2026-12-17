# get_key_name
Converts a key code to its human-readable name.

`string get_key_name(int key);`

## Arguments:
* int key: the key code to look up.

## Returns:
string: the name of the key, or an empty string if the key code is invalid.

## Remarks:
This function returns a human-readable name for a key code, such as "A", "Space", or "Left Shift". Use it when displaying key bindings to users or for debugging.

## Example:
```NVGT
void main() {
	show_window("Key Name Demo");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int[]@ pressed = keys_pressed();
		for (uint i = 0; i < pressed.length(); i++)
			screen_reader_output(get_key_name(pressed[i]), true);
	}
}
```

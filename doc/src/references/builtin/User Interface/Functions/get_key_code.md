# get_key_code
Converts a key name string to its corresponding key code.

`int get_key_code(const string&in name);`

## Arguments:
* const string&in name: the name of the key (e.g., "A", "Space", "Return").

## Returns:
int: the key code corresponding to the given name, or KEY_UNKNOWN if the name is not recognized.

## Remarks:
This function is the inverse of `get_key_name`. It converts human-readable key names to the numeric key codes used by functions like `key_pressed` and `key_down`.

Key names are case-insensitive and follow SDL's scancode naming convention.

## Example:
```NVGT
void main() {
	int code = get_key_code("Space");
	alert("Key Code", "Space key code: " + code);
}
```

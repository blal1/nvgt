# get_key_code
Converts the name of a key to its key code.

`int get_key_code(const string&in name);`

## Arguments:
* const string&in name: the name of the key, such as "A", "Space", "Return" or "Left Shift".

## Returns:
int: the code of the key, one of the values in the `key_code` enum, or KEY_UNKNOWN (0) if the name is empty or not recognized.

## Remarks:
This function is the inverse of `get_key_name()`. Upper and lower case letters are treated the same.

The most common use is to save the player's key settings in a file that people can read and edit. Names set with `set_key_name()` are recognized as well, so save the names before translating them, or save the codes.

## Example:
```NVGT
void main() {
	string name = input_box("Key code", "Enter the name of a key, such as Space or Left Shift.", "Space");
	if (name.empty()) return;
	int code = get_key_code(name);
	if (code == KEY_UNKNOWN) alert("Error", "There is no key called " + name + ".");
	else alert("Key code", get_key_name(code) + " has the code " + code + ".");
}
```

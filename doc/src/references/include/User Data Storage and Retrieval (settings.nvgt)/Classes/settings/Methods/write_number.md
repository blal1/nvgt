# write_number
Stores a number.

`bool settings::write_number(const string&in key, double number);`

## Arguments:
* const string&in key: the key to write to. If it exists already, its value is replaced.
* double number: the number to store.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Remarks:
In the ini format, a key may only contain English letters, digits, single spaces and the characters `$ ' * - . : _ ~`.

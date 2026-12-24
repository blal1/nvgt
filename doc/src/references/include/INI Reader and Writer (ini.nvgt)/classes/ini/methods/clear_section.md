# clear_section
Deletes all keys from the given section without deleting the section itself.

`bool ini::clear_section(const string&in section);`

## Arguments:
* const string&in section: the name of the section to clear.

## Returns:
bool: true if the section was successfully cleared, false if it doesn't exist.

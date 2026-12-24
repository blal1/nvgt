# key_exists
Determine if a particular key exists in the INI data.

`bool ini::key_exists(const string&in section, const string&in key);`

## Arguments:
* const string&in section: the name of the section to look for the key in.
* const string&in key: the name of the key.

## Returns:
bool: true if the specified key exists, false otherwise.

## Remarks:
An error will be accessible from the error system if the given section doesn't exist.

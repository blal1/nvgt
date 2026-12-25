# remove
Remove a setting or a whole section.

`bool layered_configuration::remove(const string&in key);`

## Arguments:
* const string&in key: the key of the setting, section or array.

## Returns:
bool: true if something was removed.

## Remarks:
This removes everything with this key or inside of it from the settings and the overrides. The defaults remain, so the setting has its default value afterwards.

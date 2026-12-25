# exists
Check if a setting exists.

`bool layered_configuration::exists(const string&in key) const;`

## Arguments:
* const string&in key: the key.

## Returns:
bool: true if any layer has a value for this key.

## Remarks:
The name of a section is not a setting, use section_exists for that.

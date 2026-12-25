# section_exists
Check if there are settings in a section or array.

`bool layered_configuration::section_exists(const string&in section) const;`

## Arguments:
* const string&in section: the name of the section, such as "audio.music", or an empty string to check if there are any settings at all.

## Returns:
bool: true if any layer has a setting in this section or in a section inside of it.

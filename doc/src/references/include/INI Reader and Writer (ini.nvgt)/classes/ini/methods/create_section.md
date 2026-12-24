# create_section
Creates a new INI section with the given name.

`bool ini::create_section(const string&in section_name);`

## Arguments:
* const string&in section_name: the name of the section to create.

## Returns:
bool: true if the section was created, false if it already exists or the name is empty or invalid.

## Remarks:
You must create a section before you can set keys in it.

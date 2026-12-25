# keys
List the contents of a section.

`string[]@ layered_configuration::keys(const string&in section = "", bool recursive = false) const;`

## Arguments:
* const string&in section = "": the section or array, or an empty string for the highest level.
* bool recursive = false: whether to list all settings below the section, rather than only the names directly inside of it.

## Returns:
string[]@: the names in alphabetical order, without that of the section itself. All layers are included.

## Remarks:
If recursive is false, the names can be those of settings, sections or arrays. For an array, they are its indexes in brackets. With "a.b.c" as the only setting, `keys("a")` contains "b" and `keys("a", true)` contains "b.c".

As the order is alphabetical, "[10]" comes before "[2]". To go through an array, count up for as long as exists or section_exists returns true.

# get_string_list, get_double_list, get_bool_list
Fetch an array of values that is stored in a single key.

1. `string[]@ ini::get_string_list(const string&in section, const string&in key);`
2. `double[]@ ini::get_double_list(const string&in section, const string&in key);`
3. `bool[]@ ini::get_bool_list(const string&in section, const string&in key);`

## Arguments:
* const string&in section: the section to get the values from, or an empty string for the keys without a section.
* const string&in key: the key that holds the list.

## Returns:
string[]@, double[]@ or bool[]@: the values, or an empty array if the section or key doesn't exist.

## Remarks:
The items in the file are separated by commas or colons. Empty strings in a list are left out. For booleans, the same words count as true as in `get_bool()`.

## Example:
```NVGT
#include "ini.nvgt"

void main() {
	ini config;
	config.create_section("server");
	config.set_string_list("server", "admins", {"Alex", "Sam"});
	config.set_double_list("server", "rates", {1, 1.5, 2});
	string[]@ admins = config.get_string_list("server", "admins");
	double[]@ rates = config.get_double_list("server", "rates");
	alert("Server", "Admins: " + join(admins, " and ") + ". The highest rate is " + rates[2]);
}
```

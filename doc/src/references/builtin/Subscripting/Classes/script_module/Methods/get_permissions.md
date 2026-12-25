# get_permissions
Get the permissions that were given to the module with set_permissions().

`string[]@ script_module::get_permissions();`

## Returns:
string[]@: a copy of the list, or null if the module has no permissions and is only limited by its access mask.

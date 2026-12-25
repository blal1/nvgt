# get_type_by_name
Get a class, interface or enum of the module by its name.

`script_type@ script_module::get_type_by_name(const string&in name);`

## Arguments:
* const string&in name: the name, with its namespace if it is in one, such as `monsters::slime`.

## Returns:
script_type@: the type, or null if the module has none with this name.

## Remarks:
If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
# get_type_count
Get the number of classes and interfaces in the module.

`uint script_module::get_type_count();`

## Returns:
uint: the number of types.

## Remarks:
Enums are not counted, but get_type_by_name() finds them.
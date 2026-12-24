# set_callback
Set the function called when the item is chosen.

`void system_tray_menu_item::set_callback(system_tray_callback@ func);`

## Arguments:
* system_tray_callback@ func: the function, or null for none.

## Remarks:
The function must have the signature `void callback(system_tray_menu_item@ item)`, and receives the item that was chosen. The type is registered as `funcdef void system_tray_callback(system_tray_menu_item@ item);`.

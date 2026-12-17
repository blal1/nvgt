# flush
Force any pending draw operations to execute.

`bool flush();`

## Returns:
bool: true on success, false on failure.

## Remarks:
This method is usually not needed, as `present()` flushes automatically. It may be useful if you need to ensure all drawing commands have been processed before doing something else.

# discard
Remove the module and its code from the engine.

`void script_module::discard();`

## Remarks:
A module that is running, such as nvgt_game or any other one that has called this function, can't be discarded. This throws an exception.

Its functions can't be called after this, so be sure nothing still holds them. The memory is freed once nothing refers to the module's code.

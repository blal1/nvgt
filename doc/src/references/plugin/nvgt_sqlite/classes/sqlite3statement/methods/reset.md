# reset
Reset the statement to its initial state.

`int sqlite3statement::reset();`

## Returns:
int: SQLITE_OK on success.

## Remarks:
Call reset() to reuse a statement. This resets the statement back to the beginning, but bound parameters are retained. Use clear_bindings() if you want to clear them too.

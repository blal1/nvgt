# is_nil
Whether this value is nil (null).

`const bool redis_value::is_nil;`

## Remarks:
This is the answer to a command such as GET if the key doesn't exist, and get_string() returns an empty string for it. A redis_value that a script has created itself is nil as well.

A null array, as returned by exec() for an aborted transaction, isn't recognized as nil.

# is_nil
Whether this value is nil (null).

`const bool redis_value::is_nil;`

## Remarks:
This is the answer to a command such as GET if the key doesn't exist, and get_string() returns an empty string for it. A redis_value that a script has created itself is nil as well.

It is also true for the answer of exec() if the transaction didn't take place because a watched key has changed. is_array is true as well in that case.

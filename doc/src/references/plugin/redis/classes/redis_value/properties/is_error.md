# is_error
Whether this value represents a Redis error.

`const bool redis_value::is_error;`

## Remarks:
If true, use get_string() to retrieve the error message.

# last_error
The error message from the last failed operation.

`const string redis_client::last_error;`

## Remarks:
When a method returns a failure indicator (false, empty string, 0, or null), check this property for a description of what went wrong. This property is cleared by each command that succeeds. After `execute()`, `eval()`, `evalsha()` and `exec()`, also check the is_error property of the result, because an error that the server returns to those isn't stored here.

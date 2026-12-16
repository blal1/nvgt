# last_error
The error message from the last failed operation.

`const string last_error;`

## Remarks:
When a method returns a failure indicator (false, empty string, 0, or null), check this property for a description of what went wrong. This property is cleared on successful operations.

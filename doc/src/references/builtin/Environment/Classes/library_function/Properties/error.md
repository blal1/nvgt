# error
Returns an error message if the function handle is invalid.

`string error { get; }`

## Remarks:
If the function handle has been invalidated (for example, because the parent library was unloaded), this property contains a description of why it became invalid. If the handle is still valid, this returns an empty string.

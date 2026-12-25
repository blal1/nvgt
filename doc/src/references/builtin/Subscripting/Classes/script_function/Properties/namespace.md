# namespace
The namespace of the function, or an empty string for the global namespace.

`const string script_function::namespace;`

## Remarks:
The word namespace is reserved by the language, so `func.namespace` doesn't compile. Use the namespace_name property, which has the same value, or call `func.get_namespace()`.

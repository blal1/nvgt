# get
Get the value of a key.

`string redis_client::get(const string&in key);`

## Arguments:
* const string&in key: the key to retrieve.

## Returns:
string: the value associated with the key, or an empty string if the key does not exist or an error occurred.

## Example:
```nvgt
r.set("greeting", "Hello, World!");
println(r.get("greeting"));  // Prints: Hello, World!
println(r.get("nonexistent"));  // Prints empty string
```

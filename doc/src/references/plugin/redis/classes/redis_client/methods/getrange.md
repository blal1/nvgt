# getrange
Get a substring of the string stored at a key.

`string redis_client::getrange(const string&in key, int64 start, int64 end);`

## Arguments:
* const string&in key: the key containing the string.
* int64 start: the starting offset (0-based, negative values count from end).
* int64 end: the ending offset (inclusive, negative values count from end).

## Returns:
string: the substring.

## Example:
```nvgt
r.set("message", "Hello, World!");
println(r.getrange("message", 0, 4));   // Prints: Hello
println(r.getrange("message", -6, -1)); // Prints: World!
```

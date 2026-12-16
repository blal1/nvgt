# keys
Find all keys matching a pattern.

`string[]@ redis_client::keys(const string&in pattern);`

## Arguments:
* const string&in pattern: the pattern to match. Supports glob-style patterns:
	* `*` matches any sequence of characters
	* `?` matches any single character
	* `[abc]` matches any character in the brackets

## Returns:
string[]@: an array of matching key names.

## Remarks:
Warning: KEYS should be used with care in production environments as it can be slow on large databases. Consider using SCAN instead for large datasets.

## Example:
```nvgt
r.set("user:1", "Alice");
r.set("user:2", "Bob");
r.set("admin:1", "Charlie");
string[]@ users = r.keys("user:*");  // Returns ["user:1", "user:2"]
```

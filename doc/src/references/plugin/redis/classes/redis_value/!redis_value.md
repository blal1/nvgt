# redis_value
A wrapper class for Redis response values that can represent different data types.

`redis_value@ redis_value();`

## Remarks:
Redis commands can return various types of values: strings, integers, arrays, errors, or nil. The redis_value class wraps these responses and provides methods to check the type and extract the value.

Use the `is_*` properties to check the type, then use the appropriate `get_*` method to extract the value.

## Example:
```nvgt
redis_value@ result = r.exec();  // Transaction result
if (result.is_array) {
	array<redis_value@>@ items = result.get_array();
	for (uint i = 0; i < items.length(); i++) {
		if (items[i].is_string)
			println("String: " + items[i].get_string());
		else if (items[i].is_integer)
			println("Integer: " + items[i].get_integer());
	}
} else if (result.is_nil) {
	println("Transaction was aborted");
}
```

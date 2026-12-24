# opAssign
Replace the contents of a collection with a copy of another one, with the `=` operator.

`name_value_collection& name_value_collection::opAssign(const name_value_collection&in other);`

## Arguments:
* const name_value_collection&in other: the collection to copy.

## Returns:
name_value_collection&: a reference to this collection.

## Remarks:
Every entry that was in this collection is removed first. The two collections are independent afterwards. To make a variable refer to the same collection instead of copying it, assign a handle with `@variable = collection;`.

The classes based on this one, internet_message_header, http_request and http_response, have the same operator for objects of their own class: `internet_message_header& opAssign(const internet_message_header&in other)`, `http_request& opAssign(const http_request&in other)` and `http_response& opAssign(const http_response&in other)`. For a request, the method, URI and version are copied as well as the headers, and for a response the status, reason and version.

## Example:
```NVGT
void main() {
	name_value_collection original = {{"Accept", "text/html"}};
	name_value_collection copy;
	copy = original;
	copy["Accept"] = "application/json";
	alert("Original", original["Accept"]); // text/html
	alert("Copy", copy["Accept"]); // application/json
}
```

# opIndex
Get or set the value of a name with square brackets, as in `c["name"]`.

1. `const string& name_value_collection::get_opIndex(const string&in name) const property;`
2. `void name_value_collection::set_opIndex(const string&in name, const string&in value) property;`

## Arguments:
* const string&in name: the name to look up. Names are case insensitive.
* const string&in value (2): the value to set.

## Returns:
const string& (1): the value of the first entry with the name.

## Remarks:
Reading a name that isn't in the collection throws an exception. Use exists() to check first, or get() to receive a default value instead. Assigning to a name replaces its value, or adds an entry if the name is new.

This works in the same way for the headers of an http_request, an http_response and an internet_message_header.

As the value is a property, it can be read or assigned, but not changed in place: `c["name"] += "x";` doesn't compile, so write `c["name"] = c["name"] + "x";`.

## Example:
```NVGT
void main() {
	http_request request(HTTP_GET, "/scores", HTTP_1_1);
	request["Accept"] = "application/json";
	alert("Accept", request["accept"]); // The case of the name doesn't matter.
	if (!request.exists("Cookie")) alert("Cookie", "This header hasn't been set.");
	try {
		string cookie = request["Cookie"];
	} catch {
		alert("Exception", get_exception_info());
	}
}
```

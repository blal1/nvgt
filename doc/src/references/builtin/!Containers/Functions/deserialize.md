# deserialize
Turns a string created by dictionary::serialize back into a dictionary.

`dictionary@ deserialize(const string&in data);`

## Arguments:
* const string&in data: the serialized dictionary.

## Returns:
dictionary@: a new dictionary. It is empty if the string is empty or wasn't created by the serialize method.

## Remarks:
If the string begins correctly but is damaged or cut off later on, an exception is thrown. Use a try block when you read files that players could have changed or data that was received over a network.

Strings written by older versions of NVGT can still be read. If the string was written by a newer version, in a format that this one doesn't know, an exception is thrown. The format of BGT is a different one and isn't supported.

The dictionary contains only what serialize was able to store, see there.

## Example:
```NVGT
void main() {
	dictionary original = {{"level", 4}};
	string data = original.serialize();
	dictionary@ copy = deserialize(data);
	int level;
	if (copy.get("level", level)) alert("Level", level); // 4
	alert("Size of an invalid one", deserialize("nonsense").size()); // 0
}
```

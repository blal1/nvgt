# parse_json
Convert JSON text to objects that a script can use.

1. `var@ parse_json(const string&in payload);`
2. `var@ parse_json(datastream@ stream);`

## Arguments (1):
* const string&in payload: the JSON text.

## Arguments (2):
* datastream@ stream: a stream to read the JSON text from, such as a file.

## Returns:
var@: the parsed data, which you can assign directly to a `json_object@` if the text is an object in braces, or to a `json_array@` if it is an array in brackets. The other one is null when the type is not the right one.

## Remarks:
An exception is thrown if the text isn't valid JSON, if it is empty, or if the stream can't be read. The function never returns null. Always use a try block for a file that can be edited or for data from the network, otherwise a single missing comma ends your game with an error message.

The text must be an object or an array. A single number or string, though valid JSON, throws an exception as well.

## Example:
```NVGT
void main() {
	string[] texts = {"""{"name": "Alex", "score": 1000}""", """[1, 2, 3]""", """{"name": "Alex", "score": }"""};
	for (uint i = 0; i < texts.length(); i++) {
		try {
			var@ result = parse_json(texts[i]);
			json_object@ object = result;
			json_array@ list = result;
			if (@object != null) alert("This is an object", int(object["score"]));
			else if (@list != null) alert("This is an array", list.length() + " values");
		} catch {
			alert("This is not valid", get_exception_info());
		}
	}
}
```

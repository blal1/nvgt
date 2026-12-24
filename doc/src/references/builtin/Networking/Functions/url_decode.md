# url_decode
Decode a percent encoded string from a URL.

`string url_decode(const string&in url, bool plus_as_space = true);`

## Arguments:
* const string&in url: the string to decode.
* bool plus_as_space = true: whether to decode the plus signs in the query of a URL as spaces, as web forms encode spaces this way.

## Returns:
string: the decoded string.

## Remarks:
Only plus signs after a question mark are decoded as spaces, whatever plus_as_space is. To decode a value that you have already taken out of a query, replace them first: `url_decode(value.replace("+", " "))`.

## Example:
```NVGT
void main() {
	alert("Decoded", url_decode("https://example.com/?name=Sam+Smith%21")); // https://example.com/?name=Sam Smith!
	alert("A value on its own", url_decode("1+1%3D2")); // 1+1=2
}
```

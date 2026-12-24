# url_decode
Decode a percent encoded string from a URL.

`string url_decode(const string&in url, bool plus_as_space = true);`

## Arguments:
* const string&in url: the string to decode.
* bool plus_as_space = true: whether to decode plus signs as spaces, as web forms encode spaces this way.

## Returns:
string: the decoded string.

## Remarks:
If the string is a URL, meaning that it contains `://` before any question mark or starts with a slash, only the plus signs in its query are decoded as spaces, because they have no special meaning in its path.

A plus sign that was encoded as %2B, as url_encode() does, always becomes a plus sign.

## Example:
```NVGT
void main() {
	alert("Decoded", url_decode("https://example.com/?name=Sam+Smith%21")); // https://example.com/?name=Sam Smith!
	alert("A value on its own", url_decode("Tom+%2B+Kim")); // Tom + Kim
}
```

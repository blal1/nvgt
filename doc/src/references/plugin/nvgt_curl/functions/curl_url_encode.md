# curl_url_encode
Encode text so that it can be used as part of a URL.

`string curl_url_encode(string url);`

## Arguments:
* string url: the text to encode.

## Returns:
string: the encoded text.

## Remarks:
Letters, digits and the characters `-`, `.`, `_` and `~` are kept, a space becomes `+`, and everything else is turned into a percent sign and two hexadecimal digits. As this includes `/`, `:` and `&`, only encode the names and values within a URL, not the whole of it.

This function currently only works with ASCII text. Each byte of any other character, such as an accented letter, comes out as `%FF`, so the character is lost. Use the built-in `url_encode()` function for such text, for example as `url_encode(value, "&=+#")`.

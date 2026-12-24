# curl_url_encode
Encode text so that it can be used as part of a URL.

`string curl_url_encode(const string&in url);`

## Arguments:
* const string&in url: the text to encode.

## Returns:
string: the encoded text.

## Remarks:
Letters, digits and the characters `-`, `.`, `_` and `~` are kept, a space becomes `+`, and everything else is turned into a percent sign and two hexadecimal digits. A character outside of ASCII, such as an accented letter, becomes several of these, one for each byte of its UTF-8 form. As `/`, `:` and `&` are encoded too, only encode the names and values within a URL, not the whole of it.

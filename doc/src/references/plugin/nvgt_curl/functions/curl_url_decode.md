# curl_url_decode
Decode text that has been encoded for a URL.

`string curl_url_decode(const string&in url);`

## Arguments:
* const string&in url: the text to decode.

## Returns:
string: the decoded text.

## Remarks:
A plus sign becomes a space, and a percent sign followed by two hexadecimal digits becomes the character with that code. A percent sign with fewer than two characters after it is kept as it is.

The built-in `url_decode()` function does the same without a plugin, and is the better choice.

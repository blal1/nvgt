# string_base64_options
Options for controlling base64 encoding and decoding behavior.

## Values:
* STRING_BASE64_DEFAULT (0): Standard base64 encoding with the regular alphabet and padding.
* STRING_BASE64_URL (1): URL-safe base64 encoding that uses `-` and `_` instead of `+` and `/`.
* STRING_BASE64_PADLESS (2): Standard base64 without padding characters (`=`).
* STRING_BASE64_URL_PADLESS (3): URL-safe base64 without padding.

## Remarks:
These options are used with the `string_base64_encode()` and `string_base64_decode()` functions to specify the encoding variant. The base64_encoder and base64_decoder streams accept them too.

Standard base64 uses the characters `A-Z`, `a-z`, `0-9`, `+`, and `/`, with `=` for padding. The URL-safe variant replaces `+` with `-` and `/` with `_`, making the encoded string safe to use in URLs without additional encoding.

Padless variants omit the trailing `=` characters that are normally used to make the encoded string a multiple of 4 characters. Some systems expect padding while others do not, so choose accordingly.

## Example:
```NVGT
void main() {
	string data = "Hello, World!";

	// Standard encoding
	string standard = string_base64_encode(data, STRING_BASE64_DEFAULT);
	alert("Standard", standard);

	// URL-safe encoding
	string url_safe = string_base64_encode(data, STRING_BASE64_URL);
	alert("URL-safe", url_safe);

	// Padless encoding
	string padless = string_base64_encode(data, STRING_BASE64_PADLESS);
	alert("Padless", padless);

	// The default of string_base64_decode accepts text with or without padding, but the URL variant has to be asked for.
	string decoded = string_base64_decode(standard);
	alert("Decoded", decoded);
}
```

# is_valid_scalar
Checks if the first codepoint in a string is a valid Unicode scalar value.

`bool string.is_valid_scalar();`

## Return Value:
True if the first codepoint is a valid scalar value, false otherwise.

## Remarks:
A Unicode scalar value is any codepoint except surrogate codepoints (U+D800 to U+DFFF). Scalar values are the codepoints that can be encoded in UTF-8 and UTF-32. This check is stricter than `is_valid_char()` as it excludes surrogates.

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A valid scalar?", "A".is_valid_scalar() ? "Yes" : "No"); // Yes
	alert("Emoji valid scalar?", "\U0001F600".is_valid_scalar() ? "Yes" : "No"); // Yes
}
```

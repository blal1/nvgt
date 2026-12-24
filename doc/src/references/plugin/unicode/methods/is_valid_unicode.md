# is_valid_unicode
Checks whether a string is valid UTF-8.

`bool string::is_valid_unicode() const;`

## Returns:
bool: true if the whole string is valid UTF-8, false otherwise.

## Remarks:
Strings in NVGT can hold any bytes, so text that comes from a file, the network or another program isn't always valid. Text in an older encoding usually isn't, if it contains accented letters. In that case, `string_recode(text, "windows-1252", "UTF-8")` can convert it, if this is the encoding that was used.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("éè".is_valid_unicode()); // true
	println("caf\xE9".is_valid_unicode()); // false, this is how older encodings store é
}
```

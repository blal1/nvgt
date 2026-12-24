# font_tag_to_string
Convert a number text_font uses for a 4 character code, such as text_font::script, back to the code.

`string font_tag_to_string(uint tag);`

## Arguments:
* uint tag: the code as a number.

## Returns:
string: the 4 character code.

## Example:
```NVGT
void main() {
	uint tag = font_string_to_tag("Arab");
	alert("Script", tag + " stands for " + font_tag_to_string(tag)); // Arab
}
```

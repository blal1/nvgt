# html_entities_decode
Replace the HTML entities in a string, such as `&amp;`, `&lt;` or `&#233;`, with the characters they stand for.

`string html_entities_decode(const string&in input);`

## Arguments:
* const string&in input: the text to decode, such as text taken from a web page.

## Returns:
string: the decoded text, in UTF-8.

## Example:
```NVGT
void main() {
	alert("Decoded", html_entities_decode("Fish &amp; chips cost &lt; 10 &#8364;")); // Fish & chips cost < 10 €
}
```

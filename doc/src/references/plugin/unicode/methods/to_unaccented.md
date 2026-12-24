# to_unaccented
Removes accents and similar marks from the letters of a string.

`string string::to_unaccented() const;`

## Returns:
string: the string without accents.

## Remarks:
This is useful to let users find something without typing its accents.

Only marks that Unicode considers separate from the letter are removed. Letters such as ø, ł, đ, ß and æ are unchanged, so the result isn't always ASCII.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("crème brûlée".to_unaccented()); // creme brulee
	println("Việt Nam".to_unaccented()); // Viet Nam
	println("José García".to_unaccented().casefold()); // jose garcia
}
```

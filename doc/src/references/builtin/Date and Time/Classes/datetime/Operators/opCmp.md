# opCmp
Compare this datetime with another one, which makes the operators `<`, `<=`, `>` and `>=` available.

`int datetime::opCmp(const datetime&in other) const;`

## Arguments:
* const datetime&in other: the datetime to compare with.

## Returns:
int: -1 if this datetime is earlier, 0 if both are equal and 1 if this datetime is later.

## Example:
```NVGT
void main() {
	datetime deadline(2024, 5, 8);
	datetime now;
	alert("Deadline", now > deadline ? "It has passed." : "There is still time.");
}
```

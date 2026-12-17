# opAssign
Assign another UUID to this one.

`uuid& uuid::opAssign(const uuid&in other);`

## Arguments:
* const uuid&in other: the UUID to copy.

## Returns:
uuid&: a reference to this UUID after assignment.

## Example:
```nvgt
void main() {
	uuid a = uuid_generate();
	uuid b;
	b = a;
	alert("Assigned", b.str);
}
```

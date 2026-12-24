# opAssign
Make an any object hold the same value as another one, using the = operator.

`any& any::opAssign(any&in other);`

## Arguments:
* any&in other: the object whose value should be copied.

## Returns:
any&: this object.

## Remarks:
The previous value is discarded. If the other object holds an object, it is copied, and if it holds a handle, both refer to the same object afterwards. To store any other kind of value, use the store method.

## Example:
```NVGT
void main() {
	any a = 5;
	any b = "hello";
	a = b;
	b.store("goodbye"); // Doesn't change a.
	string text;
	if (a.retrieve(text)) alert("a contains", text); // hello
}
```

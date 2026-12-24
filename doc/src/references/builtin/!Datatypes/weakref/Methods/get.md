# get
Returns a handle to the object that a weakref refers to.

1. `T@ weakref::get() const;`
2. `const T@ const_weakref::get() const;`

## Returns:
T@: a handle to the object, or null if it no longer exists or none was assigned.

## Remarks:
Always test the result for null. The returned handle is a normal one, so the object can't be destroyed as long as you hold it. Fetch it when you need it, and don't store it anywhere, otherwise the weakref loses its purpose.

## Example:
```NVGT
class door {
	bool open = false;
}

void main() {
	door front;
	weakref<door> observer(front);
	door@ d = observer.get();
	if (d !is null) alert("Open?", d.open); // false
	weakref<door> nothing;
	alert("Is it null?", nothing.get() is null); // true
}
```

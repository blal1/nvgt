# const_weakref
Refers to an object without keeping it alive, and only allows reading it.

1. `const_weakref<T>();`
2. `const_weakref<T>(const T@ object);`

## Arguments:
* const T@ object (2): the object to refer to.

## Remarks:
This class works like weakref, but its get method returns a const handle. With such a handle, you can read the properties of the object and call its const methods, but not change it. Use it for code that only observes, and wherever you only have a const handle to begin with, since a weakref can't be created from one.

A normal weakref can be assigned to a const_weakref with `@c = w;`, but not the other way round.

These are the methods behind the operators, which are used in the same way as those of weakref:

* `const_weakref<T>& const_weakref::opHndlAssign(const T@ object);`
* `const_weakref<T>& const_weakref::opHndlAssign(const const_weakref<T>&in other);`
* `const_weakref<T>& const_weakref::opHndlAssign(const weakref<T>&in other);`
* `const_weakref<T>& const_weakref::opAssign(const const_weakref<T>&in other);`
* `bool const_weakref::opEquals(const T@ object) const;`
* `bool const_weakref::opEquals(const const_weakref<T>&in other) const;`
* `bool const_weakref::opEquals(const weakref<T>&in other) const;`
* `const T@ const_weakref::opImplCast() const;`

## Example:
```NVGT
class monster {
	int health = 50;
	void hit(int damage) { health -= damage; }
	bool is_alive() const { return health > 0; }
}

void main() {
	monster@ rat = monster();
	const_weakref<monster> watched(rat);
	const monster@ m = watched.get();
	// m.hit(10) wouldn't compile, since the handle is const.
	if (m !is null) alert("Alive?", m.is_alive()); // true
	@m = null;
	@rat = null; // This was the last handle.
	alert("Gone?", watched.get() is null); // true
}
```

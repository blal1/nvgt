# weakref
Refers to an object without keeping it alive.

1. `weakref<T>();`
2. `weakref<T>(T@ object);`

## Arguments:
* T@ object (2): the object to refer to.

## Remarks:
An object exists for as long as there is at least one handle to it. A weakref doesn't count. When the last handle has disappeared, the object is destroyed, and the weakref then gives null.

This is useful in two cases:

* An object wants to know another one, but shouldn't prevent it from disappearing. For example, a homing missile knows its target, but the target may be destroyed by someone else first.
* Two objects refer to each other, for example a player with a list of items, and items that know their owner. With normal handles in both directions, neither would be destroyed until the garbage collector finds them. If the item refers to the owner with a weakref, both disappear at once when they are no longer needed.

T can be one of your own classes, or a built-in type that supports weak references.

A weakref is a value and not a handle, so declare it without an @. These operations are possible:

* `@w = object;` lets it refer to another object, and `@w = null;` to none.
* `T@ handle = w;` or `w.get()` gives a normal handle, or null.
* `w == object` and `w1 == w2` tell whether both refer to the same object.
* `w1 = w2;` or `@w1 = w2;` lets the first one refer to the same object as the second one. No object is copied.

If you only want to read the object, you can use the class const_weakref instead.

These are the methods behind the operators:

* `weakref<T>& weakref::opHndlAssign(T@ object);`
* `weakref<T>& weakref::opHndlAssign(const weakref<T>&in other);`
* `weakref<T>& weakref::opAssign(const weakref<T>&in other);`
* `bool weakref::opEquals(const T@ object) const;`
* `bool weakref::opEquals(const weakref<T>&in other) const;`
* `T@ weakref::opImplCast();`

The page Memory Management Information explains the background.

## Example:
```NVGT
class monster {
	string name;
	monster(string name) { this.name = name; }
}

class missile {
	weakref<monster> target;
	missile(monster@ target) { @this.target = target; }
	string describe() {
		monster@ m = target.get();
		if (m is null) return "The missile has lost its target.";
		return "The missile is following the " + m.name + ".";
	}
}

void main() {
	monster@ dragon = monster("dragon");
	missile m(dragon);
	alert("Missile", m.describe()); // The missile is following the dragon.
	@dragon = null; // Destroys the dragon, since this was the only handle to it.
	alert("Missile", m.describe()); // The missile has lost its target.
}
```

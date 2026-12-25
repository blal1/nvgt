# Language Quick Reference

This page reminds you how each element of the language is written, with a tiny example and few words. If you are learning, read the Game Development Tutorial instead. For the exact rules and the exceptions, see the AngelScript Language Reference, whose sections are in nearly the same order.

Every example is a complete program. They print to the console, so run them from a terminal. The comment after a line shows what it prints.

## Program and Comments

```NVGT
#pragma console // This script writes to the console.
#include "size.nvgt" // Use another script.

/* A comment
over several lines. */
int counter = 0; // A global variable.

void main() { // The program begins here.
	counter++; // Statements end with a semicolon.
	{ // A block.
		println(counter); // 1
	}
}
```

Use `int main()` and `return` to end with an exit code.

## Variables and Constants

```NVGT
#pragma console

const int MAX_LIVES = 3;

void main() {
	int lives = MAX_LIVES; // Type, name, value.
	int x = 1, y = 2; // Several at once.
	auto speed = 2.5; // The type comes from the value: double.
	string name; // Objects begin empty.
	bool ready = true;
	println(lives + " " + (x + y) + " " + speed + " " + ready); // 3 3 2.5 true
}
```

With classes, arrays and dictionaries, `auto` gives a handle, not a copy.

## Number Types

* `int8`, `int16`, `int` (also `int32`), `int64`: whole numbers with 8, 16, 32 and 64 bits.
* `uint8`, `uint16`, `uint` (also `uint32`), `uint64`: the same without negative numbers.
* `float`: about 7 digits. `double`: about 15 digits.
* `bool`: `true` or `false`.

```NVGT
#pragma console

void main() {
	println(1'000'000); // 1000000
	println(0xff + 0b101 + 0o17); // 255 + 5 + 15 = 275
	float f = 1.5f; // f marks a float.
	double d = 2e3; // 2000
	println(f * d); // 3000
	println(7 / 2); // 3: integers lose the fraction.
	println(7 / 2.0); // 3.5
	println(double(7) / 2); // 3.5
	println(int(3.9)); // 3
	println(round(3.14159, 2)); // 3.14
}
```

## Operators

* Arithmetic: `+`, `-`, `*`, `/`, `%` (remainder), `**` (power).
* Change by one: `x++`, `x--`, `++x`, `--x`.
* Assignment: `=`, and the short forms `+=`, `-=`, `*=`, `/=`, `%=`, `**=`, `&=`, `|=`, `^=`, `<<=`, `>>=`, `>>>=`.
* Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`. For handles: `is`, `!is`.
* Logic: `and` or `&&`, `or` or `||`, `not` or `!`, `xor` or `^^`.
* Bits: `&`, `|`, `^`, `~`, `<<`, `>>`, `>>>`.
* Choice: `condition ? a : b`.

```NVGT
#pragma console

void main() {
	int x = 17;
	println(x % 5); // 2
	println(2 ** 10); // 1024
	x += 3;
	println(x); // 20
	println(x > 10 and not (x == 15)); // true
	println(x < 100 ? "small" : "large"); // small
	int flags = 1 | 4; // Switch bits on.
	println(flags & 4 != 0); // true: the bit is set.
	flags &= ~4; // Switch a bit off.
	println(flags); // 1
}
```

## Strings

```NVGT
#pragma console

void main() {
	string name = "Ada";
	string text = "Hello, " + name + "! " + 3; // Joins texts and numbers.
	text += "."; // Attaches something.
	println(text); // Hello, Ada! 3.
	println('Single quotes allow "double" ones inside.');
	println("Quote \" backslash \\ tab \t new line \n");
	println("Two parts "
		"are joined.");
	println("""Backslashes \ and "quotes" mean nothing special here.""");
	println(name.length() + " " + name[0] + " " + name.upper()); // 3 A ADA
	println("abcdef".substr(1, 3)); // bcd
	println("abcdef".find("cd")); // 2, or -1
	println("a-b".replace("-", "+")); // a+b
	println(join("a,b,c".split(","), " ")); // a b c
	println("%0 has %1 points.".format(name, 12)); // Ada has 12 points.
	println(parse_int("42") + 1); // 43
	println(parse_double("2.5") * 2); // 5
}
```

## Conditions

```NVGT
#pragma console

void main() {
	int health = 20;
	if (health <= 0) println("dead");
	else if (health < 50) println("wounded"); // wounded
	else println("fine");

	switch (health) { // Whole numbers and enums only.
		case 10:
		case 20:
			println("ten or twenty"); // ten or twenty
			break;
		default:
			println("something else");
	}
}
```

A condition must be a `bool`: write `if (count > 0)`, not `if (count)`.

## Loops

```NVGT
#pragma console

void main() {
	for (int i = 0; i < 3; i++) print(i + " "); // 0 1 2
	println("");

	int n = 3;
	while (n > 0) n--;

	do {
		n++;
	} while (n < 5);
	println(n); // 5

	string[] items = {"rope", "lamp"};
	foreach (string item : items) println(item); // rope, lamp
	foreach (string item, uint index : items) println(index + " " + item); // 0 rope, 1 lamp

	for (int i = 0; i < 10; i++) {
		if (i == 1) continue; // Next round.
		if (i == 3) break; // Leave the loop.
		println(i); // 0, 2
	}
}
```

## Functions

```NVGT
#pragma console

int add(int a, int b) { return a + b; }

void greet(string name = "stranger", bool loud = false) { // Default values.
	println("Hello " + (loud ? name.upper() : name));
}

string kind(int value) { return "number"; } // Two functions with one name.
string kind(string value) { return "text"; }

void split_time(int seconds, int &out minutes, int &out rest) { // Several results.
	minutes = seconds / 60;
	rest = seconds % 60;
}

void double_it(int &inout value) { value *= 2; } // Changes the caller's variable.

uint length_of(const string &in text) { return text.length(); } // Reads without copying.

void main() {
	println(add(2, 3)); // 5
	greet(); // Hello stranger
	greet(loud: true); // Hello STRANGER
	println(kind(5) + " " + kind("5")); // number text
	int m, s;
	split_time(125, m, s);
	println(m + ":" + s); // 2:5
	double_it(m);
	println(m); // 4
	println(length_of("four")); // 4
}
```

## Enums and Type Names

```NVGT
#pragma console

enum direction {
	NORTH, // 0
	EAST, // 1
	SOUTH = 10,
	WEST // 11
}

typedef int64 entity_id; // Only for primitive types.

void main() {
	direction d = EAST;
	int number = d;
	println(number); // 1
	d = direction(10);
	println(d == direction::SOUTH); // true
	entity_id id = 5000000000;
	println(id); // 5000000000
}
```

## Arrays

```NVGT
#pragma console

void main() {
	int[] a = {5, 1, 4};
	int[] zeros(3); // 0 0 0
	int[] sevens(2, 7); // 7 7
	println(a[0] + " " + a[-1]); // 5 4: first and last.
	println(a.length()); // 3
	a.insert_last(9); // 5 1 4 9
	a.insert_at(0, 3); // 3 5 1 4 9
	a.remove_at(1); // 3 1 4 9
	a.remove_last(); // 3 1 4
	a.sort_ascending(); // 1 3 4
	println(a.find(4)); // 2, or -1
	a.sort(function(x, y) { return x > y; }); // 4 3 1
	a.resize(5); // 4 3 1 0 0
	println(a.is_empty()); // false
	int[] copy = a; // A copy.
	int[]@ same = a; // A handle to the same array.
	int[][] map(3, int[](4)); // 3 rows of 4.
	map[2][3] = 1;
}
```

## Dictionaries

```NVGT
#pragma console

void main() {
	dictionary d = {{"name", "Ada"}, {"level", 3}};
	d["gold"] = 50; // Or d.set("gold", 50).
	println(int(d["gold"])); // 50
	int armor = 0;
	if (!d.get("armor", armor)) println("no armor"); // no armor
	println(d.exists("level")); // true
	d.delete("level");
	println(d.size()); // 2
	string[]@ keys = d.get_keys();
	foreach (auto value, string key : d) println(key); // name, gold in any order
}
```

To store an object as a handle: `d.set("key", @object);`. To read it: `d.get("key", @handle)`.

## Classes

```NVGT
#pragma console

class monster {
	string name; // Property.
	private int hp = 10; // Only for this class.
	protected int strength = 2; // Also for derived classes.

	monster() { name = "monster"; } // Constructor.
	monster(string name) { this.name = name; }
	~monster() { println(name + " is gone."); } // Destructor.

	void hurt(int amount) { hp -= amount; } // Method.
	bool is_alive() const { return hp > 0; } // Doesn't change the object.

	int health { // Virtual property.
		get const { return hp; }
		set { hp = value; }
	}
	int get_double_health() const property { return hp * 2; } // The other form.
}

void main() {
	monster m; // Without arguments.
	monster rat("rat"); // With arguments.
	rat.hurt(3);
	rat.health += 1;
	println(rat.health + " " + rat.double_health); // 8 16
}
```

## Handles

```NVGT
#pragma console

class monster {
	int health = 10;
}

void hurt(monster@ m) { m.health--; } // Works on the original.

void main() {
	monster rat;
	monster@ target; // null
	println(target is null); // true
	@target = rat; // Refer to the rat.
	hurt(target);
	println(rat.health); // 9
	println(target is rat); // true: the same object.
	@target = monster(); // A new object.
	println(target !is rat); // true
	target = rat; // Without @: copies the contents.
	monster@[] list = {rat, target}; // An array of handles.
	println(list.length()); // 2
	@target = null; // Let go.
}
```

## Inheritance

```NVGT
#pragma console

abstract class animal { // No objects of this class itself.
	string name;
	animal(string name) { this.name = name; }
	string sound() { return "..."; }
	void sleep() final { println("zzz"); } // Can't be overridden.
}

final class dog : animal { // Can't be derived from.
	dog() { super("dog"); }
	string sound() override { return "woof " + animal::sound(); }
	void fetch() { println("stick!"); }
}

void main() {
	animal@ a = dog();
	println(a.name + ": " + a.sound()); // dog: woof ...
	dog@ d = cast<dog>(a); // null if it isn't a dog.
	if (d !is null) d.fetch(); // stick!
}
```

## Interfaces and Mixins

```NVGT
#pragma console

interface usable {
	void use();
}

mixin class counted { // Copied into each class that names it.
	int uses = 0;
	void count() { uses++; }
}

class lamp : usable, counted {
	void use() {
		count();
		println("Click. " + uses);
	}
}

void main() {
	usable@ u = lamp();
	u.use(); // Click. 1
	u.use(); // Click. 2
}
```

## Operators for Your Classes

```NVGT
#pragma console

class point {
	int x, y;
	point(int x, int y) { this.x = x; this.y = y; }
	point opAdd(const point &in o) const { return point(x + o.x, y + o.y); } // +
	point opNeg() const { return point(-x, -y); } // - before a value
	bool opEquals(const point &in o) const { return x == o.x and y == o.y; } // == and !=
	int opCmp(const point &in o) const { return x - o.x; } // < <= > >= and sorting
	point& opAddAssign(const point &in o) { x += o.x; y += o.y; return this; } // +=
	int& opIndex(int i) { if (i == 0) return x; return y; } // []
	int opCall(int factor) const { return x * factor; } // ()
	string opImplConv() const { return x + "," + y; } // Conversion to string.
}

void main() {
	point a(1, 2), b(3, 4);
	println(string(a + b)); // 4,6
	println(string(-a)); // -1,-2
	println(a == b); // false
	println(a < b); // true
	a += b;
	a[0] = 9;
	println(a[0]); // 9
	println(a(2)); // 18
}
```

## Functions as Values

```NVGT
#pragma console

funcdef int operation(int, int);

int add(int a, int b) { return a + b; }

class machine {
	int extra = 100;
	int run(int a, int b) { return a + b + extra; }
}

int apply(operation@ op) { return op(2, 3); }

void main() {
	operation@ op = add; // A function.
	println(op(2, 3)); // 5
	println(apply(function(a, b) { return a * b; })); // 6: without a name.
	machine m;
	println(apply(operation(m.run))); // 105: a method of an object.
	@op = null;
	println(op is null); // true
}
```

## Namespaces

```NVGT
#pragma console

namespace ui {
	int volume = 5;
	void beep() { println("beep"); }
}

int volume = 9;

void main() {
	println(ui::volume); // 5
	println(::volume); // 9: the global one.
	using namespace ui;
	beep(); // beep
}
```

## Exceptions

```NVGT
#pragma console

void main() {
	try {
		int[] empty;
		println(empty[0]);
	} catch {
		println(get_exception_info()); // Index out of bounds
	}
	try {
		throw("My own error");
	} catch {
		println(get_exception_info()); // My own error
	}
	assert(1 + 1 == 2); // Throws if the condition is false.
}
```

## Special Containers

```NVGT
#pragma console

class lamp {}

void main() {
	grid<int> g(3, 2); // Width and height.
	g[2, 1] = 5;
	println(g[2, 1]); // 5

	any a("text"); // One value of any type.
	string s;
	println(a.retrieve(s)); // true

	lamp@ l = lamp();
	ref@ r = l; // A handle to any class.
	println(cast<lamp>(r) is l); // true

	weakref<lamp> w(l); // Doesn't keep the object alive.
	println(w.get() !is null); // true
}
```

## Preprocessor

```NVGT
#pragma console

void main() {
	#if desktop
	println("A computer."); // On Windows, macOS and Linux.
	#endif
	#if_not desktop
	println("A phone or tablet."); // On Android and iOS.
	#endif
}
```

* `#include "file.nvgt"`: use another script. Wildcards such as `"levels/*.nvgt"` are allowed.
* `#define CHEATS`: define a word of your own, which `#if CHEATS` and `#if_not CHEATS` can test.
* Words defined by NVGT: `windows`, `linux`, `mac`, `android`, `ios`, `desktop`, `mobile`, `arm64`, `include` and `plugin_` followed by the name of a loaded plugin.
* `#pragma asset "sounds"`: ship files with the compiled game.
* `#pragma plugin name`: load a plugin.
* `#pragma config "key=value"`: set an option.

There is no `#else`.

## A Game Loop

```NVGT
#include "speech.nvgt"

void main() {
	show_window("My Game");
	timer clock;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5); // Never forget this.
		if (key_pressed(KEY_SPACE)) speak("Space"); // Once per press.
		if (key_down(KEY_RIGHT) and clock.elapsed >= 200) { // While held.
			clock.restart();
			speak("Step");
		}
	}
}
```

## Frequent Mistakes

* `Expected ';'`: the semicolon is missing at the end of the line before.
* `No matching symbol`: a typing mistake, a wrong capital letter, or a missing `#include`.
* `No matching signatures to`: the function exists, but not with these arguments.
* `Expression must be of boolean type`: you wrote `if (x)` for a number, or `=` instead of `==`.
* `Not all paths return a value`: a `return` is missing at the end of the function.
* `No default constructor for object of type`: the class has only constructors with parameters. Add one without, or use a handle.
* `Null pointer access` while running: a handle refers to nothing. Test it with `is null`, and check that you wrote `@` when you assigned it.
* `Index out of bounds` while running: the last element has the index `length() - 1`.
* The result of a division is 0: both numbers are integers.
* Changes to an object have no effect: you changed a copy. Use a handle.

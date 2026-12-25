# AngelScript Language Reference

This page describes the scripting language that NVGT uses: AngelScript, version 2.40, with the options and the preprocessor that NVGT adds. It is meant to be searched and read by section. If you have never programmed, start with the Game Development Tutorial, which teaches the same things step by step. If you only want to see how something is written, use the Language Quick Reference.

AngelScript is statically typed: every variable has a type that never changes, and the compiler checks the whole script before the first line runs. The syntax is close to C++, C# and Java, but there are no raw pointers and memory is released for you.

If you come from BGT, almost everything you know still applies, since BGT used an older AngelScript. The section "Differences from BGT" at the end lists what changed in the language.

## Structure of a Script

A script is one or more text files, normally with the .nvgt extension. At the top level (outside of any braces) it can contain only declarations: functions, global variables, classes, interfaces, mixins, enums, typedefs, funcdefs, namespaces, imports, and preprocessor directives. Instructions must be inside functions.

Declarations can appear in any order. A function can call another one that is written further down, and a class can use a class declared later.

Execution starts in one of these functions, the entry point:

* `void main()`: the usual one. The program ends when it returns.
* `int main()`: the same, but the returned number becomes the exit code of the program.
* `bool app_iterate()` or `app_result app_iterate()`: called over and over by NVGT for as long as the game runs, for scripts that don't want to write their own loop.

If a function `void on_exit()` exists, it is called when the program ends.

```NVGT
int lives = 3; // A global variable, created before main begins.

void main() {
	report();
}

void report() {
	alert("Lives", "You have " + lives + " lives.");
}
```

Statements end with a semicolon. A group of statements between `{` and `}` is a block, and can be used wherever a single statement is allowed. Spaces, tabs and line breaks between words have no meaning, so indentation is for human readers only.

## Comments

NVGT ignores comments when it runs your code.

### Single-Line Comments

Two slashes comment out the rest of the line:

```NVGT
// This is a single-line comment.
int health = 100; // This one follows some code.
```

### Multi-Line Comments

`/*` begins a comment and `*/` ends it, on the same line or many lines later. These comments can't be nested: the first `*/` ends the comment.

```NVGT
/*
This comment spans several lines.
It is also a quick way to disable a piece of code.
*/
```

## Identifiers

Identifiers are the names you give to variables, functions, classes and so on. They:

* start with a letter from a to z in either case, or an underscore
* continue with letters, digits and underscores
* are case-sensitive: `health` and `Health` are two different names
* can't be a reserved word

The configuration option `scripting.allow_unicode_identifiers` also permits letters from other alphabets.

```NVGT
int player_health;
int _counter;
int score2;
// int 2score; // Error: starts with a digit.
// int my-var; // Error: this means "my minus var".
```

The reserved words are: `and`, `auto`, `bool`, `break`, `case`, `cast`, `catch`, `class`, `const`, `continue`, `default`, `do`, `double`, `else`, `enum`, `false`, `float`, `for`, `foreach`, `funcdef`, `if`, `import`, `in`, `inout`, `int`, `int8`, `int16`, `int32`, `int64`, `interface`, `is`, `mixin`, `namespace`, `not`, `null`, `or`, `out`, `private`, `protected`, `return`, `switch`, `true`, `try`, `typedef`, `uint`, `uint8`, `uint16`, `uint32`, `uint64`, `using`, `void`, `while`, `xor`.

The words `abstract`, `delete`, `explicit`, `external`, `final`, `from`, `function`, `get`, `override`, `property`, `set`, `shared`, `super` and `this` have a special meaning in certain places. It is best not to use them as names. The names of NVGT's own types, such as `timer`, `sound`, `grid` or `ref`, are also taken.

## Variables

A declaration is a type followed by a name, with an optional starting value. Several variables of the same type can be declared at once.

```NVGT
int score = 0;
float x = 1.5, y = 2.5;
string name;
```

Always give local variables of primitive types (numbers and booleans) a starting value. Without one, they contain whatever happened to be in memory. Strings, arrays, dictionaries and other objects always start out empty or in their default state.

### Scope

A variable declared inside a block exists until the end of that block. A variable declared outside of every function is global: it exists for the whole program and can be used from any function.

The same name can't be declared twice in one block, but an inner block can reuse a name from an outer one, and then hides it. To reach a hidden global variable, write `::` before its name.

```NVGT
#pragma console
int level = 1;

void main() {
	int level = 5; // Hides the global variable.
	println(level); // 5
	println(::level); // 1
}
```

### Constants

A variable declared with `const` can't be changed after it received its starting value.

```NVGT
const int MAX_HEALTH = 100;
const string GAME_TITLE = "Cave of Bats";
```

### Automatic Types (auto)

With `auto`, the compiler takes the type from the starting value, so a starting value is required. Use `auto@` for a handle (see Object Handles).

```NVGT
auto count = 5; // int
auto speed = 2.5; // double
auto parts = "a b".split(" "); // string[]@, a handle to an array
```

With objects that support handles, such as your own classes, arrays and dictionaries, `auto` creates a handle to the existing object, even without the `@`. It doesn't make a copy as the full type would:

```NVGT
#pragma console

void main() {
	int[] original = {1, 2};
	int[] copy = original;
	auto same = original; // A handle to the original.
	same[0] = 50;
	println(original[0] + " " + copy[0]); // 50 1
}
```

Numbers, strings and small value types such as `vector` are copied in both cases.

`auto` can't be the element type of an array: `auto[]` is an error.

If the starting value is a string, an array or another object that is const, the new variable is const too. Numbers don't pass this on.

## Primitive Types

### Integer Types

Integers are whole numbers. Types that begin with u are unsigned: they can't be negative, and reach twice as high.

* `int8`: -128 to 127
* `uint8`: 0 to 255
* `int16`: -32,768 to 32,767
* `uint16`: 0 to 65,535
* `int` or `int32`: -2,147,483,648 to 2,147,483,647
* `uint` or `uint32`: 0 to 4,294,967,295
* `int64`: about minus to plus 9.2 quintillion
* `uint64`: 0 to about 18.4 quintillion

`int` is the right choice unless you have a reason to use another type.

When a result doesn't fit, it wraps around to the other end of the range without any error: a `uint8` of 255 plus 1 becomes 0, and a `uint` of 0 minus 1 becomes 4,294,967,295. Take care with expressions such as `list.length() - 1`, since lengths are unsigned. There are two exceptions to this rule: a power that doesn't fit throws the exception "Overflow in exponent operation", and dividing the lowest `int` or `int64` by -1, also with `%`, throws "Overflow in integer division". If the compiler can already see this in a calculation with constants, it reports it as an error.

Avoid comparing a signed number that may be negative with an unsigned one, because one of them must be converted first. `-1 < list.length()` is false: the -1 becomes 4,294,967,295. Write `int(list.length())` in such a case.

Integers can be written in several ways:

```NVGT
int decimal = 1000000;
int readable = 1'000'000; // Apostrophes may separate digits.
int hexadecimal = 0xff; // 255
int binary = 0b1010; // 10
int octal = 0o17; // 15
int also_decimal = 0d15; // 15
int64 big = 9223372036854775807;
```

A number written this way is an `int` if it fits, otherwise an `int64`, and a `uint64` if it is even larger. In the forms with a letter it is a `uint` or `uint64`. A leading zero alone has no meaning: `017` is 17.

### Floating-Point Types

These store numbers with a fractional part:

* `float`: 32 bits, about 7 significant digits
* `double`: 64 bits, about 15 significant digits

A number written with a decimal point is a `double`; add `f` for a `float`. The exponent form is also available.

```NVGT
float speed = 1.5f;
double precise = 3.141592653589793;
double large = 1.5e6; // 1500000
```

Most fractions can't be stored exactly, so don't test the result of a calculation with `==`. Use a comparison such as `<=`, or test whether the difference is small: `abs(a - b) < 0.001`.

### Boolean Type

`bool` is either `true` or `false`.

```NVGT
bool alive = true;
bool game_over = false;
```

Conditions must be of type `bool`. A number isn't accepted, so `if (lives)` is a compile error: write `if (lives > 0)`. This also means that the classic mistake `if (lives = 3)`, with one equal sign, is caught by the compiler.

### Conversions

Numbers are converted to other number types when needed, without a message. Converting to an integer drops the fraction instead of rounding: 3.7 becomes 3 and -3.7 becomes -3. Use `round` if you want rounding.

To convert explicitly, use the type like a function:

```NVGT
int hits = 3, shots = 4;
float accuracy = float(hits) / shots; // 0.75. Without float(), this would be 0.
int percent = int(accuracy * 100); // 75
```

`cast<type>` doesn't work for numbers. It is only for handles, see Inheritance.

Booleans and numbers aren't converted into each other. Write `count > 0` in one direction and `flag ? 1 : 0` in the other.

Numbers and booleans become text automatically when they are added or assigned to a string. For the other direction use `parse_int` and `parse_double`. `parse_float` returns a `float`, whose inaccuracy becomes visible when it is stored in a `double`.

A `double` that becomes text in this way has up to 15 significant digits: `"" + 1.0 / 3` is 0.333333333333333. A `float` is converted to a `double` first, so `"" + 0.1f` gives 0.100000001490116. A `float` passed directly to `print` or `println` is written with 7 digits instead, which hides this, so `println(0.1f)` writes 0.1. Use `round` or `format_float` to choose the number of digits. `format_float(2.5, "", 0, 2)` is 2.50.

## Strings

Strings hold text. They are objects with many methods, all listed in the reference under Datatypes.

A string is a series of bytes, and NVGT expects the text in UTF-8. Letters outside of English take more than one byte, so `length()` and the index operator count bytes, not letters.

### String Literals

Text can be put between double or single quotes. Both work the same way, which is handy when the text contains the other kind.

```NVGT
string name = "Ada";
string line = 'She said "hello".';
string greeting = "Hello, " + name + "!";
```

Literals that follow each other are joined, so long text can be spread over several lines:

```NVGT
string intro = "You wake up in a dark cave. "
	"Somewhere, water is dripping.";
```

Text between triple quotes can span several lines and is taken literally: backslashes and quotes have no special meaning. If it does span several lines, the first line is dropped when it contains only spaces and tabs, and so are spaces and tabs in front of the closing quotes. In the following example the text therefore begins with "Use", and ends with a line break after "fire.". To avoid that line break, put the closing quotes directly after the last word.

```NVGT
string help = """
Use the arrow keys to move.
Press "space" to fire.
""";
```

### Escape Characters

In a normal literal, a backslash followed by another character stands for something that is difficult to type:

* `\n`: new line
* `\r`: carriage return
* `\t`: tab
* `\"`: double quote
* `\'`: single quote
* `\\`: one backslash
* `\0`: a zero byte
* `\x41`: the byte with this hexadecimal value, of 1 or 2 digits
* `\u00e9`: the Unicode character with this number, 4 hexadecimal digits
* `\U0001f600`: the same with 8 digits

```NVGT
string path = "sounds\\step.ogg";
string message = "First line\nSecond line";
```

Any other character after a backslash is an error in your text that the compiler doesn't report unless warnings are switched on: it leaves both characters out. A Windows path with single backslashes, such as `"sounds\door.ogg"`, thus becomes "soundsoor.ogg".

A normal literal must end on the line where it began. The option `scripting.allow_multiline_strings` lifts this restriction.

### String Methods

```NVGT
#pragma console

void main() {
	string text = "Hello World";
	println(text.length()); // 11
	println(text.lower()); // hello world
	println(text.find("World")); // 6, or -1 when not found
	println(text.substr(0, 5)); // Hello
	println(text.slice(-5)); // World
	println(text.replace("World", "NVGT")); // Hello NVGT
	println(text[0]); // H
	string[] parts = "apple,banana,cherry".split(",");
	println(parts[1]); // banana
	println(join(parts, " and ")); // apple and banana and cherry
	println("ha" * 3); // hahaha
}
```

A string can be compared with `==`, `!=`, `<` and the like. The order is that of the bytes, so all English capital letters come before the small ones, and "10" comes before "9".

Brackets give the byte at a position as a string of its own, and can also replace it: `text[0] = "J";`. Unlike those of arrays, the positions can't be negative, and one outside of the string throws the exception "Out of range". Use `text.slice(-1)` for the last character.

## Enumerations

An enum is a list of named whole numbers. The first gets 0 and each following one is higher by 1, unless you give a value.

```NVGT
#pragma console

enum direction {
	NORTH, // 0
	EAST, // 1
	SOUTH, // 2
	WEST // 3
}

enum weapon : uint8 { // The storage type is optional; int is the default.
	FIST,
	SWORD = 10,
	AXE, // 11
	GREAT_AXE = AXE * 2
}

void main() {
	direction facing = EAST;
	if (facing == EAST) println("You face east.");
	int number = facing; // An enum converts to a number by itself.
	facing = direction(number + 1); // The other way must be explicit.
	println(facing == direction::SOUTH); // true
}
```

Enums are declared outside of functions. If two enums contain the same name, write the enum name and `::` before the value, as in `direction::SOUTH`. An enum in a namespace is written with both: `map::direction::SOUTH`.

Things to know:

* The value of a member can be negative, and can be calculated from constants and other members.
* The storage type can be any integer type, from `int8` to `uint64`. A value that doesn't fit into it is cut off without an error. The storage type matters if you keep very many values in an array, or need more than 32 bits.
* An enum variable without a starting value contains whatever was in memory. In arrays and grids, the elements start as 0, even if no member has that value.
* `direction(99)` is allowed. Nothing checks that a member with this number exists, so give your `switch` a `default` case.
* `|` and the other operators give a number. To store the result, convert it back: `flags = option(flags | 4);`.
* Added to a string, an enum gives its number.

## Arrays

An array is a list of values of one type. The type is written as the element type followed by `[]`. The older form `array<int>` means the same as `int[]`.

### Declaring and Initializing Arrays

```NVGT
int[] empty; // No elements yet.
int[] scores(10); // 10 elements, all 0.
int[] lives(4, 3); // 4 elements, all 3.
string[] colors = {"red", "green", "blue"};
```

### Accessing Elements

Elements are numbered from 0. A negative index counts from the end, so -1 is the last element. An index outside of the array throws the exception "Index out of bounds".

```NVGT
int[] numbers = {10, 20, 30, 40, 50};
int first = numbers[0]; // 10
int last = numbers[-1]; // 50
numbers[2] = 100;
```

### Array Methods

These are the most used methods. The reference lists them all under Containers.

```NVGT
int[] data = {5, 1, 4};
uint size = data.length(); // 3
data.insert_last(2); // {5, 1, 4, 2}
data.insert_at(0, 9); // {9, 5, 1, 4, 2}
data.remove_at(1); // {9, 1, 4, 2}
data.remove_last(); // {9, 1, 4}
data.sort_ascending(); // {1, 4, 9}
data.reverse(); // {9, 4, 1}
int position = data.find(4); // 1, or -1 when absent
data.resize(5); // {9, 4, 1, 0, 0}
bool nothing = data.is_empty(); // false
data.resize(0); // {}
```

Assigning an array copies all of its elements, and `==` compares the contents of two arrays.

### Multidimensional Arrays

An array can contain arrays. Each inner array has its own size and must be given one.

```NVGT
int[][] board(8, int[](8)); // 8 rows of 8 numbers.
board[2][5] = 1;
int[][] shape = {{1, 2, 3}, {4}}; // Rows may differ in length.
```

For a rectangular two-dimensional field there is also the `grid` type, described in the reference.

### Initialization Lists

The values between braces are an initialization list. They can be nested, and work for arrays, dictionaries and grids, but not for your own classes: give these a constructor instead. Where the compiler can't guess the type, put it before the list:

```NVGT
#pragma console

int sum(int[]@ values) {
	int result = 0;
	foreach (int v : values) result += v;
	return result;
}

void main() {
	println(sum({1, 2, 3})); // The type is known from the parameter.
	dictionary d;
	d["steps"] = int[] = {4, 5}; // Here it must be written.
}
```

## Dictionaries

A dictionary stores values under names, called keys. Keys are strings and are case-sensitive, and each value can be of a different type.

```NVGT
#pragma console

void main() {
	dictionary player = {{"name", "Hero"}, {"health", 100}};
	player["mana"] = 50;
	player.set("alive", true);

	// Reading with a conversion, when you know that the key exists:
	int health = int(player["health"]);
	string name = string(player["name"]);
	println(name + " has " + health + " health.");

	// Reading with a test, when you don't:
	int armor = 0;
	if (!player.get("armor", armor)) println("No armor.");

	if (player.exists("mana")) player.delete("mana");
	println(player.size()); // 3
	foreach (auto value, string key : player) println(key);
	player.delete_all();
}
```

Two things to remember: reading a missing key with brackets creates it, with an empty value, and `int x = d["health"];` without `int()` doesn't compile.

## Operators

### Arithmetic Operators

* `+`: addition, or joining strings
* `-`: subtraction, or negation when placed before one value
* `*`: multiplication
* `/`: division. Between two integers the fraction is dropped: `7 / 2` is 3. Between numbers with a fraction, `7.0 / 2` is 3.5.
* `%`: remainder of a division: `7 % 2` is 1
* `**`: power: `2 ** 10` is 1024
* `++` and `--`: add or subtract 1. `x++` gives the value before the change, `++x` the value after it.

Dividing by zero, or taking the remainder of a division by zero, throws the exception "Divide by zero", for floating-point numbers too.

### Assignment Operators

`=` stores a value. Each arithmetic and bitwise operator has a short form that combines it with an assignment: `x += 5` means `x = x + 5`. These are `+=`, `-=`, `*=`, `/=`, `%=`, `**=`, `&=`, `|=`, `^=`, `<<=`, `>>=` and `>>>=`.

Assignments can be chained: `a = b = 0;` sets both to 0.

### Comparison Operators

* `==`: equal
* `!=`: not equal
* `<`, `<=`, `>`, `>=`: less, less or equal, greater, greater or equal
* `is`, `!is`: whether two handles refer to the same object, or to none (see Object Handles)

### Logical Operators

* `&&` or `and`: true if both sides are true
* `||` or `or`: true if at least one side is true
* `^^` or `xor`: true if exactly one side is true
* `!` or `not`: reverses true and false

The words and the symbols mean exactly the same. An object can be used as a condition if its class has a method `bool opConv() const`.

With `and` and `or`, the right side is evaluated only if the left side didn't already decide the result. This makes tests like the following safe, because the array is never read when it is empty:

```NVGT
int[] list;
if (list.length() > 0 and list[0] == 5) alert("Found", "It starts with 5.");
```

### Bitwise Operators

These work on the individual bits of integers:

* `&`: and
* `|`: or
* `^`: exclusive or
* `~`: not
* `<<`: shift left
* `>>`: shift right, bringing in zeros
* `>>>`: shift right, keeping the sign

```NVGT
int flags = 0b0101;
flags |= 0b0010; // Switch a bit on: 0b0111.
flags &= ~0b0100; // Switch a bit off: 0b0011.
bool is_set = flags & 0b0001 != 0;
```

A shift by the size of the type or more isn't an error, but only the lowest bits of the distance count: with an `int`, `1 << 33` is the same as `1 << 1`.

### Conditional Operator

`condition ? a : b` gives `a` if the condition is true and `b` otherwise. Only the chosen side is evaluated.

```NVGT
int count = 1;
string text = count + (count == 1 ? " coin" : " coins");
```

Both sides must have the same type, or types that can be converted into each other. If both are variables, the expression can even be assigned to: `(left ? x : y) = 5;`.

To choose between an object and `null`, write an `@` before the object: `enemy@ target = in_range ? @orc : null;`.

There is no `??` operator. Write `value is null ? other : value`.

### Operator Precedence

When an expression contains several operators, those higher in this list are applied first. Operators on the same line are applied from left to right.

1. `++`, `--`, function calls, `[]` and `.` after a value
2. `!`, `not`, `~`, `-`, `+`, `++`, `--`, `@` before a value
3. `**`
4. `*`, `/`, `%`
5. `+`, `-`
6. `<<`, `>>`, `>>>`
7. `&`
8. `^`
9. `|`
10. `<`, `<=`, `>`, `>=`
11. `==`, `!=`, `is`, `!is`, `xor`, `^^`
12. `and`, `&&`
13. `or`, `||`
14. `? :`
15. `=` and the other assignments, applied from right to left

This order differs from C++ in one useful way: the bitwise operators come before the comparisons. Note also that `-2 ** 2` is 4, because the minus sign is applied first, and that `2 ** 3 ** 2` is 64. When in doubt, use parentheses.

## Control Flow

### If/Else Statements

```NVGT
int health = 75;
if (health <= 0) {
	alert("Status", "You are dead.");
} else if (health < 25) {
	alert("Status", "You are badly hurt.");
} else {
	alert("Status", "You are fine.");
}
```

The braces may be left out when there is only one statement. An `else` belongs to the closest `if` before it.

### Ternary Operator

See Conditional Operator above.

### Switch Statements

`switch` jumps to the case that matches a value. It works with integers and enums only, and the cases must be constants. For strings, use `if` and `else if`, or a dictionary.

```NVGT
int day = 6;
switch (day) {
	case 6:
	case 7:
		alert("Day", "It is the weekend.");
		break;
	case 1: {
		string mood = "Monday again.";
		alert("Day", mood);
		break;
	}
	default:
		alert("Day", "It is a working day.");
}
```

Without `break`, execution continues into the next case. That is how cases 6 and 7 share their code here. `default` runs if no case matches; without it, nothing happens then. Two cases can't have the same value. A variable can only be declared in a case if the case has its own braces.

### While Loops

A `while` loop repeats as long as its condition is true. The condition is tested before each round, so the body may not run at all.

```NVGT
void main() {
	show_window("Press escape to leave");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
	}
}
```

### Do-While Loops

Here the condition is tested after each round, so the body runs at least once. Note the semicolon at the end.

```NVGT
int roll;
do {
	roll = random(1, 6);
} while (roll != 6);
```

### For Loops

A `for` loop has three parts: what to do first, the condition for another round, and what to do after each round. Each part can be empty, and the first and last can hold several expressions separated by commas.

```NVGT
int[] numbers = {1, 2, 3, 4, 5};
int sum = 0;
for (uint i = 0; i < numbers.length(); i++) sum += numbers[i];
for (int i = 10; i > 0; i--) sum += i; // Counts down.
for (int low = 0, high = 10; low < high; low++, high--) sum++;
```

### Foreach Loops

`foreach` visits every element of a container, without an index to manage. With a second variable, you also receive the index, or the key in the case of a dictionary.

```NVGT
#pragma console

void main() {
	string[] items = {"sword", "lamp", "rope"};
	foreach (string item : items) println(item);
	foreach (string item, uint index : items) println(index + ": " + item);
	dictionary ages = {{"Ann", 31}, {"Bob", 28}};
	foreach (auto age, string name : ages) println(name + " is " + int(age));
}
```

The loop variable holds a copy of each element, so changing it doesn't change the array. Use a normal `for` loop for that. If the array contains handles, the loop variable can be a handle and gives access to the object itself: `foreach (enemy@ e : enemies) e.update();`. If the array contains the objects themselves, as in `enemy[]`, only a read-only handle is possible, which at least avoids the copy: `foreach (const enemy@ e : list)`.

Don't add or remove elements of an array or dictionary while you loop over it with `foreach`. It does no damage, but elements are skipped or visited that you didn't expect.

Strings and grids can't be looped over this way. Your own classes can, if they define the methods `opForBegin`, `opForEnd`, `opForNext` and `opForValue` (see Operator Overloading).

### Break and Continue

`break` leaves the innermost loop or switch. `continue` skips the rest of the current round of the innermost loop.

```NVGT
#pragma console

void main() {
	for (int i = 1; i <= 10; i++) {
		if (i % 2 == 0) continue; // Skip even numbers.
		if (i > 7) break; // Stop entirely.
		println(i); // 1, 3, 5, 7
	}
}
```

To leave several loops at once, put them into a function and use `return`, or use a boolean variable that the outer loop tests.

## Functions

### Basic Function Definition

A function has a return type, a name, a list of parameters and a body.

```NVGT
int add(int a, int b) {
	return a + b;
}

void main() {
	alert("Sum", add(5, 3));
}
```

Functions can't be declared inside other functions, except for the anonymous ones described below.

### Return Types

`void` means that the function returns nothing. With any other type, every path through the function must end with a `return` statement and a value, otherwise the compiler reports "Not all paths return a value".

`return` ends the function at once. In a void function it is written without a value.

A function can call itself. If it never stops doing so, you get the exception "Stack overflow" once 100,000 calls are nested, which you can catch like any other. If a function legitimately needs to go that deep, use a loop and an array instead. The limit can be changed with the option `scripting.max_call_stack_size`, for example with `#pragma config` (see Toolkit Configuration).

### Default Arguments

Parameters at the end of the list can have a default value, used when the caller leaves them out. It can be any expression and is evaluated at each call.

```NVGT
#pragma console

void hit(string target, int damage = 10, bool critical = false) {
	println(target + " loses " + (critical ? damage * 2 : damage));
}

void main() {
	hit("Orc");
	hit("Orc", 25);
	hit("Orc", critical: true); // By name, skipping damage.
}
```

As the last call shows, an argument can be given by name. Named arguments come after the ones without a name, and their own order doesn't matter. Default and named arguments work in methods and constructors as well: `enemy bat(health: 20);`.

A default value can use global variables and functions, but not the other parameters. Once a parameter has one, all of the following ones need one too.

NVGT also accepts an equal sign instead of the colon, as in `hit("Orc", critical = true)`. This means that you can't assign a value to a variable inside of a call if the variable has the name of one of the function's parameters: it is taken as a named argument, and the variable doesn't change. For the same reason `save(dictionary = {{"level", 3}})` is an error, because `dictionary` looks like the name of an argument. Write only the list, `save({{"level", 3}})`, if the parameter is a dictionary.

### Function Overloading

Several functions can share a name if their parameters differ. The compiler picks the one that fits the arguments best, and reports an error if two fit equally well. A different return type alone isn't enough.

```NVGT
#pragma console

string describe(int value) { return "a whole number"; }
string describe(double value) { return "a number with a fraction"; }
string describe(string value) { return "some text"; }

void main() {
	println(describe(5));
	println(describe(5.5));
	println(describe("5"));
}
```

### Reference Parameters (Output Parameters)

Normally a function receives a copy of each argument, and changing it has no effect on the caller. An `&` after the type changes that:

* `int &out value`: the function sends a value back. At the start it contains nothing useful, so always assign it.
* `int &inout value`, or just `int &value`: the function works directly on the caller's variable, and can both read and change it. The caller must pass a variable, not a literal.
* `const string &in value`: the function can read the value but not change it, and no copy is made if one isn't needed. This is a good choice for strings and other objects that would take time to copy.
* `string &in value`, without `const`: the function receives its own copy.

With `&out` the value is converted when it comes back, so a `double` variable can receive an `int`. With `&inout` the types must be identical.

```NVGT
#pragma console

void get_position(int &out x, int &out y) {
	x = 100;
	y = 200;
}

void double_it(int &inout number) {
	number *= 2;
}

void main() {
	int px, py;
	get_position(px, py);
	println(px + ", " + py); // 100, 200
	double_it(px);
	println(px); // 200
	get_position(void, py); // void ignores an output you don't need.
}
```

When you pass an element of an array to an `&inout` parameter, as in `double_it(scores[0])`, the function must not make that array longer or shorter. The reference points into the memory of the array, which may move, and NVGT can't detect this error.

A function can also return a reference, for example `int& best_score()`. The call can then be used on the left side of an assignment. This works for global variables and properties of objects, but not for local variables, which no longer exist when the function has returned. The element of an array can't be returned by reference from a global function either: `return scores[1];` is an error there. Return its index instead.

Arrays, dictionaries and your own classes are usually passed by handle instead, for example `int[]@ list`. See Object Handles.

### Function Handles (funcdef)

A `funcdef` gives a name to a kind of function: a return type and parameter types. A handle of that type can refer to any matching function, can be stored, passed to other functions, and called.

```NVGT
#pragma console

funcdef int operation(int, int);

int add(int a, int b) { return a + b; }
int multiply(int a, int b) { return a * b; }

int apply(operation@ op, int a, int b) {
	if (op is null) return 0;
	return op(a, b);
}

void main() {
	operation@ op = add;
	println(op(5, 3)); // 8
	@op = multiply;
	println(op(5, 3)); // 15
	println(apply(add, 1, 2)); // 3
}
```

Calling a function handle that is null throws the exception "Unbound function called". Function handles are compared with `is`, not with `==`. Each delegate, described next, is an object of its own, so two of them for the same method aren't identical.

Handles to functions can be put into arrays, as in `operation@[] list = {add, multiply};`, and into dictionaries. To look for one in an array use `find_by_ref`, because `find` compares contents and throws an exception with functions. A delegate is only found if you kept the handle that you put in.

A funcdef can also be declared inside of a class. Outside of it, the name of the class comes first: `button::callback`.

A method of an object can be used too. This is called a delegate, and it keeps the object alive:

```NVGT
#pragma console

funcdef void callback();

class door {
	bool open = false;
	void toggle() { open = !open; }
}

void main() {
	door d;
	callback@ action = callback(d.toggle);
	action();
	println(d.open); // true
}
```

The name of the funcdef is necessary here: `callback@ action = d.toggle;` is an error.

### Lambda Functions (Anonymous Functions)

A function can be written right where a function handle is expected. The parameter types can be left out.

```NVGT
#pragma console

funcdef int int_operation(int);

void main() {
	int_operation@ twice = function(x) { return x * 2; };
	println(twice(5)); // 10
	int[] numbers = {3, 1, 2};
	numbers.sort(function(a, b) { return a > b; }); // Highest first.
	println(numbers[0]); // 3
}
```

An anonymous function can use global variables and its own parameters, but not the local variables of the function that surrounds it. If it needs data, use a method of an object as shown above.

If you pass one to an overloaded function and several versions could accept it, write the types of its parameters. It can't be stored in an `auto` variable, since its type wouldn't be known.

## Classes

A class describes a kind of object: its data (properties) and the functions that work on it (methods).

### Basic Class Definition

```NVGT
#pragma console

class enemy {
	string name;
	int health = 100; // Starting value for every new enemy.
	int damage = 10;

	enemy() {} // Constructor without parameters.
	enemy(string name, int health, int damage) {
		this.name = name;
		this.health = health;
		this.damage = damage;
	}
	~enemy() { // Destructor.
		println(name + " is gone.");
	}

	void take_damage(int amount) {
		health -= amount;
		if (health < 0) health = 0;
	}
	bool is_alive() const { return health > 0; }
	void attack(enemy@ target) { target.take_damage(damage); }
}

void main() {
	enemy robot("Robot", 150, 25);
	enemy bat("Bat", 20, 5);
	robot.attack(bat);
	println(bat.is_alive()); // false
}
```

A class is declared outside of functions and needs no semicolon after its closing brace. Members can appear in any order. There are no static members: use a global variable or function, perhaps in a namespace. A property can't be `const` either, and a class can't contain another class, though it can contain a funcdef. A class can have properties of its own type only as handles.

### Constructors and Destructors

* The constructor has the name of the class and no return type. A class can have several, with different parameters.
* If you write no constructor, one without parameters exists automatically. Once you write one with parameters, the automatic one is gone. Write it yourself if you still need it, for example because arrays such as `enemy[] list(10);` create their elements with it. For arrays, a constructor whose parameters all have default values isn't enough.
* Starting values written next to the properties are applied in the order in which the properties are declared, before the constructor body runs. If the body calls `super`, they are applied directly after that call instead.
* A constructor can't call another constructor of the same class. The line `enemy("Bat", 20, 5);` in a constructor compiles, but creates a second enemy that disappears at once. Move shared code to a method.
* A constructor with one parameter also allows an automatic conversion from that type. Put `explicit` after the parameter list to prevent it.
* The destructor, `~` and the class name, runs when the object is destroyed. It is rarely needed, since members are released by themselves. If an exception leaves it, the rest of the destructor is skipped, and nobody is told. If a constructor throws an exception, the object isn't created, but its destructor still runs, so it can't rely on everything being set up. The destructor is only skipped if the exception occurred before all properties that are objects existed, for example in the starting value of one of them.

To create an object, write `enemy bat("Bat", 20, 5);` for a variable, or `enemy("Bat", 20, 5)` as part of an expression. The form `enemy bat = enemy("Bat", 20, 5);` first creates a default object, so it needs the constructor without parameters.

### Object Copies

`a = b` copies the properties of object b into object a, one by one. Both remain separate objects. Write a method `opAssign` if a class needs something else.

A new object can also be made as a copy: in `enemy a = b;` and `enemy a(b);`, when an object is passed to a parameter without `@` or `&`, and when a function returns an object. This is the task of the copy constructor, `enemy(const enemy &in other)`. It doesn't use `opAssign`, so a class that needs special treatment usually needs both.

As long as a class has no constructor at all, the compiler creates the copy constructor. As soon as you write any constructor, you must write the copy constructor yourself if you want such copies. Otherwise the compiler creates an object with the constructor without parameters and assigns the original to it, and if there is no such constructor either, it reports that there is "No default constructor". The other form, `enemy a(b);`, is an error in that case.

If b belongs to a derived class, `enemy a = b;` copies only what an enemy has. The result is an ordinary enemy and no longer behaves like the derived class. The same happens when you put a derived object into an array of the type `enemy[]`. Use handles, `enemy@ a = b;` and `enemy@[]`, to keep the object what it is.

```NVGT
#pragma console

class weapon {
	string name;
	int uses = 0;
	weapon(string name) { this.name = name; }
	weapon(const weapon &in other) { name = other.name; } // The copy is unused.
}

void main() {
	weapon a("Sword");
	a.uses = 5;
	weapon b = a;
	println(b.name + " " + b.uses); // Sword 0
}
```

Assignment is always available unless you forbid it, see Deleted Methods. The options `scripting.always_impl_default_construct` and `scripting.always_impl_default_copy_construct` change when the compiler creates constructors.

### The `this` Keyword

Inside a method, `this` is the object that the method was called on. It is only necessary when a parameter or local variable has the same name as a property, or to pass the object itself on: `world.add(this);`.

### Const Methods

A method with `const` after its parameters promises not to change the object. Only such methods can be called on an object that is const, for example a parameter declared as `const enemy &in e`.

### Private and Protected

A `private` member can only be used inside the class itself. A `protected` one can also be used in classes derived from it. Everything else is public. The word is written before each member.

```NVGT
class account {
	private int balance = 0;
	protected string owner;
	int get_balance() const { return balance; }
	void deposit(int amount) {
		if (amount > 0) balance += amount;
	}
}
```

### Virtual Properties (Getters and Setters)

Methods named `get_` and `set_` plus a name, marked with the word `property`, are used like a variable of that name. This lets you check or calculate values.

```NVGT
#pragma console

class character {
	private int hp = 100;
	int get_health() const property { return hp; }
	void set_health(int value) property {
		hp = value;
		if (hp > 100) hp = 100;
		if (hp < 0) hp = 0;
	}
}

void main() {
	character c;
	c.health -= 150; // Calls get_health, then set_health.
	println(c.health); // 0
}
```

The same can be written as a block:

```NVGT
class character {
	private int hp = 100;
	int health {
		get const { return hp; }
		set { hp = value; } // value is the assigned value.
	}
}
```

If there is no set function, the property is read-only. With an extra first parameter, as in `int get_slot(uint index) property`, it is used with brackets: `c.slot[2]`. Such an indexed property can be read and assigned, but `c.slot[2] += 1` and `c.slot[2]++` don't compile: write `c.slot[2] = c.slot[2] + 1`. Global functions can be property accessors as well, and the block form also works outside of classes. This is how NVGT's own properties, such as `sound.volume`, work.

### Inheritance

A class can be derived from another one. It then has all members of the base class, and can add its own or replace (override) methods.

```NVGT
#pragma console

class animal {
	string name;
	animal(string name) { this.name = name; }
	void talk() { println(name + " says nothing."); }
}

class dog : animal {
	dog(string name) {
		super(name); // Calls the constructor of animal.
	}
	void talk() override {
		animal::talk(); // Calls the version of the base class.
		println(name + " barks!");
	}
}

void main() {
	animal@[] pets = {animal("Nemo"), dog("Fido")};
	for (uint i = 0; i < pets.length(); i++) pets[i].talk();
}
```

* A class can have only one base class, but any number of interfaces.
* Methods are always virtual: the call `pets[i].talk()` runs the version of the class that the object really has.
* If a constructor doesn't call `super`, the base constructor without parameters is called. If there is none, that is a compile error.
* The word `override` is optional but useful: the compiler reports an error if there is no such method in the base class, for example because of a typing mistake.
* The base object is constructed first and destroyed last.

A handle to the base class can hold any derived object. To get back to the derived class use `cast<dog>(handle)`, which gives null if the object isn't a dog:

```NVGT
class animal {}
class dog : animal {
	void fetch() {}
}

void play_with(animal@ a) {
	dog@ d = cast<dog>(a);
	if (d !is null) d.fetch();
}
```

### Abstract Classes and Methods

No object can be created from an `abstract` class; it only serves as a base. AngelScript has no abstract methods, and the declaration of a method without a body is an error. Either write an empty method in the abstract class, or use an interface, which forces the derived class to supply the method.

```NVGT
#pragma console

interface has_area {
	float area();
}

abstract class shape : has_area {
	float area() { return 0; }
	void describe() { println("Area: " + area()); }
}

class square : shape {
	float side;
	square(float side) { this.side = side; }
	float area() override { return side * side; }
}

void main() {
	square s(3);
	s.describe(); // Area: 9
}
```

### Final Classes and Methods

`final` before `class` prevents others from deriving from it. `final` after the parameters of a method prevents overriding.

```NVGT
final class settings {}

class base {
	void important() final {}
}
```

### Deleted Methods

`delete` in place of a body removes a function that the compiler would otherwise create. This only works for the constructor without parameters, the copy constructor and `opAssign`. Use it to forbid copies of a class:

```NVGT
class connection {
	connection() {}
	connection(const connection &in other) delete;
	connection& opAssign(const connection &in other) delete;
}
```

### Operator Overloading

Operators work on your own classes if you write methods with certain names.

```NVGT
#pragma console

class point {
	float x, y;
	point(float x = 0, float y = 0) {
		this.x = x;
		this.y = y;
	}
	point opAdd(const point &in other) const { return point(x + other.x, y + other.y); }
	point opMul(float factor) const { return point(x * factor, y * factor); }
	point opNeg() const { return point(-x, -y); }
	point& opAddAssign(const point &in other) {
		x += other.x;
		y += other.y;
		return this;
	}
	bool opEquals(const point &in other) const { return x == other.x and y == other.y; }
	string opImplConv() const { return "(" + x + ", " + y + ")"; }
}

void main() {
	point a(3, 4), b(1, 2);
	a += b;
	string text = a * 2;
	println(text); // (8, 12)
	println(a == b); // false
}
```

These names are available:

* Before a value: `opNeg` for `-`, `opCom` for `~`, `opPreInc` and `opPreDec` for `++` and `--`.
* After a value: `opPostInc` and `opPostDec`.
* Between two values: `opAdd`, `opSub`, `opMul`, `opDiv`, `opMod`, `opPow`, `opAnd`, `opOr`, `opXor`, `opShl`, `opShr`, `opUShr`. With `_r` at the end, as in `opMul_r`, the object is on the right side, for example in `2 * p`.
* Assignment: `opAssign`, and for the short forms `opAddAssign`, `opSubAssign`, `opMulAssign`, `opDivAssign`, `opModAssign`, `opPowAssign`, `opAndAssign`, `opOrAssign`, `opXorAssign`, `opShlAssign`, `opShrAssign`, `opUShrAssign`. They normally return `this` by reference.
* Comparison: `opEquals` returns a bool and serves `==` and `!=`. `opCmp` returns a negative number, 0 or a positive number if the object is less than, equal to or greater than the other, and serves `<`, `<=`, `>` and `>=`. Arrays use `opEquals` (or `opCmp`) for `find`, and `opCmp` for `sort_ascending` and `sort_descending`.
* Brackets: `opIndex`, with any number of parameters: `opIndex(int x, int y)` is used as `o[2, 3]`. A class can have several of them with different parameter types. Return a reference, such as `int& opIndex(int i)`, to allow assignments. Or use the pair `get_opIndex` and `set_opIndex`, marked `property`, which allows only one index. With that pair, short forms such as `o[1] += 2` don't work.
* Parentheses: `opCall` lets an object be called like a function. It can be overloaded too.
* Conversion to a value: `opConv` for `int(object)`, `opImplConv` when it should also happen by itself. A class can have several, which differ in the return type.
* Conversion to another handle: `opCast` for `cast<type>(object)`, `opImplCast` when it should also happen by itself.
* `foreach`: `opForBegin` returns the first position, `opForEnd` tells whether a position is past the end, `opForNext` returns the following position and `opForValue` the value at a position. For several loop variables use `opForValue0`, `opForValue1` and so on.

```NVGT
#pragma console

class countdown {
	int start;
	countdown(int start) { this.start = start; }
	int opForBegin() const { return start; }
	bool opForEnd(int position) const { return position <= 0; }
	int opForNext(int position) const { return position - 1; }
	int opForValue(int position) const { return position; }
}

void main() {
	countdown c(3);
	foreach (int number : c) println(number); // 3, 2, 1
}
```

## Object Handles

A handle refers to an object without being the object itself. It is written with `@` after the type. Several handles can refer to the same object, and the object lives for as long as something refers to it. A handle that refers to nothing is `null`.

```NVGT
#pragma console

class player {
	int health = 100;
}

void hurt(player@ p) {
	p.health -= 10; // Changes the caller's object.
}

void main() {
	player hero;
	player@ target; // null for now
	@target = hero; // Now it refers to hero.
	hurt(target);
	println(hero.health); // 90
	println(target is hero); // true
	@target = null; // hero is not affected.
	if (target is null) println("No target.");
}
```

* `@h = object;` changes what the handle refers to. `h = object;`, without the `@`, copies the object's contents into the one that the handle refers to.
* `a is b` and `a !is b` compare identity: whether both refer to the same object. `a == b` compares contents, and calls `opEquals`.
* To test for null, write `h is null` or `h !is null`. `@h == null` and `h == null` work as well.
* Using a member of a null handle throws the exception "Null pointer access".
* `const player@ p` can only be used to read the object.
* Returning a local object by handle is safe, since the handle keeps it alive.
* A handle isn't a condition. `if (target)` is an error, unless the class has an `opConv` to bool. In that case this method is called, and a null handle throws an exception. So always write `if (target !is null)`.

Your own classes, arrays, dictionaries, and most of NVGT's objects, such as `sound` and `timer`, support handles. Primitive types, enums, strings and some small types such as `vector`, `timespan` and `weakref` don't. The page Memory Management Information explains the lifetime of objects, weak references and the garbage collector.

## Template Types and Generic Containers

Some of NVGT's types work with another type, which you write between angle brackets. They are called template types:

* `array<T>`, normally written `T[]`: a list of values.
* `grid<T>`: a two-dimensional field, used as `g[x, y]`.
* `weakref<T>` and `const_weakref<T>`: refer to an object without keeping it alive.
* `async<T>`: runs a function in another thread and holds its result.
* `memory_buffer<T>`: gives access to raw memory, mostly for audio and plugins.

A variable normally holds only one type. When you don't know the type in advance, there are these:

* `any` holds one value of any type. `store` puts it in, and `retrieve` takes it out into a variable. `retrieve` returns false if the type doesn't fit.
* `ref` is a handle to an object of any class. `cast<type>(r)` gives the object back, or null if it is something else.
* `var` holds a number, a string or a boolean, and can be used in calculations.
* `dictionary` keeps values of any type under names.

```NVGT
#pragma console

class lamp {
	int oil = 5;
}

void main() {
	grid<int> field(3, 2); // 3 wide, 2 high, all 0.
	field[2, 1] = 7;
	println(field.width() + " by " + field.height()); // 3 by 2

	any box("rope");
	string text;
	int64 number;
	println(box.retrieve(number)); // false
	if (box.retrieve(text)) println(text); // rope

	lamp l;
	ref@ thing = l;
	lamp@ back = cast<lamp>(thing);
	if (back !is null) println(back.oil); // 5

	weakref<lamp> w;
	{
		lamp temporary;
		@w = temporary;
		println(w.get() !is null); // true
	}
	println(w.get() is null); // true, the lamp is gone.
}
```

You can't write template types yourself.

## Interfaces

An interface is a list of methods. A class that names the interface must supply them all, and can then be used wherever a handle to the interface is expected, no matter what its base class is.

```NVGT
#pragma console

interface damageable {
	void take_damage(int amount);
	bool is_destroyed() const;
}

class crate : damageable {
	private int strength = 5;
	void take_damage(int amount) { strength -= amount; }
	bool is_destroyed() const { return strength <= 0; }
}

void smash(damageable@ target) {
	while (!target.is_destroyed()) target.take_damage(2);
}

void main() {
	crate c;
	smash(c);
	println(c.is_destroyed()); // true
}
```

An interface can be derived from other interfaces, and a class can name several interfaces. `cast<other>(handle)` turns a handle to one interface into a handle to another one, or to the class, if the object supports it. No object can be created from an interface.

It can also ask for virtual properties, but only in this form: `int health { get const; set; }`. The class can supply them in either form.

## Mixin Classes

A mixin is a piece of a class that is copied into every class that names it. It is useful for code shared by classes that have different base classes. No object can be created from a mixin, and it isn't a type, so there are no handles to it.

```NVGT
#pragma console

int next_id = 1;

mixin class identifiable {
	int id = 0;
	void assign_id() { id = next_id++; }
}

class monster : identifiable {
	monster() { assign_id(); }
}

class item : identifiable {
	item() { assign_id(); }
}

void main() {
	monster m;
	item i;
	println(m.id + " and " + i.id); // 1 and 2
}
```

A mixin may use members that only the including class has, and may list interfaces. If the class has a method with the same signature, or a property of the same name, the class's own is used. An inherited method is replaced by that of the mixin, while a property that already exists in the base class isn't added again.

A mixin can't have constructors or a destructor, and its virtual properties must be written as `get_` and `set_` methods. The compiler checks its code only when a class uses it.

## Namespaces

A namespace groups names, so that the same name can be used in two places without a conflict.

```NVGT
#pragma console

namespace audio {
	int volume = 80;
	void reset() { volume = 100; }
	namespace music {
		int volume = 50;
	}
}

void main() {
	audio::reset();
	println(audio::volume); // 100
	println(audio::music::volume); // 50
	using namespace audio;
	reset(); // No prefix needed after "using namespace".
}
```

The same namespace can be opened again in another place or file, and `namespace audio::music { }` opens a nested one directly. Code in a namespace finds the names of the surrounding ones without a prefix. Two colons without a name, as in `::volume`, mean the global scope.

`using namespace` is valid until the end of the block that contains it. It can also stand outside of functions. If functions with the same parameters are then visible from two places, calling one without a prefix is an error. For variables there is no error: one of them is used. So give the prefix wherever a name exists twice.

## Type Aliases (typedef)

`typedef` gives another name to a primitive type. It doesn't work for classes, arrays or other typedefs. The new name is the same type, not a new one: functions can't be overloaded with it, for example.

```NVGT
typedef int64 entity_id;
entity_id player = 12345;
```

## Exception Handling

An exception is an error that happens while the script runs, such as a division by zero or a null handle. If nothing catches it, NVGT shows the message, the place where it happened and the chain of function calls, and the program ends.

A `try` block catches exceptions, also from the functions that it calls. When one occurs, the rest of the block is skipped and the `catch` block runs. The catch has no parameter; `get_exception_info()` returns the message. There is no `finally`. Variables declared in the `try` block don't exist in the `catch` block.

```NVGT
#pragma console

int divide(int a, int b) {
	if (b == 0) throw("Nobody can divide by zero");
	return a / b;
}

void main() {
	try {
		println(divide(10, 0));
	} catch {
		println("Error: " + get_exception_info());
		println("In " + get_exception_function() + ", line " + get_exception_line());
	}
	println("The program goes on.");
}
```

`throw` is a function in NVGT, called with the message in parentheses. To pass an exception on, throw again from the catch block: `throw(get_exception_info());`. The place of the error is then that of the second throw, so store `get_exception_line()` and the like before if you need them. These functions always describe the last exception that occurred, also if it was caught inside of a function that your catch block called. `get_exception_file()` gives the script file, and `last_exception_call_stack` is the list of function calls as text. `assert(condition)` throws if the condition is false, and is a good way to state what must be true at a certain point.

Exceptions are for errors. Where failure is a normal event, for example when a file doesn't exist, test the value that the function returns.

Exceptions work in constructors, property accessors, operators and the `opFor` methods as in any other function. An exception can't leave these places, however:

* a destructor
* `opCmp` and `opEquals` when an array method such as `sort_ascending` or `find` calls them, and the function given to `sort`. The two elements then count as not less, or not equal.

## Preprocessor Directives

Lines beginning with `#` are handled before compilation.

### #include

Inserts another script file. NVGT first looks in the folder of the file that contains the directive, then in the folders added with `#pragma include` or the configuration, and finally in its own include folder.

```
#include "speech.nvgt"
#include "my_utilities.nvgt"
#include "levels/*.nvgt"
```

As the last line shows, wildcards are allowed. Each file is included only once, no matter how often it is named, so included files need no protection against that. Two files can even include each other.

It doesn't matter where in the script the directive stands, but it must be outside of functions and classes. The same is true for `#pragma`.

### #pragma Directives

These give instructions to NVGT. Put values that contain spaces between quotes. Other values work without them, but quotes never do any harm.

* `#pragma console`: the program uses the console, so that `print` and `println` have somewhere to write.
* `#pragma include "folder"`: also search this folder for includes.
* `#pragma plugin name`: load a plugin, such as `curl` or `sqlite3`.
* `#pragma embed "sounds.dat"`: put this pack file into the compiled program.
* `#pragma asset "sounds"`: ship this file or directory with the compiled game. Wildcards are not supported. To store them under another path, add it after a semicolon: `"sounds;audio"`. A dollar sign at the beginning, as in `"$sounds"`, stores the files without compression in the packages that would otherwise compress them, such as an Android APK.
* `#pragma document "readme.txt"`: like asset, but for files meant for the player to read.
* `#pragma stub name`: use another stub for compilation.
* `#pragma compiled_basename "MyGame"`: the name of the compiled program, without an extension.
* `#pragma bytecode_compression 9`: how strongly to compress the compiled script, from 0 to 9.
* `#pragma config "key=value"`: set an option of the toolkit configuration for this script.
* `#pragma no_auto_chdir`: don't switch to the folder of the script when it starts.
* `#pragma namespace sound name`: put NVGT's sound system into this namespace.

The options themselves are described on the page Toolkit Configuration.

### Conditional Compilation

Parts of a script can be left out of the compilation:

* `#define WORD`: define a word. It has no value; it is either defined or not.
* `#if WORD`: compile what follows only if the word is defined.
* `#if_not WORD`: only if it isn't defined.
* `#endif`: ends the part. Parts can be nested.

There is no `#else`, `#ifdef` or `#undef`, and no calculation in the condition.

These directives work anywhere, also inside of functions. The text that is left out doesn't have to be valid code. If an `#endif` is missing, everything up to the end of the file is left out without a message.

A file is read completely before the files that it includes. Words that it defines are therefore known in all included files, wherever the `#define` stands. The other way round, a word defined in an included file isn't known in the file that includes it, only in files that are read later.

```NVGT
#define DEBUG

void log(string message) {
	#if DEBUG
	alert("Debug", message);
	#endif
}

void main() {
	#if windows
	log("This is Windows.");
	#endif
	#if_not windows
	log("This is another system.");
	#endif
}
```

NVGT defines these words itself:

* The platform: `windows`, `linux`, `mac`, `android` or `ios`. When compiling, this is the platform that you compile for.
* `desktop` or `mobile`.
* `arm64` on processors of that kind, and the combination with the platform, such as `mac_arm64`.
* `plugin_` and a name, after a `#pragma plugin` with that name.
* `include`, while an included file is being read. A library can thus contain a small test program that is only compiled when the library itself is run:

```NVGT
int triple(int n) { return n * 3; }

#if_not include
void main() {
	alert("Test", triple(5));
}
#endif
```

A first line that begins with `#!` is ignored, so scripts can be made executable on Linux and macOS.

Scripts that a program loads as modules (see the next section) don't go through the preprocessor. In them, every line that begins with `#`, and metadata, is an error.

### Information about the Script

These variables tell a running script about itself:

* `SCRIPT_COMPILED`: whether this is a compiled program.
* `SCRIPT_CURRENT_FUNCTION`, `SCRIPT_CURRENT_FILE`, `SCRIPT_CURRENT_LINE`: the place where the variable is used, for example for log messages.
* `SCRIPT_MAIN_PATH`: the folder of the script or compiled program that was started.
* `SCRIPT_EXECUTABLE`: the program that runs the script, which is NVGT or your compiled game.
* `SCRIPT_BUILD_TIME`: when the script was compiled.
* `ARGS`: the command line arguments.

## Shared Code

A program can load further scripts while it runs, each as a separate module (see the Subscripting Tutorial). These keywords connect modules:

* `shared` before a class, interface, enum, funcdef or function: modules that contain the same declaration use one common version, so objects can be passed between them. Shared code can only use other shared code and NVGT's own functions, not global variables, except for constants with a simple value. If the declarations of a shared class differ, the second module doesn't compile. The bodies of functions aren't compared: the first one that was loaded is used.
* `external shared class name;`: use the shared class of another module without repeating its code.
* `import void name() from "module";`: declare a function of another module. The import must be bound before the first call, otherwise calling it throws "Unbound function called".

Global variables of a module receive their starting values in an order that respects what they need from each other, so `int a = b + 1; int b = 5;` works. Two variables that need each other are an error.

```NVGT
shared interface game_plugin {
	void initialize();
	void shutdown();
}

shared int clamp_score(int value) {
	return value < 0 ? 0 : value;
}
```

Text in brackets before a declaration, for example `[editable]`, is metadata. In normal scripts NVGT accepts and ignores it. It can stand before functions, global variables, classes, interfaces, enums, and members of classes and interfaces, but not before the values of an enum.

## What the Language Doesn't Have

If you know other languages, you may look for one of these:

* Templates of your own. Only NVGT's classes, such as `array`, `grid` and `async`, take a type in angle brackets. A mixin, an interface or `any` often helps.
* Functions with a variable number of arguments. Pass an array: `f({1, 2, 3})`. Only functions of NVGT itself, such as `println`, can have `...` in their parameter list.
* Anonymous functions that capture local variables. Use a method of an object.
* Multiple inheritance. Use interfaces and mixins.
* Static members, nested classes and functions inside of functions. Use namespaces.
* `goto`, `finally`, `??`, string cases in `switch`, and `#else`.

Functions that run alternately, called coroutines, are described in the Concurrency Tutorial.

## Best Practices

### Variable Naming

* Use names that say what a thing is: `player_health`, not `ph`.
* NVGT's own functions, methods and classes use small letters and underscores. Following this makes your code look consistent, but it isn't required.
* Capitals are customary for constants: `MAX_ENEMIES`.

### Code Organization

* Keep functions short, with one task each.
* Put data and the functions that work on it into a class.
* Split large projects into several files and connect them with `#include`.
* Write comments that explain why something is done, rather than what the line does.

### Performance Tips

* Don't optimize before you know what is slow. The Performance Optimization Guide shows how to find out.
* Pass strings and other large values as `const string &in`, and objects as handles, to avoid copies.
* If you know how large an array will become, call `reserve` before filling it.
* To build a long text, collect the pieces in an array and call `join` at the end.

## Differences from BGT

* Property accessors need the word `property`: `int get_health() const property`.
* `short`, `ushort`, `long` and `ulong` don't exist. Write `int16`, `uint16`, `int` and `uint`. In BGT `long` had 32 bits, so `int64` isn't necessary. The include bgt_compat.nvgt defines the old names.
* `foreach`, `auto`, `**`, `try` and `catch`, namespaces, mixins, anonymous functions, named arguments, `using namespace`, and negative array indexes are new.
* `#if`, `#if_not`, `#define` and `#endif` are new, and so are most pragmas.
* BGT stopped a script after 10,000 nested function calls. NVGT allows more, see the option `scripting.max_call_stack_size`.
* Array types are written `int[]` as before, and array methods still have names such as `insert_last` and `remove_at`.
* The functions and classes of BGT that NVGT has renamed or replaced are covered on the page about upgrading from BGT, in the Getting Started section.

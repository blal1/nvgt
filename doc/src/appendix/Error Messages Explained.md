# Error Messages Explained

This page lists the errors that you are most likely to meet, with the exact words that NVGT uses, what they mean and how to correct them. Search it for a part of your message, without the names that come from your own script. To learn how to look for a mistake that produces no message at all, read Debugging and Testing Your Game.

There are two kinds of errors:

* A compilation error is found before your script starts. Nothing has been executed yet, and nothing will be until you correct it.
* An exception happens while the script runs, when it asks for something impossible, such as the tenth element of a list of three. Unless the script catches it, the program ends.

Throughout this page, code that is described as wrong is there to show the mistake. Don't copy it.

## Reading a compilation error

This script is wrong, because a semicolon is missing at the end of its second line:

```
void start_game() {
	int lives = 3
	lives--;
}
```

NVGT answers with something like this, with the full path of your file:

```
Compilation error: file: C:/games/test.nvgt
line: 1 (1)
INFO: Compiling void start_game()

file: C:/games/test.nvgt
line: 3 (2)
ERROR: Expected ',' or ';'

file: C:/games/test.nvgt
line: 1 (1)
INFO: Compiling void start_game()

file: C:/games/test.nvgt
line: 3 (2)
ERROR: Instead found identifier 'lives'
```

Each paragraph has the file, the line, the column in parentheses, and the message. A few habits make them easy to read:

* The paragraphs that begin with INFO are not errors. They only say which function the next message is about.
* Correct the first error, then compile again. Later errors are often only consequences of the first one.
* The line is where the compiler noticed the problem, not always where you made it. Here the semicolon is missing from line 2, but the compiler could only know that when it met the word `lives` on line 3. If you see nothing wrong on a line, look at the end of the line before it.
* "Expected" and "Instead found" belong together. The first says what could have been there, the second what was there.
* The file may not be the one you are working on. If it is one of the includes that come with NVGT, the mistake is probably still yours, for instance a name that you have used and that the include uses too.

Run from a terminal with nvgt.exe, errors are printed there. With nvgtw.exe, or when you open a script from the Windows file explorer, they appear in a window, whose text you can read and copy.

## Punctuation and structure

### Expected ',' or ';'

A semicolon is missing at the end of the previous statement, as in the example above.

The same message appears in a `for` loop whose parts are separated by commas. This is wrong:

```
for (int i = 0, i < 5, i++) println(i);
```

The three parts of a `for` loop are separated by semicolons:

```nvgt
for (int i = 0; i < 5; i++) println(i);
```

### Expected ')' and Expected ')' or ','

A parenthesis is missing, or two parts of a text were not joined with a plus sign. Both of these lines are wrong:

```
if (key_down(KEY_A) {
println("Your score is " score);
```

In the first one, the compiler reports `Instead found '{'`: one parenthesis closes `key_down`, and another one is needed to close the `if`. In the second one, it finds an identifier where a plus sign should be.

```nvgt
int score = 10;
if (key_down(KEY_A)) {
	println("Your score is " + score);
}
```

### Unexpected end of file

A brace that was opened has never been closed. The line number is the end of the file, which doesn't help much. The missing brace is in the last function that the compiler reached, or in one before it. If every block is indented by one more tab than the block around it, look for the place where the indentation doesn't return to where it was.

### Unexpected token '}'

The opposite: there is one closing brace too many. The function was already finished before this line.

### Non-terminated string literal

A text has no closing quote. This is wrong:

```
println("Hello);
```

If the quote is there, look for a quote inside the text. It must be written with a backslash before it, as in `"He said \"hello\""`.

### Expected expression value

The compiler needed a value and found something else, which it names in the next message. Common causes:

* `Instead found '<unrecognized token>'`: the quotes were probably copied from a web page or a word processor, which replace straight quotes with curved ones. A screen reader may read both in the same way. Delete the quotes and type them again in your code editor.
* `Instead found reserved keyword 'else'`: there is a semicolon directly after the condition of the `if`, which ends the `if` too early.
* `Instead found ')'`: something is missing after an operator, as in `if (a == 1 and)`.

This is wrong, because of the semicolon after the condition:

```
if (lives == 0);
	println("Game over");
else println("Keep going");
```

```nvgt
int lives = 0;
if (lives == 0)
	println("Game over");
else println("Keep going");
```

Without the `else`, the compiler finds the semicolon itself and says `If with empty statement`.

### Expected ';' and Instead found reserved keyword

Reserved words can't be used as names. `string out = "a";` is wrong because `out` belongs to the language, and so do words such as `in`, `is`, `class`, `case` and `default`. Choose another name.

`Expected ';'` followed by `Instead found '{'` usually means that you wrote `elseif` or `elif`. In AngelScript these are two words, `else if`. Followed by an identifier, it can mean that you tried to write a function inside another function. Functions can only be declared outside of other functions, or in classes.

### Expected identifier

A statement was written outside of any function. Only declarations can be there. This is wrong:

```
int lives = 5;
lives = 6;
```

Move the second line into a function:

```nvgt
int lives = 5;
void main() {
	lives = 6;
	println(lives);
}
```

The same message, with `Instead found '('`, appears when a function has no return type, such as `main() {` instead of `void main() {`.

### Variables cannot be declared in switch cases, except inside statement blocks

Put braces around the content of the case:

```nvgt
int choice = 1;
switch (choice) {
	case 1: {
		int bonus = 5;
		println(bonus);
		break;
	}
	case 2:
		println("Nothing");
		break;
}
```

### Case expressions must be literal constants

A `case` can only be followed by a number, a constant or a value of an enum. To compare with a variable or a string, use `if` and `else if`.

## Names

### No matching symbol

The compiler doesn't know this name. In order of probability:

1. It is misspelled. `scroe` is not `score`.
2. Its case is different. `Score` and `score` are two different names.
3. It was declared in another function, or in a block that has ended. A variable exists only inside the braces where it was declared.
4. It belongs to an include that your script doesn't include. For example, `speak` needs `#include "speech.nvgt"`.
5. It is a function of BGT with another name in NVGT. Upgrading From BGT lists them.
6. For a method, the object has no method with this name.

This is wrong, because `bonus` disappears at the closing brace:

```
if (score > 100) {
	int bonus = 50;
}
score += bonus;
```

```nvgt
int score = 150, bonus = 0;
if (score > 100) {
	bonus = 50;
}
score += bonus;
```

### Identifier is not a data type

The same problem with a name that is used as a type: `plyer p;` instead of `player p;`. For a class that comes from an include, the message is longer, such as `Identifier 'sound_pool' is not a data type in global namespace`, and it means that the include is missing. Here, `#include "sound_pool.nvgt"` corrects it. For a class of a plugin, the `#pragma plugin` line is missing.

### Is not a member of

`'helth' is not a member of 'player'` means that the class has no property with this name. Check the spelling, then the reference page or the declaration of the class.

If the class has a method called `get_health`, you can only use it as `player.health` if the method is marked with the word `property`:

```nvgt
class player {
	private int hp = 5;
	int get_health() property { return hp; }
	void set_health(int value) property { hp = value; }
}
void main() {
	player p;
	p.health = 3;
	println(p.health);
}
```

Without the `set_health` method, the assignment fails with `The property has no set accessor`.

### Illegal access to private property

A property or method marked `private` can only be used by the methods of its own class. Call a public method of the class, or add one that does what you need.

### Is already declared, and Name conflict

`'x' is already declared` means that there are two variables with the same name in one block. If you wanted to change the first one, remove the type from the second line: `x = 2;` and not `int x = 2;`.

`Name conflict. 'a' is a global property.` is the same mistake outside of functions. Two files that you include may both declare the name.

`A function with the same name and parameters already exists` means that a function was written twice. Two functions may share a name, but only if their parameters differ.

### Expression doesn't form a function call

You put parentheses after something that is not a function. Often a local variable has the same name as a function and hides it. This is wrong:

```
void score() { println("Your score"); }
void announce() {
	int score = 10;
	score();
}
```

Give one of the two another name. The message also appears when you write `file.eof()` instead of `file.eof`, since `eof` is a property.

### Invalid operation on method

The opposite mistake: parentheses are missing after a method. `list.length > 0` is wrong, `list.length() > 0` is right.

## Values and types

### Can't implicitly convert from 'string' to 'int'

A string that contains digits is still a string. Convert it with `parse_int`, or with `parse_float` for a number with decimals:

```nvgt
string text = "12";
int number = parse_int(text);
```

`parse_int` returns 0 if the string doesn't begin with a number, and doesn't complain. If the text was typed by a player, check it first.

`Can't implicitly convert from 'dictionaryValue' to 'int'` appears when you read from a dictionary. State the type that you want:

```nvgt
dictionary d = {{"lives", 3}};
int lives = int(d["lives"]);
```

### Expression must be of boolean type

A condition must be true or false. Unlike in some languages, a number is not a condition, and `=` is not a comparison. Both of these lines are wrong:

```
if (lives) println("Alive");
if (lives = 0) println("Game over");
```

```nvgt
int lives = 3;
if (lives > 0) println("Alive");
if (lives == 0) println("Game over");
```

### No matching signatures

`No matching signatures to 'add_points(const string, const int)'` means that a function with this name exists, but not with these arguments. The types in the message are those that you gave. Compare them, one after the other, with the reference page or the declaration. Usually there are too few or too many, or they are in the wrong order. This is wrong:

```
void add_points(int amount, string reason) {}
void win() {
	add_points("bonus", 5);
}
```

```nvgt
void add_points(int amount, string reason) {}
void win() {
	add_points(5, "bonus");
}
```

If the message ends with `const`, as in `No matching signatures to 'player::hurt() const'`, you called a method that may change the object on an object that must not change, often a parameter declared as `const player&in`. If the method changes nothing, add the word `const` after its parentheses where you declare it. If it does change the object, pass a handle, `player@`, instead.

### Multiple matching signatures

Several functions with this name fit equally well, and the compiler refuses to guess. Convert an argument to say which one you mean, for example `float(1)` rather than `1`.

### Not all paths return a value

A function that promises a result must return one whatever happens. This is wrong, because nothing is returned if the score is 100 or less:

```
string rank(int score) {
	if (score > 100) return "expert";
}
```

```nvgt
string rank(int score) {
	if (score > 100) return "expert";
	return "beginner";
}
```

### Can't return value when return type is 'void', and Data type can't be 'void'

`void` means that a function returns nothing. In the first case, change `void` to the type of the value that you return. In the second case, you tried to store the result of a function that has none.

### Expression is not an l-value, and Reference is read-only

You tried to change something that can't be changed: a constant, the result of a calculation, or a property of the object in a method marked `const`.

### No matching operator that takes the types

The operator has no meaning for these objects. If you compare two objects of your own class with `==`, NVGT doesn't know what makes them equal. To ask whether they are the same object, use `is`. To compare their contents, write an `opEquals` method.

### No default constructor for object of type

The only constructor of the class needs arguments, and `enemy e;` gives none. This is wrong:

```
class enemy {
	string name;
	enemy(string name) { this.name = name; }
}
enemy e;
```

Either give the arguments or add a constructor without any:

```nvgt
class enemy {
	string name = "unknown";
	enemy() {}
	enemy(string name) { this.name = name; }
}
enemy e;
enemy boss("dragon");
```

Arrays of such a class, such as `enemy[] enemies`, need the constructor without arguments as well, and report `The subtype 'enemy' has no default factory`. An array of handles, `enemy@[]`, doesn't.

`Base class doesn't have default constructor. Make explicit call to base constructor` is the same problem in a class that inherits from another. Call `super(...)` with the arguments in the constructor of the derived class.

### No appropriate opAssign method found

`No appropriate opAssign method found in 'sound' for value assignment` means that this kind of object can't be copied. You probably don't want a second sound, but a second variable that refers to the same one. That is a handle:

```nvgt
sound footstep;
sound@ current;
void main() {
	@current = footstep;
}
```

### Object handle is not supported for this type

`string@ s` is wrong. Strings, numbers and a few other types are plain values, which can't have handles. Use `string s`. If a function should give a string back to its caller, return it, or declare the parameter as `string&out`.

### Can't implicitly convert from '<function>@const'

A function that you pass as a callback doesn't have the parameters or the return type that are expected. Look up the `funcdef` in the documentation of the class that you are using, and copy its parameters exactly.

### Missing implementation of

A class says that it implements an interface but lacks one of its methods. The message names it. The parameters and the return type must also be the same.

### Method marked as override but does not replace any base class or interface method

The method of the base class has another name or other parameters. This message is useful: without the word `override`, you would have two unrelated methods, and yours would never be called.

### Divide by zero

The compiler noticed a division by a constant that is zero. The same words are also used by an exception, described below.

## Files, plugins and the start of the script

### Failed to include

`Failed to include 'speach.nvgt'` means that no file with this name was found. Check the spelling. NVGT looks for includes beside your script and in its own include directories. On Linux and macOS, the case of the letters may matter as well.

### Invalid #pragma directive

The word after `#pragma` is not known. Toolkit Configuration lists those that exist.

### Failed to load plugin

The rest of the message comes from your operating system, in its own language. The plugin is not in the lib directory, or one of the libraries that it needs is missing. See the page of the plugin.

### No entry point found

The script has no `void main()`, `int main()` or `app_iterate()`. Perhaps the name is `Main` with a capital letter, or you tried to run a file that is only meant to be included.

### Failed to initialize global variable

An exception happened while a global variable was being created, before `main`. The paragraph after it says which exception. This is wrong:

```
int[] levels(3);
int first = levels[7];
```

Another cause is a global variable whose initial value depends on another one that doesn't exist yet. Keep global variables simple, and fill them at the beginning of `main`.

## Warnings

NVGT doesn't show warnings unless you ask for them, with `nvgt -w 1 mygame.nvgt`. They are worth reading now and then, because some of them are real mistakes:

* `'x' is not initialized.`: the variable is used before it has received a value.
* `Unreachable code`: nothing can lead to this line, for example because it follows a `return`.
* `Variable 'x' hides another variable of same name in outer scope`: you may be changing the wrong one of the two.
* `Float value truncated in implicit conversion to integer`: the decimals are lost. Write `int(value)` if this is what you want.
* `Value is too large for data type`, `Implicit conversion changed sign of value`: the number that is stored isn't the one that you wrote.
* `Signed/Unsigned mismatch`: an `int` is compared with a `uint`, often the length of an array. It is harmless unless the `int` is negative. Declare the counter of the loop as `uint` to avoid it.

With `-w 2`, warnings are treated as errors.

## Reading an exception

This program is wrong. The function `find_player` returns null, and `hit` uses the result without checking it:

```
class player { int health = 5; }
player@ find_player(string name) {
	return null;
}
void hit(player@ p) {
	p.health--;
}
void play() {
	player@ p = find_player("Sam");
	hit(p);
}
```

If `main` calls `play`, NVGT stops with a message like this one:

```
unhandled exception
in function: void hit(player@)
file: C:/games/test.nvgt
line: 6
description: Null pointer access
--- call stack ---
C:/games/test.nvgt (10): void play()
```

The first part says where it happened and why. The call stack says how the program came there: `hit` was called from line 10, in `play`. One more line, left out here, says where `main` called `play`. Read the list from top to bottom until you find the line that is really at fault. Here, line 6 is innocent, and the function that called it should have checked its handle.

A game compiled in release mode shows the functions but neither files nor lines. Compile with `-C` to keep them, for example for the people who test your game.

In a terminal, the exit code of a script that ended with an exception is 70, and 65 if it didn't compile.

## Common exceptions

### Null pointer access

A handle that refers to nothing was used as if it referred to an object. Typical causes:

* The handle was declared but never set: `sound@ s;` creates no sound. Use `sound s;`, or `sound@ s = sound();`.
* A function returned null because it failed or found nothing.
* An array of handles was given a length: the elements of `enemy@[] enemies(3)` are all null.
* The `@` is missing when setting a handle. `target = e;` tries to copy the content of `e` into the object that `target` refers to. If there is none, this exception follows. Write `@target = e;`.

```nvgt
class enemy { int health = 10; }
enemy@ target;
void attack() {
	if (target is null) return; // Nobody to attack.
	target.health--;
}
void main() {
	attack();
	enemy e;
	@target = e;
	attack();
	println(target.health); // 9
}
```

### Index out of bounds

You asked for an element that the array doesn't have. The first element is number 0, so the last one of an array of 3 is number 2. Calling `remove_last` on an empty array or `remove_at` with a position that doesn't exist also causes it, and so does a cell outside of a `grid`.

A classic case is removing elements while going through an array. This is wrong, because the array becomes shorter during the loop:

```
uint count = enemies.length();
for (uint i = 0; i < count; i++) {
	if (enemies[i].health <= 0) enemies.remove_at(i);
}
```

Go through it from the end. Removing an element then only moves those that have already been examined:

```nvgt
class enemy { int health = 10; }
enemy@[] enemies;
void remove_dead_enemies() {
	for (int i = int(enemies.length()) - 1; i >= 0; i--) {
		if (enemies[i].health <= 0) enemies.remove_at(i);
	}
}
```

The counter must be an `int` here. A `uint` can never be less than 0, so the loop would not end properly.

### Out of range

The same as above for a character of a string: `"abc"[10]`. The method `substr` doesn't throw and returns an empty string instead.

### Divide by zero

The number after `/` or `%` was 0. This also applies to numbers with decimals. Averages are a frequent source: with no elements, the total is divided by 0.

### Overflow in integer division, and Overflow in exponent operation

The result is too large for the type. `10 ** 20` doesn't fit in an `int`. Use a `double` if you need such numbers. Other calculations don't throw: adding 1 to the largest `int` silently gives the smallest one.

### Too large array size

An array was created or resized with a size that can't be right. It is usually a negative number, which becomes very large when it is converted to `uint`.

### Cannot get random element from empty array

`random` was called on an array without elements. Check `empty()` first.

### Stack overflow

A function calls itself, directly or through others, without ever stopping. NVGT gives up after 100000 calls. The call stack shows the same functions again and again. Look for the condition that should have ended it. With two functions that call each other, such as `load_level` and `start_level`, the mistake is easy to overlook. A game that opens its menu from the function of the game, and the game from the function of the menu, has the same problem, only slower: return from one instead of calling the other.

### Unbound function called

A `funcdef` handle was called while it was null. This is the Null pointer access of callbacks:

```nvgt
funcdef void event_callback();
event_callback@ on_death;
void die() {
	if (on_death !is null) on_death();
}
```

### Assertion violation

A condition given to `assert` was false. If the call had a second argument, its text follows. The assertion is usually right, so look at how the program got into this state.

### Exceptions with other texts

Some classes have messages of their own, such as `JSON Exception: unexpected byte 'b' in value` for a damaged JSON text, `Error in regular expression: missing closing parenthesis (at offset 1)`, or `System exception: thread already running` for a thread that was started twice. A script can also throw its own with `throw("text")`, and includes do it too.

## Mistakes that cause no exception

These operations fail silently, or give a harmless value, so you must check the result yourself:

* `load` and `stream` of a sound, and `open` of a file or pack, return false.
* `file_get_contents` returns an empty string if the file doesn't exist.
* `int(d["lives"])` gives 0 if the dictionary has no such key, or if the value is a text, even one like "12". Use `exists` to know whether the key is there.
* `cast<enemy>(object)` gives null if the object is of another class.
* `parse_int("abc")` gives 0, and `parse_int("12abc")` gives 12.

## Catching an exception

Some errors can't be avoided by checking first. A `try` block lets the program continue:

```nvgt
#pragma console
json_object@ read_settings(const string&in text) {
	try {
		return parse_json(text);
	} catch {
		println("The settings are damaged: " + get_exception_info());
	}
	return json_object(); // Empty settings.
}
void main() {
	read_settings("{bad");
	println("The game continues.");
}
```

Only catch what you can deal with. A `catch` around the whole game that does nothing hides your mistakes, and the game then behaves strangely somewhere else.

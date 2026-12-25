# Effective Programming and Game Development with NVGT

This is a beginner's course. It assumes that you have never programmed, and it ends with a small audio game that you can play and extend. Along the way you will write a guessing game and a calculator in three versions, each better than the last.

If you already program in another language, skim the examples here and use the AngelScript Language Reference for the details.

## What is Game Development?

A game is a long list of very exact instructions for a computer: when this key is pressed, play that sound; when the monster is close enough, take away some health. Writing these instructions is called programming, and the text you write is called code, or a script. A computer does exactly what the script says, never what you meant. Much of learning to program is getting used to being that exact.

Programming is only one of the jobs. Somebody also has to decide the rules of the game, find or create the sounds, write the story if there is one, test everything, and fix what goes wrong after the release. In audio games, one person often does it all. This course is mainly about the programming, but the last chapters also talk about planning.

### How to Use This Tutorial

Read the chapters in order, since each one builds on the earlier ones. Type the examples yourself, or copy them, and run every one of them. Then change something and run it again: another number, another text, one line removed. You learn far more from breaking a working program and repairing it than from reading.

If you want more practice, the page Exercises with Solutions has tasks for each chapter.

Nobody remembers all of this after reading it once. It is normal to come back to a chapter several times.

## Your First NVGT Script

You need NVGT, installed as described on the Fresh Start page, and a text editor. Notepad works, although an editor made for programmers, such as Notepad++ or Visual Studio Code, can jump to a line number and helps you more. A word processor isn't suitable, because it stores more than plain text.

Create a new file with this content:

```NVGT
void main() {
	alert("Hello", "Hello, world!");
}
```

Save it as hello.nvgt. Make sure that your editor doesn't turn this into hello.nvgt.txt. Then find the file in your file manager and press enter on it. On Linux, or if you like the command line, type `nvgt hello.nvgt`. A message box appears, with the title "Hello" and the text "Hello, world!". Press enter to close it, and the program ends.

Let us look at the three lines.

`void main() {` begins a function. A function is a piece of code with a name. This one is called main, and that name is special: NVGT starts every program by running the function main. What void and the parentheses mean is explained in the chapter about functions. For now, just write this line as it is.

The character `{` is an opening brace, and the `}` in the last line is a closing brace. Everything between them belongs to the function. Such a group of instructions between braces is called a block. The instructions in it are carried out from top to bottom, and when the closing brace of main is reached, the program is over.

`alert("Hello", "Hello, world!");` is the only instruction, or statement. It uses another function, alert, that is built into NVGT and shows a message box. Using a function is called calling it. To call a function, you write its name and then, in parentheses, the things it needs to know. These are called arguments, and they are separated by commas. Here there are two: the title and the text of the message. The semicolon marks the end of the statement, much like the period at the end of a sentence.

Pieces of text always stand between quotes. Without them, NVGT would try to understand the words as code.

### Details That Matter

* Capital and small letters are different. `Alert` isn't `alert`, and NVGT doesn't know the first one.
* Every opening parenthesis, brace and quote needs its closing partner.
* A statement ends with a semicolon. The lines with braces don't need one.
* Spaces and line breaks between words are up to you. By convention, everything inside a block is moved to the right with one tab, so that people can hear or see what belongs together. NVGT doesn't care, but you will when you search for a missing brace. Many screen readers can announce this indentation.

### When Something Goes Wrong

Before a script runs, NVGT translates it, which is called compiling. If it can't make sense of something, it doesn't run the program at all and shows an error message instead. This happens to every programmer, every day. Let us cause an error on purpose. Remove the semicolon after the alert and run the script again. You get a message similar to this:

```
file: hello.nvgt
line: 3 (1)
ERROR: Expected ';'
```

It tells you the file, the line, the position in the line, and what is wrong. Notice that it says line 3, although the semicolon is missing in line 2. NVGT only noticed the problem when it found the closing brace instead of the semicolon it was waiting for. So remember: the mistake is in the reported line or somewhat before it.

If there are many errors, repair the first one and try again. The others are often only consequences of the first.

Here are the messages that beginners meet most often:

* "Expected" and some character: something is missing before this place, usually a semicolon or a parenthesis.
* "No matching symbol": NVGT doesn't know this name. You probably mistyped it, used the wrong capital letters, or forgot to declare it.
* "No matching signatures to": the function exists, but you gave it the wrong number or the wrong kind of arguments.
* "Unexpected end of file": a closing brace is missing somewhere.

There are also errors that only show up while the program runs, and programs that run without any error but do the wrong thing. We will get to those.

### Sharing a Program

As long as you are working on a program, you simply run the script. To give a game to someone who doesn't have NVGT, you compile it to a program file: open the context menu of the script in Windows Explorer and choose "Compile script (release)", or type `nvgt -c hello.nvgt` on the command line. The result is a program such as hello.exe that no longer contains the text of your script. The page about compiling your project for distribution has all the details.

### comments

Sometimes you want to leave a note in the code. Anything after two slashes is ignored until the end of the line:

```NVGT
// This program greets the world.
void main() {
	alert("Hello", "Hello, world!"); // The first text is the title.
	/* This kind of comment can go on
	over several lines, until these characters: */
}
```

Notes like these are called comments. Use them to explain why you did something, because in three months you will have forgotten. They are also handy for switching off a line while you search for an error: put two slashes before it, and it no longer exists for NVGT.

## variables

A program has to remember things: the player's score, the name of the current level, the position of a monster. For this it uses variables. A variable is a place in memory with a name, and holds one value at a time.

```NVGT
void main() {
	int score = 10;
	alert("Score", score);
	score = 25;
	alert("Score", score);
}
```

The line `int score = 10;` creates, or declares, a variable. It says three things. `int` is the type: this variable holds a whole number. `score` is the name, which you choose. `= 10` puts a first value into it.

The line `score = 25;` puts a new value into the variable, and the old one is gone. The type isn't repeated, because the variable already exists. The equal sign here doesn't say that two things are equal. It is a command: take what is on the right and store it in the variable on the left.

Notice that the second argument of alert is written without quotes. `"score"` would be the word score, but `score` is the variable, and the alert shows its content.

A name can contain letters, digits and underscores, and can't begin with a digit. It can't contain spaces, so two words are usually joined by an underscore, as in `high_score`. Words that have a meaning in the language, such as `int` or `if`, can't be used. Choose names that say what the variable is for. `h` might be health, height or hour, and you will have to guess every time you read it.

### Variables of Type int

`int` is short for integer, a whole number. Integers can be calculated with, using these signs, which are called operators:

* `+` adds
* `-` subtracts
* `*` multiplies
* `/` divides
* `%` gives the remainder of a division

```NVGT
void main() {
	int coins = 17;
	int players = 5;
	int share = coins / players;
	int rest = coins % players;
	alert("Coins", "Everyone gets " + share + ", and " + rest + " are left over.");
}
```

This program says "Everyone gets 3, and 2 are left over." When two integers are divided, the result is an integer too, and the fraction is thrown away. This isn't rounding: `19 / 5` is 3 as well.

As in school, multiplication and division come before addition and subtraction, so `2 + 3 * 4` is 14. Parentheses change the order: `(2 + 3) * 4` is 20. If you aren't sure, use parentheses. They cost nothing.

Dividing by zero is impossible, and a program that tries it stops with an error.

Very often you want to change a variable based on its old value:

```NVGT
void main() {
	int score = 10;
	score = score + 5; // Take the old value, add 5, store the result. Now 15.
	score += 5; // A shorter way to write the same. Now 20.
	score -= 2; // 18
	score *= 2; // 36
	score++; // Add 1: 37.
	score--; // Subtract 1: 36.
	alert("Score", score);
}
```

If you only declare a variable, as in `int score;`, and read it before you have stored anything, you get some random number that happened to be in memory. So always give a number its first value right away.

### Other Kinds of Integers

An `int` can hold numbers from about minus two billion to plus two billion, which is enough for nearly everything. For special cases there are others. `uint` can't be negative, but goes up to about 4 billion. `int64` is for huge numbers. `int8`, `int16`, `uint8` and `uint16` are small and save memory when you need millions of them.

You will meet `uint` often, because functions that count something return it. Be careful with subtraction there: if a `uint` contains 0 and you subtract 1, the result isn't -1, but wraps around to the largest possible number, 4294967295. For your own variables, prefer `int`.

### Variables of Type float and double

For numbers with a fraction, use `float` or `double`. They differ in precision: a float keeps about 7 digits, a double about 15. Prefer `double`. The decimal separator is always a period.

```NVGT
void main() {
	double price = 2.5;
	int amount = 3;
	alert("Total", price * amount); // 7.5
	double half = 1 / 2; // Careful!
	double real_half = 1.0 / 2;
	alert("Halves", half + " and " + real_half); // 0 and 0.5
}
```

The surprise in the last lines is a classic. In `1 / 2`, both numbers are integers, so the result is the integer 0. It doesn't matter that it is stored in a double afterwards. As soon as one of the two numbers has a fraction, as in `1.0 / 2`, the calculation is done with fractions. If you have two int variables, write `double(a) / b`.

The other direction works too: when you store 3.7 in an `int`, it becomes 3. The function `round` rounds properly: `round(3.7, 0)` is 4, and `round(3.14159, 2)` is 3.14. The second argument is the number of digits after the period.

### string variables

Text is stored in variables of type `string`.

```NVGT
void main() {
	string first = "Ada";
	string last = "Lovelace";
	string full = first + " " + last;
	alert("Name", full);
	int age = 36;
	alert("Age", full + " became " + age + " years old.");
}
```

With strings, `+` doesn't add but joins. If one side is a string and the other a number, the number is turned into text. Watch the spaces: the program joins exactly what you give it, so " became " needs a space at both ends.

This leads to another classic surprise. `"Total: " + 2 + 3` is "Total: 23", because NVGT works from left to right: first "Total: 2", then a 3 is attached. Write `"Total: " + (2 + 3)` to get 5.

A string that begins with a quote ends at the next one. So how do you put a quote into it? With a backslash before it, `\"`. A backslash and the following character together stand for something that can't be written directly:

* `\"` is a quote
* `\n` is a line break
* `\\` is one backslash
* `\t` is a tab

So `"She said \"hello\" and left.\nThen it was quiet."` contains two quotes and two lines. You can also put the whole string between single quotes; then double quotes inside need no backslash.

`+=` works with strings too, and attaches something at the end: after `string s = "sun"; s += "light";`, s is "sunlight". The other operators of arithmetic make little sense for text, except that `"ha" * 3` is "hahaha".

If a text is too long for one line, close it, and open a new one on the next line. Two texts in quotes that follow each other without anything between them are joined:

```NVGT
void main() {
	alert("The Cave", "It is dark here. You hear water dripping to your left, "
		"and something breathing to your right.");
}
```

### Useful String Methods

A string can tell you things about itself, and make changed copies of itself. You write the name of the variable, a period, and what you want to know:

```NVGT
void main() {
	string word = "Dragon";
	alert("Length", word.length()); // 6
	alert("Small letters", word.lower()); // dragon
	alert("First letter", word[0]); // D
	alert("Part", word.substr(0, 4)); // Drag
	alert("Position", word.find("gon")); // 3
	alert("Replaced", word.replace("Dragon", "Wagon")); // Wagon
	alert("Original", word); // Dragon
}
```

* `length()` is the number of characters. Letters such as é count as two or more, because NVGT counts bytes.
* `lower()` and `upper()` give the text in small or capital letters. Use `lower()` before you compare what a player typed, since "Yes" and "yes" are different texts for NVGT. `trim_whitespace()` removes spaces at both ends, which people type by accident.
* `word[0]` is the first character. Counting begins at 0, so the last of the six is `word[5]`.
* `substr(0, 4)` is a part: begin at position 0 and take 4 characters.
* `find` gives the position of a text inside the other, or -1 if it isn't there.
* `replace` gives a copy in which one text is replaced by another.

The last line shows that none of them changed the variable. To keep a result, store it: `word = word.lower();`.

### Asking the Player

The function `input_box` shows a window with a text field, and gives back what was typed. A function that gives something back can be used wherever a value is expected:

```NVGT
void main() {
	string name = input_box("Welcome", "What is your name?");
	alert("Welcome", "Hello, " + name + "!");
}
```

What comes back is always a string, even if the player types digits, and you can't calculate with a string. The functions `parse_int`, for whole numbers, and `parse_double`, for numbers with a fraction, turn text into numbers:

```NVGT
void main() {
	string answer = input_box("Age", "How old are you?");
	int age = parse_int(answer);
	alert("Age", "In ten years you will be " + (age + 10) + ".");
}
```

If the text doesn't begin with a number, both functions return 0. You will also meet `parse_float`, which gives the less precise `float`: with it, "0.1" becomes 0.100000001490116 in a double. If the player presses cancel, `input_box` returns an empty string, written as `""`.

### boolean variables (bool)

The type `bool` has only two possible values, `true` and `false`. It is named after the mathematician George Boole. A bool answers a question with yes or no: is the door open? Is the game over? You will see in a moment how useful that is.

```NVGT
void main() {
	bool door_open = false;
	door_open = true;
	alert("Is the door open?", door_open); // true
}
```

### Const Keyword

Some values never change while the program runs, such as the greatest possible health. If you write `const` before the declaration, NVGT makes sure that nobody changes the value by mistake:

```NVGT
const int MAX_HEALTH = 100;

void main() {
	alert("Health", "You can have up to " + MAX_HEALTH + " points.");
	// MAX_HEALTH = 200; // Without the slashes, this would be a compile error.
}
```

Constants are usually written in capital letters. Using them instead of plain numbers has two advantages: the name explains the number, and if you want to change it, you have to do so in one place only.

This constant is declared outside of main. The difference is explained in the chapter about functions.

## Learning Project: Calculator

It is time for the first version of our calculator. It asks for two numbers and adds them.

```NVGT
void main() {
	double first = parse_double(input_box("Calculator", "First number:"));
	double second = parse_double(input_box("Calculator", "Second number:"));
	alert("Result", first + " plus " + second + " is " + (first + second));
}
```

Look at the first line. `input_box` is called inside the parentheses of `parse_double`. NVGT works from the inside to the outside: it first shows the box, then passes the answer to parse_double, then stores the number. You could write it as two statements with a variable in between, and this is a good idea whenever a line becomes hard to read.

Exercise: extend the program so that it shows the difference and the product as well.

What this calculator can't do is let the user choose what to calculate. For that it has to make decisions.

## conditionals and the if statement

With `if`, a piece of code runs only under a certain condition:

```NVGT
void main() {
	int age = parse_int(input_box("Age", "How old are you?"));
	if (age >= 18) {
		alert("Welcome", "Come in!");
	} else {
		alert("Sorry", "Come back in " + (18 - age) + " years.");
	}
}
```

The condition stands in parentheses. If it is true, the first block runs, otherwise the block after `else`. The else part can be left out if there is nothing to do in that case.

These operators compare two values, and the result is true or false:

* `==` equal
* `!=` not equal
* `<` less than
* `<=` less than or equal
* `>` greater than
* `>=` greater than or equal

Note the double equal sign. One equal sign stores a value, two compare. If you write `if (age = 18)` by mistake, NVGT reports an error, because a number isn't a condition.

For more than two possibilities, chain them:

```NVGT
void main() {
	int health = 40;
	if (health <= 0) {
		alert("Health", "You are dead.");
	} else if (health < 25) {
		alert("Health", "You can hardly stand.");
	} else if (health < 75) {
		alert("Health", "You are wounded.");
	} else {
		alert("Health", "You feel great.");
	}
}
```

The conditions are tested from top to bottom, and only the first block that fits is executed. The order therefore matters. If the test for less than 75 came first, a player with 10 points would only be "wounded".

### Combining Conditions

* `and` is true if both conditions are true
* `or` is true if at least one of them is true
* `not` turns true into false and the other way round

You will also see the forms `&&`, `||` and `!`, which mean the same.

```NVGT
void main() {
	bool has_key = true;
	bool door_locked = true;
	int strength = 30;
	if (not door_locked) {
		alert("Door", "It isn't even locked.");
	} else if (has_key or strength > 80) {
		alert("Door", "You open the door.");
	} else {
		alert("Door", "It doesn't move.");
	}
}
```

A bool is a condition by itself, so there is no need to write `if (has_key == true)`.

Each side of `and` and `or` must be a complete condition. "If the number is 1 or 2" is `if (number == 1 or number == 2)`, not `if (number == 1 or 2)`. If you mix both words in one condition, use parentheses, since `and` is applied before `or`.

NVGT looks at the second side only if it still matters. If the left side of `and` is false, the whole can't be true any more, and the right side is skipped. So `if (players > 0 and coins / players > 5)` never divides by zero.

### Choosing Between Two Values

Sometimes an `if` only decides which of two values to use. For this there is a short form with a question mark and a colon:

```NVGT
void main() {
	int lives = 1;
	string text = lives + (lives == 1 ? " life" : " lives") + " left.";
	alert("Lives", text); // 1 life left.
}
```

Read it as a question: is lives equal to 1? If so, take the value before the colon, otherwise the one after it. The parentheses around the whole are needed here, because `+` would otherwise be applied first.

### The switch Statement

When you compare one number with many fixed values, `switch` is easier to read than a long chain of `if`:

```NVGT
void main() {
	int choice = parse_int(input_box("Menu", "1 for sword, 2 for bow, 3 for running away:"));
	switch (choice) {
		case 1:
			alert("Fight", "You swing your sword.");
			break;
		case 2:
			alert("Fight", "You shoot an arrow.");
			break;
		case 3:
			alert("Fight", "You run.");
			break;
		default:
			alert("Fight", "You hesitate for too long.");
	}
}
```

NVGT jumps to the case with the matching value, or to `default` if there is none. `break` leaves the switch. If you forget it, the program continues into the next case, and a player who swings the sword also shoots an arrow. `switch` works only with whole numbers, not with strings.

Continuing into the next case is useful when several values should do the same. Write them one after the other: `case 1: case 2: case 3:`, and then the statements for all three.

## loops

Most games repeat things: the player gets another try, the next monster appears, the program checks the keyboard again. Code that repeats is called a loop.

### While Loops

`while` looks like `if`, but at the end of the block the program goes back and tests the condition again. It continues until the condition is false.

```NVGT
void main() {
	int counter = 3;
	while (counter > 0) {
		alert("Countdown", counter);
		counter--;
	}
	alert("Countdown", "Liftoff!");
}
```

You get four messages: 3, 2, 1, and "Liftoff!".

What happens if you forget the line `counter--;`? The condition stays true forever, and so does the loop. This is called an infinite loop. If your program hangs, that is the first thing to look for. On Windows, you can end such a program with the task manager.

### Do-While Loops

Here the condition is at the end, so the block runs at least once. This suits questions that have to be repeated until the answer is acceptable:

```NVGT
void main() {
	int number;
	do {
		number = parse_int(input_box("Choose", "Enter a number from 1 to 10:"));
	} while (number < 1 or number > 10);
	alert("Choose", "You chose " + number);
}
```

This is the only place where a semicolon follows the condition of a loop. After `while (counter > 0)` in the previous example, a semicolon would be a mistake: NVGT would repeat nothing at all, forever.

### For Loops

When you know how often to repeat, `for` puts everything about the counting into one line:

```NVGT
void main() {
	string line = "";
	for (int i = 1; i <= 5; i++) {
		line += i + " times 7 is " + (i * 7) + ".\n";
	}
	alert("Table", line);
}
```

There are three parts between the parentheses, separated by semicolons:

1. `int i = 1` is done once, before the loop begins.
2. `i <= 5` is the condition. It is tested before each round.
3. `i++` is done after each round.

Variables that only count are traditionally called i, for index. The variable exists only inside the loop.

A loop can contain another one. The inner loop then runs completely in every round of the outer one. This program lists the 36 ways in which two dice can fall:

```NVGT
void main() {
	string list = "";
	for (int first = 1; first <= 6; first++) {
		for (int second = 1; second <= 6; second++) {
			list += first + " and " + second + ", ";
		}
	}
	alert("Dice", list);
}
```

### Break And Continue Statements

`break` leaves a loop immediately. `continue` skips the rest of the current round and goes on with the next one.

```NVGT
void main() {
	string text = "";
	for (int i = 1; i <= 100; i++) {
		if (i % 3 == 0) continue; // Leave out multiples of 3.
		if (i > 10) break; // Enough.
		text += i + " ";
	}
	alert("Numbers", text); // 1 2 4 5 7 8 10
}
```

If a block consists of a single statement, the braces can be left out, as in the two lines with `if`. Be careful with this: if you later add a second statement below, it doesn't belong to the `if`.

Inside a loop within a loop, `break` and `continue` concern only the inner one.

A loop with the condition `true` runs until a `break`. You will see this often, for example in the next program.

## Learning Project: Guess the Number

Now you know enough for a first game. The computer thinks of a number, and the player has to find it. The function `random(1, 100)` returns a random whole number from 1 to 100, both included.

```NVGT
void main() {
	int secret = random(1, 100);
	int tries = 0;
	string message = "I am thinking of a number from 1 to 100.";
	while (true) {
		string answer = input_box("Guess the Number", message);
		if (answer == "") break; // The player pressed cancel.
		int guess = parse_int(answer);
		tries++;
		if (guess < secret) {
			message = guess + " is too low.";
		} else if (guess > secret) {
			message = guess + " is too high.";
		} else {
			alert("Guess the Number", "Correct! You needed " + tries + " tries.");
			break;
		}
	}
}
```

Follow the program line by line with a number in mind, as if you were the computer. Then try to solve these exercises:

* Let the player lose after eight tries.
* If the guess is less than 5 away from the secret number, add "but you are close". The function `abs` removes the sign of a number: `abs(guess - secret)` is the distance.
* Ask at the end whether the player wants another round. The function `question("Again?", "Play again?")` shows a box with yes and no, and returns 1 for yes. You will need a loop around the whole game.

## functions

You have already used functions, such as `alert`, `input_box` and `random`, and you have written one: main. As programs grow, you divide them into more functions of your own. There are two reasons: a function can be used many times but is written only once, and a well-chosen name makes the program easier to read.

```NVGT
void greet(string name) {
	alert("Welcome", "Hello, " + name + "!");
}

void main() {
	greet("Ann");
	greet("Bob");
}
```

The program begins in main, as always, no matter where main is written. It meets `greet("Ann")`, jumps to the function, stores "Ann" in the variable `name`, runs the block, comes back, and goes on with the next line.

The variables between the parentheses of a function are called parameters. Each one has a type and a name, and they are separated by commas. A function without parameters has empty parentheses, but they can't be left out.

### Returning a Value

The word before the name says what kind of value the function gives back. `void` means nothing at all. Any other type means that the function has to return a value of that type:

```NVGT
int larger(int a, int b) {
	if (a > b) return a;
	return b;
}

void main() {
	int best = larger(12, 30);
	alert("Best", best); // 30
	alert("Best of three", larger(larger(5, 9), 7)); // 9
}
```

`return` ends the function at once. That is why no `else` is needed here: if a is greater, the last line is never reached. If there is a way through the function that doesn't end with a return, NVGT reports "Not all paths return a value".

In a void function, `return;` without a value can be used to leave early.

Functions that answer a question with a bool make conditions pleasant to read:

```NVGT
bool is_even(int number) {
	return number % 2 == 0;
}

void main() {
	int number = parse_int(input_box("Number", "Enter a number:"));
	if (is_even(number)) alert("Number", "Even.");
	else alert("Number", "Odd.");
}
```

### Local and Global Variables

A variable that is declared inside a function belongs to that function. Others can't see it, and it disappears when the function ends. It is called a local variable. Two functions can each have a variable `i` without disturbing each other. More precisely, a variable lives in the block, the pair of braces, in which it was declared.

A variable declared outside of all functions is global. Every function can use it, and it exists for as long as the program runs.

```NVGT
int gold = 100;

bool buy(string item, int price) {
	if (price > gold) {
		alert("Shop", "You can't afford the " + item + ".");
		return false;
	}
	gold -= price;
	alert("Shop", "You buy the " + item + " and have " + gold + " gold left.");
	return true;
}

void main() {
	buy("lamp", 30);
	buy("sword", 90);
}
```

Global variables are practical for things that concern the whole game. But if everything is global, every function can change everything, and errors become hard to find. As a rule, make a variable local if you can, and pass values as arguments.

### Default Values

A parameter can have a default value, which is used when the caller doesn't say anything. Such parameters come last.

```NVGT
int roll(int dice = 1, int sides = 6) {
	int total = 0;
	for (int i = 0; i < dice; i++) total += random(1, sides);
	return total;
}

void main() {
	alert("One die", roll());
	alert("Three dice", roll(3));
	alert("Two dice with 20 sides", roll(2, 20));
}
```

### Several Functions With the Same Name

Two functions may have the same name if their parameters are different. NVGT chooses the one that fits the arguments. This is called overloading.

```NVGT
void reward(int gold) {
	alert("Reward", "You find " + gold + " gold coins.");
}

void reward(string item) {
	alert("Reward", "You find a " + item + ".");
}

void main() {
	reward(20); // Calls the first one.
	reward("rusty key"); // Calls the second one.
}
```

It isn't enough if only the type of the result differs, because the call `reward(20);` wouldn't show which one you mean.

### Functions That Call Themselves

A function can call any function, even itself. This is called recursion, and suits tasks that contain a smaller version of the same task. The number of ways to put 5 books in a row is 5 times the number of ways for 4 books, and so on down to a single book:

```NVGT
int arrangements(int books) {
	if (books <= 1) return 1; // The end: one book, one way.
	return books * arrangements(books - 1);
}

void main() {
	alert("Five books", arrangements(5)); // 120
}
```

The first line is the important one. Without a case that ends it, the function would call itself forever, and the program would stop with the message "Stack overflow". Most of the time a loop does the job just as well. You will meet recursion again when a game searches a maze or a folder with folders in it.

### Bonus: Some notes About References (Advanced)

A function normally receives copies. If it changes its parameters, the variables of the caller stay as they were:

```NVGT
void heal(int health) {
	health += 50; // Changes only the copy.
}

void main() {
	int health = 10;
	heal(health);
	alert("Health", health); // Still 10.
}
```

The simplest remedy is to return the new value and store it: `health = heal(health);`. If you put `&out` after the type, the parameter becomes a way to give something back. This is useful when a function has more than one result:

```NVGT
bool read_number(string prompt, double &out number) {
	number = 0;
	string answer = input_box("Number", prompt);
	if (answer == "") return false;
	number = parse_double(answer);
	return true;
}

void main() {
	double number;
	if (read_number("Enter a number:", number)) alert("Twice", number * 2);
	else alert("Number", "You entered nothing.");
}
```

The function tells through its return value whether there was an answer, and stores the number itself in the caller's variable.

You will also see `const string &in text` in many places. It means that the function may read the text but not change it, and saves the time for copying it. The Language Reference explains all variants.

### Calculator, Second Version

With functions, we can write a calculator that lets the user choose the operation, notices mistakes, and continues until the user has had enough.

```NVGT
bool calculate(double a, string operation, double b, double &out result) {
	result = 0;
	if (operation == "+") result = a + b;
	else if (operation == "-") result = a - b;
	else if (operation == "*") result = a * b;
	else if (operation == "/") {
		if (b == 0) return false;
		result = a / b;
	} else return false;
	return true;
}

void main() {
	while (true) {
		string answer = input_box("Calculator", "First number, or nothing to quit:");
		if (answer == "") break;
		double first = parse_double(answer);
		string operation = input_box("Calculator", "Operation: +, -, * or /");
		double second = parse_double(input_box("Calculator", "Second number:"));
		double result;
		if (calculate(first, operation, second, result)) {
			alert("Result", first + " " + operation + " " + second + " = " + result);
		} else {
			alert("Error", "This can't be calculated.");
		}
	}
}
```

See how the work is divided: main talks to the user, and calculate only calculates. We could give the program a completely different interface and use calculate again without a change. That is exactly what we will do.

## Enums

In the chapter about switch, the numbers 1, 2 and 3 stood for a sword, a bow and running away. In a larger program nobody remembers such things. An enum gives names to a list of numbers:

```NVGT
enum weapon {
	WEAPON_FIST, // 0
	WEAPON_SWORD, // 1
	WEAPON_BOW // 2
}

int get_damage(weapon w) {
	switch (w) {
		case WEAPON_SWORD: return 10;
		case WEAPON_BOW: return 7;
	}
	return 1;
}

void main() {
	weapon current = WEAPON_BOW;
	alert("Damage", get_damage(current));
}
```

An enum is declared outside of functions. Its name, here `weapon`, becomes a type of its own. NVGT has many enums and constants like this, for example `KEY_SPACE` for the space bar.

## Arrays (Lists)

Imagine a board game with 40 squares, and for each square you want to store how many coins lie there. Forty variables called square1, square2 and so on would be terrible: you couldn't even say "the square on which the player stands". An array solves this. It is a numbered list of values of the same type.

```NVGT
void main() {
	string[] rooms = {"kitchen", "hall", "cellar"};
	alert("First", rooms[0]);
	alert("Last", rooms[2]);
	rooms[1] = "library"; // Replaces the hall.
	alert("How many?", rooms.length());
}
```

The square brackets after the type make it an array: `string[]` is a list of strings, `int[]` a list of integers. The braces contain the starting values.

### Accessing and Modifying Array Elements

A single value in an array is called an element, and its number is the index. Counting begins at 0, so an array with three elements has the indexes 0, 1 and 2. This takes some time to get used to, and is the reason for many errors. If you use an index that doesn't exist, the program stops with "Index out of bounds".

The index can be any calculation, and that is the whole point:

```NVGT
void main() {
	int[] coins(40); // 40 squares, each with 0 coins.
	for (int i = 0; i < 10; i++) {
		coins[random(0, 39)]++; // Drop a coin on a random square.
	}
	int position = 0;
	int collected = 0;
	while (position < 40) {
		collected += coins[position];
		position += random(1, 6);
	}
	alert("Board", "You collected " + collected + " of 10 coins.");
}
```

`int[] coins(40);` creates an array with 40 elements. Don't confuse this with `coins[40]`, which would be the element with the index 40, and doesn't exist here.

NVGT also accepts negative indexes, which count from the end: `rooms[-1]` is the last element.

### Common Array Methods

An array can do things by itself. You ask it by writing its name, a period, and the function you want. A function that belongs to a thing in this way is called a method. You have already seen `rooms.length()`. These are the most useful ones:

```NVGT
void main() {
	string[] items; // An empty list.
	items.insert_last("lamp"); // Add at the end.
	items.insert_last("rope");
	items.insert_at(0, "sword"); // Add at the beginning: sword, lamp, rope.
	items.remove_at(1); // Remove the lamp: sword, rope.
	int where = items.find("rope"); // 1, or -1 if it isn't there.
	items.sort_ascending(); // Alphabetical order: rope, sword.
	string text = join(items, ", "); // All elements in one string.
	alert("Items", text + ". The rope was at " + where + ".");
	if (items.is_empty()) alert("Items", "You have nothing.");
}
```

`join` is a normal function that puts the elements of a string array together, with the given text in between. Its counterpart is the string method `split`: `"a,b,c".split(",")` gives an array with three elements.

### Looping Through Arrays

Arrays and loops belong together. The classic way uses an index that runs from 0 up to, but not including, the length:

```NVGT
void main() {
	int[] scores = {120, 45, 300};
	int total = 0;
	for (uint i = 0; i < scores.length(); i++) {
		total += scores[i];
	}
	alert("Total", total);
}
```

If you only want to look at each element, `foreach` is shorter:

```NVGT
void main() {
	string[] items = {"sword", "lamp", "rope"};
	string text = "You carry:";
	foreach (string item : items) text += " " + item;
	alert("Inventory", text);
}
```

Read it as "for each string item in items". In each round, `item` contains the next element. It is a copy, so to change the array itself, use the form with the index.

### Arrays of Arrays

The elements of an array can be arrays themselves. This gives you a map with rows and columns:

```NVGT
void main() {
	string[] map = {
		"#####",
		"#..k#",
		"#####"
	};
	int[][] visits(3, int[](5)); // 3 rows of 5 numbers, all 0.
	int x = 3, y = 1;
	visits[y][x]++;
	alert("Map", "At column " + x + " of row " + y + " there is a " + map[y][x] + ". Visits: " + visits[y][x]);
}
```

The first index chooses the row, the second the place in this row. The list of strings works in the same way, because `map[y]` is a string, and a string has an index of its own. Drawing a map with characters, here `#` for walls, `.` for floor and `k` for a key, is a quick way to design a level, and easy to check with a screen reader or a braille display.

### Calculator, Third Version

Now the calculator learns to understand a whole line such as `2 + 3 * 4`. The idea is this: split the line at the spaces, which gives an array of numbers and operators. First look for a multiplication or division, calculate it, and replace the three parts by the result. When none is left, do the same with addition and subtraction.

```NVGT
bool calculate(double a, string operation, double b, double &out result) {
	result = 0;
	if (operation == "+") result = a + b;
	else if (operation == "-") result = a - b;
	else if (operation == "*") result = a * b;
	else if (operation == "/") {
		if (b == 0) return false;
		result = a / b;
	} else return false;
	return true;
}

// Calculates all operations of the two given kinds, from left to right.
bool reduce(string[]@ parts, string operation1, string operation2) {
	uint i = 1; // The first operator is the second part.
	while (i + 1 < parts.length()) {
		if (parts[i] == operation1 or parts[i] == operation2) {
			double result;
			if (!calculate(parse_double(parts[i - 1]), parts[i], parse_double(parts[i + 1]), result)) return false;
			parts[i - 1] = result; // The result takes the place of the first number.
			parts.remove_at(i); // Remove the operator.
			parts.remove_at(i); // The second number has moved to this place.
		} else i += 2; // Go to the next operator.
	}
	return true;
}

string evaluate(string line) {
	string[]@ parts = line.split(" ");
	if (parts.length() % 2 == 0) return "Please separate numbers and operators with spaces.";
	if (!reduce(parts, "*", "/")) return "This can't be calculated.";
	if (!reduce(parts, "+", "-")) return "This can't be calculated.";
	if (parts.length() != 1) return "I only know +, -, * and /.";
	return parts[0];
}

void main() {
	string message = "Type a calculation such as 2 + 3 * 4, or nothing to quit:";
	while (true) {
		string line = input_box("Calculator", message);
		if (line == "") break;
		message = line + " = " + evaluate(line);
	}
}
```

The `@` in `string[]@` means that the function works on the caller's array itself and not on a copy. This is called a handle, and has its own section later on.

Take your time with the function `reduce`. Take a piece of paper, or an empty text file, write down the array for `2 + 3 * 4`, and carry out each line yourself. This is what programmers do when they don't understand a piece of code, including their own.

## Dictionaries

In an array, you find a value by its number. In a dictionary, you find it by a name, which is called the key. This is practical for things like the inventory of a shop, or the settings of a game.

```NVGT
void main() {
	dictionary prices;
	prices["lamp"] = 30;
	prices["rope"] = 12;
	prices["sword"] = 90;

	string wish = input_box("Shop", "What would you like to buy?");
	int price;
	if (prices.get(wish, price)) {
		alert("Shop", "That will be " + price + " gold.");
	} else {
		alert("Shop", "We don't sell that. We have: " + join(prices.get_keys(), ", "));
	}
}
```

`get` looks for the key. If it is there, the value is stored in the variable and get returns true. Otherwise it returns false. If you are sure that a key exists, you can also write `int(prices["lamp"])`. The `int` is needed because a dictionary can contain values of any type, and NVGT can't know in advance which one you will find.

`prices.exists("lamp")` tells whether a key exists, `prices.delete("lamp")` removes it, and `prices.size()` returns the number of entries.

## Using Objects

Strings, arrays and dictionaries aren't simple values like numbers. They are objects: things that contain data and have methods to work with it. NVGT has many more types of objects. You create one like a variable, and use its methods with a period.

Some objects also have properties, which are used like variables. An example is the timer, a kind of stopwatch. It starts to run when it is created, and its property `elapsed` is the time that has passed, in milliseconds. A second has 1000 of them.

```NVGT
void main() {
	alert("Ready?", "Press enter when you think that ten seconds have passed.");
	timer clock;
	alert("Waiting", "Now?");
	int time = clock.elapsed;
	alert("Result", "That was " + (time / 1000.0) + " seconds.");
}
```

`clock.restart()` sets a timer back to zero, and `clock.pause()` and `clock.resume()` stop it and let it run on. A timer never does anything by itself. It is your program that looks at it from time to time, and you will soon see how.

The reference part of this documentation lists every type with all of its methods and properties. Looking things up there is a normal part of programming, not a sign of weakness.

## include scripts

A script can use code from other files. The line `#include "speech.nvgt"` at the beginning makes everything in speech.nvgt available, as if you had written it yourself. This particular file comes with NVGT and contains the function `speak`. It speaks through the player's screen reader, or through a speech engine of the operating system if no screen reader is running.

```NVGT
#include "speech.nvgt"

void main() {
	speak("Hello from the speech include!");
	wait(3000);
}
```

`wait(3000)` pauses the program for three seconds. It is needed here because `speak` doesn't wait until the text has been spoken. Without it, the program would be over before you hear a word.

NVGT looks for the file in the folder of your script first, and then in its own include folder. The reference describes everything that is available there: menus, forms, sound pools and more.

## The Game Loop, Keyboard Input, and Timers

Message boxes are fine for a quiz, but a real game reacts to single keys, and things happen in it even when the player does nothing. For this we need a window and a loop.

### The Basic Game Loop

```NVGT
#include "speech.nvgt"

void main() {
	show_window("My Game");
	speak("Press space to jump, or escape to leave.");
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
		if (key_pressed(KEY_SPACE)) speak("Hop!");
	}
}
```

`show_window` opens a window with the given title. It stays empty, but the system sends key presses only to the window that has the focus, so without it the game would hear nothing.

Then the loop begins that is at the heart of nearly every game. Many times per second it does the same three things: it looks at the keyboard, updates the world of the game, and presents what has changed, in our case with sound.

`wait(5)` makes the loop rest for 5 milliseconds in each round. Never leave it out. During the wait, NVGT also collects new key presses and takes care of the window. A loop without it uses all the power of the processor and never notices that a key was pressed.

### Keyboard Input Functions

* `key_pressed(KEY_SPACE)` is true once, when the key goes down. Use it for actions like jumping or shooting.
* `key_down(KEY_SPACE)` is true for as long as the key is held. Use it for walking.
* `key_released(KEY_SPACE)` is true once, when the key is let go.
* `key_repeating(KEY_SPACE)` is true when the system repeats a key that is held, as in a text field.

The names of the keys are what you would expect: `KEY_A`, `KEY_1`, `KEY_LEFT`, `KEY_RETURN`, `KEY_ESCAPE`, `KEY_LCTRL`. For a combination such as control and S, check both: `if (key_down(KEY_LCTRL) and key_pressed(KEY_S))`.

### Using Timers

If you use `key_down` alone for walking, the player takes a step in every round of the loop, which can be 200 steps per second. A timer slows this down:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Walking");
	int position = 0;
	timer step_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (step_timer.elapsed >= 300) {
			if (key_down(KEY_RIGHT)) {
				position++;
				step_timer.restart();
				speak(position);
			} else if (key_down(KEY_LEFT)) {
				position--;
				step_timer.restart();
				speak(position);
			}
		}
	}
}
```

A step is possible only if at least 300 milliseconds have passed since the last one. After a step, the timer starts again from zero.

This pattern, "if enough time has passed, do something and restart the timer", is used for everything that happens at regular intervals: a monster that attacks every two seconds, a bomb that ticks, a new enemy every half minute. Each of these gets its own timer. Don't use `wait(2000)` for such things, since the whole game would stand still during the wait.

### Frame-Independent Movement

The pattern also keeps the speed of the game the same on every computer. A loop that moves something in each round runs faster on a fast machine. A loop that asks a timer doesn't.

For very smooth movement, calculate the distance from the time that has passed since the last round:

```NVGT
#include "speech.nvgt"

const double SPEED = 4.0; // Meters per second.

void main() {
	show_window("Running");
	double position = 0;
	timer frame_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		double seconds = frame_timer.elapsed / 1000.0;
		frame_timer.restart();
		if (key_down(KEY_RIGHT)) position += SPEED * seconds;
		if (key_down(KEY_LEFT)) position -= SPEED * seconds;
		if (key_pressed(KEY_SPACE)) speak("You are at " + round(position, 1) + " meters.");
	}
}
```

For a game that works with steps and squares, as most audio games do, the first method is easier.

## Working with Audio and Sound

### Basic Sound Playback

A sound is an object of the type `sound`. If you have a sound file, you load it and play it. NVGT reads wav, ogg, mp3 and flac files. The path begins at the folder of the script:

```NVGT
void main() {
	show_window("Sound");
	sound music;
	if (!music.load("sounds/music.ogg")) {
		alert("Error", "The file sounds/music.ogg can't be loaded.");
		return;
	}
	music.play_looped();
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```

`load` returns false if it doesn't work, for example because the file doesn't exist. In that case, tell yourself about it, as above. Otherwise you will wonder why your game is silent.

* `play()` plays the sound once and lets your program continue immediately.
* `play_looped()` repeats it until you stop it.
* `play_wait()` plays it once and waits until it has finished.
* `pause()` interrupts it, and `play()` then continues at that point.
* `stop()` ends it. The next `play()` begins at the start.
* The property `playing` is true while the sound can be heard.

A sound exists only as long as its variable. If you create one inside a function and return right after `play()`, it is cut off at once. Declare sounds outside of functions, or in main, or inside objects that live long enough.

### Sounds Without Files

So that you can try everything here without looking for sounds, we will create them with the `tone_synth` class. It produces simple tones like those of an old game console. You tell it which notes you want, and in the end it gives you a sound.

```NVGT
// Creates a sound from notes, separated by spaces, each lasting the given milliseconds.
sound@ make_tune(string notes, int note_length, int waveform = 3) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 is sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = -10;
	string[]@ list = notes.split(" ");
	foreach (string note : list) {
		synth.note_ms(note, note_length);
		synth.rest_ms(note_length); // Go on to the time after this note.
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Tunes");
	sound@ start = make_tune("C4 E4 G4 C5", 120);
	sound@ buzzer = make_tune("C3 C2", 200, 4);
	start.play_wait();
	buzzer.play_wait();
}
```

A note is a letter from A to G and the number of the octave. C4 is the C in the middle of a piano. The function returns `sound@`, a handle to a sound, and the variables in main are handles too. How handles work comes in the next chapter. For now, copy them as they are.

In a real game, you would later replace these tones by recorded sounds. Everything else in the program can stay the same.

### Sound Properties

You can change a sound even while it is playing:

* `volume` is 0 for the full volume and gets quieter with negative numbers. The unit is the decibel: -10 is clearly quieter, -30 is very quiet, and -100 can't be heard.
* `pan` is the direction: -100 is left, 0 the middle, 100 right.
* `pitch` is the speed and with it the height of the sound in percent: 100 is normal, 200 is twice as fast.

This is how you tell the player where things are. In the next program, a beacon stands somewhere on a line. Walk with the arrow keys until it is in the middle and as loud as possible, then press space.

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Find the Beacon");
	tone_synth synth;
	synth.note_ms("A4", 100);
	sound@ beacon = synth.write_wave_sound();

	int player = 10;
	int target = random(0, 20);
	timer beep_timer;
	speak("Find the beacon with the left and right arrow keys, then press space.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT) and player > 0) player--;
		if (key_pressed(KEY_RIGHT) and player < 20) player++;
		if (key_pressed(KEY_SPACE)) {
			if (player == target) {
				speak("You found it!");
				wait(2000);
				break;
			}
			speak("Not here.");
		}
		if (beep_timer.elapsed >= 500) {
			beep_timer.restart();
			int distance = target - player; // Negative if the beacon is on the left.
			beacon.pan = clamp(distance * 10, -100, 100);
			beacon.volume = -abs(distance);
			beacon.play();
		}
	}
}
```

`clamp` keeps a number between two limits. `distance * 10` could become 200, but a pan of more than 100 makes no sense.

This is a complete, if tiny, audio game. Before you go on, change it: let the pitch rise as the player comes closer, or count the steps, or make a new beacon appear when one was found.

### The Sound Pool for Positioned Audio

In larger games with many sounds, you don't have to calculate volume and pan yourself. The include `sound_pool.nvgt` contains a class that manages many sounds at once, places them on a line, a plane or in space, and frees them when they have finished. You tell it where the player is and where the sound is:

```NVGT
#include "sound_pool.nvgt"

sound_pool pool;

void main() {
	show_window("Sound Pool");
	int player = 0;
	// Arguments: file, position of the listener, position of the sound, looping.
	int river = pool.play_1d("sounds/river.ogg", player, 10, true);
	if (river < 0) alert("Error", "sounds/river.ogg can't be played.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) player--;
		if (key_pressed(KEY_RIGHT)) player++;
		pool.update_listener_1d(player);
	}
	pool.destroy_all();
}
```

`play_1d` returns a number, the slot, with which you can refer to this sound later, for example in `pool.destroy_sound(river)`. The Audio and 3D Spatialization Tutorial goes deeper into this.

## Classes

Suppose your game has an enemy. You need its name, its health and its position, so you create three variables. With a second enemy you need three more, and with twenty enemies you need arrays and must keep them in order. What you really want is a type `enemy` that contains everything that belongs to one enemy. A class lets you define such a type.

### Defining a Simple Class

```NVGT
class enemy {
	string name = "Rat";
	int health = 10;
}

void main() {
	enemy first;
	enemy second;
	second.name = "Bat";
	second.health = 5;
	alert("Enemies", first.name + " has " + first.health + ", " + second.name + " has " + second.health + ".");
}
```

The class is the building plan. It is declared outside of functions and doesn't create anything by itself. `enemy first;` creates an object according to the plan. Each object has its own copy of the variables, which are called properties. You reach them with the name of the object, a period, and the name of the property.

### Methods

A class can also contain functions, called methods. Inside a method, you use the properties directly, and they are those of the object on which the method was called:

```NVGT
class enemy {
	string name = "Rat";
	int health = 10;

	void hurt(int amount) {
		health -= amount;
		if (health < 0) health = 0;
	}

	bool is_alive() {
		return health > 0;
	}
}

void main() {
	enemy rat;
	rat.hurt(4);
	alert(rat.name, "Health: " + rat.health); // 6
	rat.hurt(30);
	if (!rat.is_alive()) alert(rat.name, "Defeated!");
}
```

The advantage is that the rule "health is never negative" is now written in one place. Whoever hurts an enemy doesn't have to think of it.

### Constructors

It would be nice to say what kind of enemy we want when we create it. For this, a class can have a constructor. It is a method with the name of the class and without a return type, and it is called when an object is created:

```NVGT
class enemy {
	string name;
	int health;

	enemy(string enemy_name, int start_health) {
		name = enemy_name;
		health = start_health;
	}
}

void main() {
	enemy rat("Rat", 10);
	enemy dragon("Dragon", 500);
	alert("Watch out", "The " + dragon.name + " has " + dragon.health + " health points.");
}
```

As soon as you write a constructor with parameters, `enemy e;` without arguments no longer works. If you want both, write a second constructor without parameters: `enemy() {}`.

There is also a counterpart, the destructor, which is called when an object is destroyed. You will rarely need it.

### The this Keyword

Inside a method, `this` means the object itself. You need it when a parameter has the same name as a property:

```NVGT
class enemy {
	string name;

	enemy(string name) {
		this.name = name; // The property gets the value of the parameter.
	}
}

void main() {
	enemy rat("Rat");
	alert("Name", rat.name);
}
```

### Handles

When you write `enemy b = a;`, b becomes a copy. (If the class only has a constructor with parameters, NVGT reports "No default constructor" here, and you need to add one without.) From then on there are two enemies, and hurting one doesn't affect the other. Sometimes you want something else: a second name for the same object. That is a handle, written with an `@` after the type.

You can think of an object as a house, and of a handle as a piece of paper with its address. Several people can have the same address on their papers. Whoever goes there and paints the door green changes it for all of them, because there is only one house.

```NVGT
class enemy {
	string name;
	int health = 10;
	enemy(string name) { this.name = name; }
}

void hurt(enemy@ target) {
	target.health -= 3; // Changes the original, not a copy.
}

void main() {
	enemy rat("Rat");
	enemy bat("Bat");
	enemy@ current = rat; // A handle to the rat.
	hurt(current);
	alert("Rat", rat.health); // 7
	@current = bat; // Now the handle refers to the bat.
	hurt(current);
	alert("Bat", bat.health); // 7
}
```

With `@current = bat;` you change what the handle refers to, as if you wrote another address on the paper. Without the `@`, `current = bat;` would copy the bat's properties into the rat. Forgetting the `@` is a common mistake.

A handle can also refer to nothing. The word for that is `null`:

```NVGT
class enemy {
	int health = 10;
}

void main() {
	enemy@ target; // Refers to nothing yet.
	if (target is null) alert("Target", "There is no target.");
	@target = enemy(); // Create a new enemy and refer to it.
	if (target !is null) alert("Target", target.health);
	@target = null; // Forget it again.
}
```

If you use a property or method of a handle that is null, the program stops with "Null pointer access". So if a handle might be null, test it first.

You never have to destroy an object yourself. When no variable and no handle refers to it any longer, it disappears. Numbers and strings can't have handles.

### Arrays of Objects

Arrays and classes together make it possible to have any number of enemies. It is best to store handles, because then you can take an element out of the array, pass it on, and still work with the same object:

```NVGT
class enemy {
	string name;
	int health;
	enemy(string name, int health) {
		this.name = name;
		this.health = health;
	}
}

void main() {
	enemy@[] enemies;
	enemies.insert_last(enemy("Rat", 10));
	enemies.insert_last(enemy("Bat", 5));
	enemies.insert_last(enemy("Troll", 80));

	// An explosion hurts them all.
	foreach (enemy@ e : enemies) e.health -= 10;

	// Remove the dead ones.
	for (int i = enemies.length() - 1; i >= 0; i--) {
		if (enemies[i].health <= 0) enemies.remove_at(i);
	}
	alert("Survivors", enemies.length() + ": " + enemies[0].name);
}
```

Why does the second loop run backwards? When you remove an element, all elements after it move forward by one place. Running forwards, the loop would jump over the one that follows. Running backwards, only elements move that have already been checked. Remember this pattern, because every game with enemies needs it.

### Inheritance

Often there are several kinds of something that have a lot in common. All enemies have health and can be hurt, but a rat bites while a wizard casts spells. Instead of writing everything twice, you write a general class and derive special ones from it:

```NVGT
class enemy {
	string name;
	int health;

	enemy(string name, int health) {
		this.name = name;
		this.health = health;
	}

	string attack() {
		return "The " + name + " stares at you.";
	}
}

class rat : enemy {
	rat() {
		super("rat", 10); // Calls the constructor of enemy.
	}

	string attack() override {
		return "The rat bites!";
	}
}

class wizard : enemy {
	int mana = 20;

	wizard() {
		super("wizard", 50);
	}

	string attack() override {
		if (mana < 10) return enemy::attack(); // The version of the general class.
		mana -= 10;
		return "The wizard throws a fireball!";
	}
}

void main() {
	enemy@[] enemies;
	enemies.insert_last(rat());
	enemies.insert_last(wizard());
	for (int round = 1; round <= 3; round++) {
		string text = "";
		foreach (enemy@ e : enemies) text += e.attack() + " ";
		alert("Round " + round, text);
	}
}
```

`class rat : enemy` means: a rat is an enemy. It has everything that an enemy has. By writing `attack` again, the rat replaces the general version. The word `override` isn't necessary, but NVGT then checks that there really is something to replace, and tells you if you mistyped the name.

The best part is in main. The array holds handles to enemies of all kinds, and the loop calls `attack` without knowing which kind it has. Each object does the right thing by itself. If you invent a third kind of enemy tomorrow, this loop stays as it is.

Use inheritance when you can say "is a": a wizard is an enemy. A player isn't a sword, but has one, so the sword is a property of the player and not a base class.

Always keep such objects in handles. `enemy e = wizard();`, without the `@`, would try to copy the wizard into a new, ordinary enemy. In this program it is an error, because enemy has no constructor without parameters. In a class that has one, you would get an enemy with the health of the wizard that has forgotten how to throw fireballs.

### Interfaces

A door, a monster and a wooden crate have little in common, but all of them can be hit. A base class for such different things would be strange. An interface only says which methods something must have, and nothing about how they work:

```NVGT
interface hittable {
	string hit(int strength);
}

class door : hittable {
	string hit(int strength) {
		return strength > 50 ? "The door bursts open!" : "The door doesn't care.";
	}
}

class rat : hittable {
	string hit(int strength) {
		return "Squeak!";
	}
}

void main() {
	hittable@[] things = {door(), rat()};
	foreach (hittable@ thing : things) alert("Smash", thing.hit(20));
}
```

If a class names an interface but lacks one of its methods, the program doesn't start, and the message says what is missing. A class can have one base class, but as many interfaces as you like, separated by commas.

Classes can do more, such as private members, and operators for your own types. Object Oriented Programming for Games shows how to use all of this in a game that grows step by step. You can also write complete games without it.

## Datastreams and Files

Everything a program stores in variables is lost when it ends. To remember a high score, it has to write it to a file.

### Reading and Writing Files

The simplest way uses two functions that write and read a whole file at once:

```NVGT
void main() {
	int starts = 0;
	if (file_exists("starts.txt")) starts = parse_int(file_get_contents("starts.txt"));
	starts++;
	if (!file_put_contents("starts.txt", starts)) {
		alert("Error", "The file can't be written.");
	}
	alert("Counter", "This program was started " + starts + " times.");
}
```

`file_put_contents` replaces the file if it exists, and creates it otherwise. With `true` as a third argument, it adds to the end instead. It returns false if something went wrong.

A file name without a folder means the folder of the script or program. That is fine while you are learning. Finished games may be installed in a place where they aren't allowed to write, so they should store their files in the folder that the function `DIRECTORY_PREFERENCES("Your Name", "Your Game")` returns.

### Checking if Files and Directories Exist

* `file_exists("scores.txt")` tells whether a file exists.
* `directory_exists("levels")` does the same for a folder.
* `directory_create("levels")` creates a folder.
* `file_delete("scores.txt")` deletes a file. There is no way back, and no question is asked.

### Reading a File Line by Line

Levels, word lists and questions for a quiz are often kept in text files with one entry per line. Reading them is easy with `split`:

```NVGT
void main() {
	file_put_contents("words.txt", "lamp\nsword\nrope");
	string[]@ words = file_get_contents("words.txt").split("\r\n", false);
	alert("Words", "There are " + words.length() + " words. One of them is " + words[random(0, words.length() - 1)] + ".");
}
```

The `false` means that each of the characters in `"\r\n"` ends a line on its own. This way it doesn't matter whether the file was written on Windows, where lines end with both, or on another system, where they end with `\n` alone.

### A Practical Save System Example

To save several values, put them into a dictionary. Its method `serialize` turns the whole dictionary into a string that can be written to a file, and the function `deserialize` turns it back:

```NVGT
bool save_game(string filename, string name, int level, int health) {
	dictionary data;
	data["name"] = name;
	data["level"] = level;
	data["health"] = health;
	return file_put_contents(filename, data.serialize());
}

bool load_game(string filename, string &out name, int &out level, int &out health) {
	name = "";
	level = 1;
	health = 100;
	if (!file_exists(filename)) return false;
	dictionary@ data = deserialize(file_get_contents(filename));
	return data.get("name", name) and data.get("level", level) and data.get("health", health);
}

void main() {
	if (!save_game("save.dat", "Ann", 3, 75)) alert("Error", "The game can't be saved.");
	string name;
	int level, health;
	if (load_game("save.dat", name, level, health)) {
		alert("Welcome back", name + ", you are in level " + level + " with " + health + " health.");
	}
}
```

If the file is damaged, the dictionary is empty, `get` returns false, and so does load_game. Always write loading functions so that they survive a missing or broken file. The Serialization Tutorial shows how to save whole objects and how to protect files from being edited.

### Binary Data with Datastreams

For full control over what is written, there is the class `file`. It is a datastream, which is an object that you can read from and write to piece by piece:

```NVGT
void main() {
	file f;
	if (!f.open("numbers.dat", "wb")) return; // Write, binary.
	f.write_int(42);
	f.write_float(2.5f);
	f.close();

	if (!f.open("numbers.dat", "rb")) return; // Read, binary.
	int number = f.read_int();
	float fraction = f.read_float();
	f.close();
	alert("Read", number + " and " + fraction);
}
```

What you read must have the same types in the same order as what you wrote.

## Finding Errors

You know the errors that prevent a program from starting. Here is how to deal with the other two kinds.

### Exceptions

If something impossible happens while the program runs, such as a division by zero, an index that doesn't exist, or a handle that is null, NVGT stops the program and shows a message. It contains the kind of error, the line where it happened, and the list of functions that were being called at that moment. Read it from the first line on. The first place in your own code is the most likely one.

If you expect that a certain piece of code may fail, you can catch the exception. The program then goes on in the `catch` block:

```NVGT
void main() {
	int[] numbers = {1, 2, 3};
	try {
		alert("Number", numbers[10]);
	} catch {
		alert("Something went wrong", get_exception_info()); // Index out of bounds
	}
}
```

Don't use this to hide errors. It is almost always better to test the index first.

### Programs That Do the Wrong Thing

The hardest errors are those without a message. The key is to find out where reality first differs from what you expect. Let the program tell you what it is doing: add an `alert` that shows the variables in question. In a running game loop, an alert would disturb too much. Use the console instead. Put `#pragma console` at the top of the script, and start it from a command line:

```NVGT
#pragma console

void main() {
	int health = 100;
	for (int hit = 1; hit <= 3; hit++) {
		health -= hit * 10;
		println("After hit " + hit + " the health is " + health);
	}
}
```

`println` writes one line. Remove these lines when you have found the error.

Two more pieces of advice. Test after every small change, so that you always know which change caused a problem. And explain the code to somebody, line by line. It works even if nobody is there.

## Several Script Files

When a script reaches several hundred lines, it is time to divide it. `#include` works with your own files too. Suppose this is the file dice.nvgt:

```NVGT
int roll(int sides = 6) {
	return random(1, sides);
}
```

Then the main script can use it:

```
#include "dice.nvgt"

void main() {
	alert("Dice", roll() + roll());
}
```

There may be only one function main, and you run the file that contains it. A common division is one file for each important class, and one for the menus.

## Planning a Game

Before you write a larger program, write down in normal sentences what the game does. This takes half an hour and saves days. Answer these questions:

* What does the player hear, and what can the player do?
* How is the game won or lost?
* What gets harder over time?
* Which sounds are needed?

Then find the nouns and the verbs. The nouns, such as player, coin and score, often become classes and variables. The verbs, such as fall, catch and lose, often become methods and functions.

Then build the smallest version that can be played, and nothing else. No menu, no story, no high score. If it is fun, add the rest step by step. If it isn't, you have only lost an evening. Many games were never finished because their authors began with the title screen of a huge role-playing game. Start small.

## Putting It All Together: A Complete Playable Mini-Game

Our game is called Coin Rain. Here is the plan:

* The player stands in a field that is 11 steps wide, and moves left and right with the arrow keys.
* Things fall from the sky. They beep at every step of their fall. The pan tells where they are, seen from the player. The pitch goes down as they come closer to the ground.
* Coins have a high, clear sound. The player must be exactly below them when they land, and gets a point for each. A missed coin costs a life.
* Rocks have a low, rough sound. They cost a life if the player stands below them. Otherwise nothing happens.
* The player has three lives. With every caught coin, everything becomes a little faster.
* The best score is stored in a file.

The nouns give us the classes: a general `falling_item`, from which `coin` and `rock` are derived, and `game`, which contains everything that belongs to one round. The game needs no sound files, since it uses the function `make_tune` from above.

This is the whole program. Save it as coin_rain.nvgt and play it, preferably with headphones. The explanation follows below.

```NVGT
#include "speech.nvgt"

const int FIELD_WIDTH = 11;
const int START_HEIGHT = 8; // How many steps an item falls.
const int WALK_TIME = 120; // Milliseconds between two steps of the player.
const string SCORE_FILE = "coin_rain_score.txt";

// Creates a sound from notes, separated by spaces, each lasting the given milliseconds.
sound@ make_tune(string notes, int note_length, int waveform = 3) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -10;
	string[]@ list = notes.split(" ");
	foreach (string note : list) {
		synth.note_ms(note, note_length);
		synth.rest_ms(note_length);
	}
	return synth.write_wave_sound();
}

// Anything that falls from the sky.
class falling_item {
	int position;
	int height = START_HEIGHT;
	int fall_time; // Milliseconds for each step of the fall.
	timer fall_timer;
	sound@ noise;

	falling_item(int position, int fall_time, sound@ noise) {
		this.position = position;
		this.fall_time = fall_time;
		@this.noise = noise;
	}

	// Beeps from the direction of the item, as heard by a player at the given position.
	void beep(int listener) {
		if (noise is null) return;
		noise.stop();
		noise.pan = clamp((position - listener) * 20, -100, 100);
		noise.pitch = 100 + height * 10;
		noise.play();
	}

	// Lets the item fall if it is time. Returns true when it has reached the ground.
	bool update(int listener) {
		if (fall_timer.elapsed < fall_time) return false;
		fall_timer.restart();
		height--;
		if (height <= 0) return true;
		beep(listener);
		return false;
	}

	// What happens when the item lands on the player, or next to them.
	void hit(game@ g) {}
	void miss(game@ g) {}
}

class coin : falling_item {
	coin(int position, int fall_time) {
		super(position, fall_time, make_tune("E5", 70));
	}
	void hit(game@ g) override { g.add_point(); }
	void miss(game@ g) override { g.lose_life("Missed!"); }
}

class rock : falling_item {
	rock(int position, int fall_time) {
		super(position, fall_time, make_tune("C3", 90, 4));
	}
	void hit(game@ g) override { g.lose_life("Ouch, a rock!"); }
}

// One round of the game, from the first coin to the last life.
class game {
	int player = FIELD_WIDTH / 2;
	int score = 0;
	int lives = 3;
	int fall_time = 450;
	int spawn_time = 3500; // Milliseconds until the next item appears.
	falling_item@[] items;
	timer spawn_timer;
	timer walk_timer;
	sound@ catch_sound = make_tune("C6 G6", 60);
	sound@ hurt_sound = make_tune("G3 C3", 120, 2);
	sound@ step_sound = make_tune("C4", 15, 1);
	sound@ wall_sound = make_tune("C2", 60, 2);

	void run() {
		add_item();
		while (lives > 0) {
			wait(5);
			if (key_pressed(KEY_ESCAPE)) return;
			if (key_pressed(KEY_P)) pause();
			if (key_pressed(KEY_S)) speak(score + " points, " + lives + " lives");
			move_player();
			if (spawn_timer.elapsed >= spawn_time) add_item();
			update_items();
		}
	}

	void move_player() {
		if (walk_timer.elapsed < WALK_TIME) return;
		int direction = 0;
		if (key_down(KEY_LEFT)) direction = -1;
		else if (key_down(KEY_RIGHT)) direction = 1;
		if (direction == 0) return;
		walk_timer.restart();
		if (player + direction < 0 or player + direction >= FIELD_WIDTH) {
			play(wall_sound);
			return;
		}
		player += direction;
		play(step_sound);
	}

	void add_item() {
		spawn_timer.restart();
		int position = random(0, FIELD_WIDTH - 1);
		falling_item@ item;
		if (random(1, 100) <= 70) @item = coin(position, fall_time);
		else @item = rock(position, fall_time);
		items.insert_last(item);
		item.beep(player);
	}

	void update_items() {
		for (int i = items.length() - 1; i >= 0; i--) {
			falling_item@ item = items[i];
			if (!item.update(player)) continue; // Still in the air.
			items.remove_at(i);
			if (item.position == player) item.hit(this);
			else item.miss(this);
		}
	}

	void add_point() {
		score++;
		play(catch_sound);
		if (fall_time > 150) fall_time -= 10;
		if (spawn_time > 900) spawn_time -= 100;
	}

	void lose_life(string reason) {
		lives--;
		play(hurt_sound);
		speak(reason + " " + lives + (lives == 1 ? " life" : " lives") + " left.");
	}

	void play(sound@ s) {
		if (s is null) return;
		s.stop();
		s.play();
	}

	void pause() {
		speak("Paused. Press P to continue.");
		do {
			wait(5);
		} while (!key_pressed(KEY_P));
		speak("Go on!");
	}
}

int load_high_score() {
	if (!file_exists(SCORE_FILE)) return 0;
	return parse_int(file_get_contents(SCORE_FILE));
}

void main() {
	show_window("Coin Rain");
	int high_score = load_high_score();
	string help = "Move with the left and right arrow keys. Stand under the coins, which sound high, and avoid the rocks, which sound low. "
		"The lower the pitch, the closer they are to the ground. Press S for your score and P to pause. ";
	string prompt = "Press enter to play, H for help, or escape to quit.";
	speak("Coin Rain. The best score is " + high_score + ". " + prompt);
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
		if (key_pressed(KEY_H)) speak(help + prompt);
		if (key_pressed(KEY_RETURN)) {
			speak("Go!");
			game g;
			g.run();
			string text = "Game over. You have " + g.score + (g.score == 1 ? " point. " : " points. ");
			if (g.score > high_score) {
				high_score = g.score;
				file_put_contents(SCORE_FILE, high_score);
				text += "That is a new record! ";
			}
			speak(text + prompt);
		}
	}
}
```

### How It Works

Start reading in main. It is only a menu: a loop that waits for a key. When enter is pressed, `game g;` creates a new game object, and with it a new score, new lives and an empty list of items. This is a great advantage of putting everything into a class. If the score and the lives were global variables, we would have to set each of them back before every round, and one of them would surely be forgotten.

`g.run()` is the game loop. It looks at the keys, moves the player, adds a new item when it is time, and lets the items fall. When the lives are used up, or escape is pressed, the function ends and we are back in main.

Every item has its own timer and knows how fast it falls. `update` returns true when it has landed, and only then the game asks whether the player is there. It doesn't ask what kind of item it is. It just calls `hit` or `miss`, and the coin and the rock each know what to do. The rock has no `miss`, so the empty one from `falling_item` is used.

The items need access to the game to change the score, so the game passes itself along: `item.hit(this)`.

`stop` is called before `play` so that a sound begins again from the start if it is still playing.

The pause doesn't stop the timers. After a pause, an item whose time has come falls by one step, and then everything continues normally. For this game that is good enough. If it bothers you, look up the methods `pause` and `resume` of the timer.

### Ideas for Extending It

You learn the most by changing a program that works. From easy to hard:

1. Change the constants and the starting values until the game feels right to you.
2. Replace the tones by real sounds. Load them with `sound` and `load`, and keep in mind that `load` can fail.
3. Add a heart that gives back a life. You need a new class derived from falling_item, a method in game, and one more line in `add_item`.
4. Announce every tenth point.
5. Store the ten best scores with names. You need an array, or a small class for an entry, and a loop that writes one line for each.
6. Give the player a shield that destroys the next rock, and can be used once per game.

## Conclusion

You now know the tools that every game is made of: variables, conditions, loops, functions, arrays, classes, the game loop, timers and sounds. The rest is practice, and looking things up.

These pages are good next steps:

* Exercises with Solutions has about forty small tasks in the order of these chapters. Solve a few of them after each chapter, or now.
* The Language Quick Reference shows every element of the language with a tiny example, for the moments when you have forgotten how something is written.
* Object Oriented Programming for Games continues where the chapter about classes ends.
* Game Programming in Practice, in the section Projects and Distribution, develops three larger games step by step, with menus and enemies.
* The Audio and 3D Spatialization Tutorial shows how to build a world of sound around the player.
* The User Interface and Accessibility Tutorial covers menus and forms.
* The AngelScript Language Reference explains every feature of the language, including those that this course only mentioned.
* Memory Management Information explains handles and references in depth.
* Compiling your project for distribution describes how to give your game to others.

And when you are stuck, ask. The NVGT community has helped many beginners, and a question with the script, the error message and what you have tried so far usually gets a good answer.

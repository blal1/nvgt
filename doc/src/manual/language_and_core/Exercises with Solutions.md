# Exercises with Solutions

You learn to program by programming. This page has 45 exercises in the order of the Game Development Tutorial, so you can solve a few after each chapter. The first ones take a minute, the last ones an evening.

Each chapter first lists its exercises, each with a hint, and then the solutions under a heading of their own. This way you don't hear a solution before you have tried. The numbers match: the answer to Exercise 12 is called Solution 12, so you can jump to it by searching.

## How to Work With This Page

Most programs here write text to the console instead of opening message boxes. They begin with the line `#pragma console` and use `println`, which writes its arguments followed by a new line. Start them from a terminal, for example with `nvgt exercise.nvgt`, and read the result there. This has two advantages: you can read the output again as often as you like, and you don't need to close a box after each line.

Because these programs don't ask questions, the values that a player would type are stored in variables at the beginning. Change them and run the program again. If you prefer message boxes, replace `println(text)` with `alert("Result", text)`, and `int age = 12;` with `int age = parse_int(input_box("Age", "How old are you?"));`.

Some advice before you begin:

* Try each exercise for at least ten minutes before you look at the solution. A wrong attempt teaches you more than a right answer that you only read.
* Write a small part, run it, then write the next part.
* Your program can differ from the solution and still be right. What counts is that it gives correct results, also for unusual values. Try 0, negative numbers and empty texts.
* If you had to look, close the page and write the solution again from memory.

## First Steps

**Exercise 1: Three lines.** Write a program that prints your name, the kind of game you would like to make, and the sentence "Let's begin!", each on its own line.

Hint: you need `println` three times.

**Exercise 2: Repair it.** This program has three mistakes. Find them by reading, before you let NVGT find them:

```
#pragma console

void Main() {
	println("The door creaks open.")
	println("You step inside.);
}
```

Hint: look at the capital letters, at the ends of the lines, and at the quotes.

### Solutions: First Steps

**Solution 1.**

```NVGT
#pragma console

void main() {
	println("Ada");
	println("A game about a haunted lighthouse");
	println("Let's begin!");
}
```

The apostrophe in the last line causes no trouble, because the text is between double quotes.

**Solution 2.**

```NVGT
#pragma console

void main() {
	println("The door creaks open.");
	println("You step inside.");
}
```

The function must be called main with a small m, since NVGT looks for exactly this name. The first `println` lacked its semicolon. In the second one the closing quote was missing, so the text would have swallowed the rest of the line.

## Variables and Calculations

**Exercise 3: Playing time.** A variable contains the number of seconds that somebody has played, for example 7384. Print the time as hours, minutes and seconds.

Hint: an hour has 3600 seconds. Dividing integers gives the whole hours, and `%` gives what is left over.

**Exercise 4: Average.** Three rounds gave 10, 15 and 12 points. Print the average, with its fraction.

Hint: what happens if you divide an integer by an integer?

**Exercise 5: Exchange.** Two variables contain the weapons in the left and the right hand. Exchange them, so that each contains what was in the other.

Hint: if you write `left = right;`, the old value of left is lost. Where could you keep it for a moment?

**Exercise 6: Percent.** A monster has 45 of its 180 health points left. Print how many percent this is, as a whole number. Use only integers.

Hint: the order of the calculation matters. `45 / 180` is 0.

### Solutions: Variables and Calculations

**Solution 3.**

```NVGT
#pragma console

void main() {
	int total = 7384;
	int hours = total / 3600;
	int minutes = total % 3600 / 60;
	int seconds = total % 60;
	println(hours + " hours, " + minutes + " minutes, " + seconds + " seconds");
}
```

This prints "2 hours, 3 minutes, 4 seconds". `total % 3600` removes the full hours. What remains is divided by 60 to get the minutes. `%` and `/` have the same rank and are applied from left to right, so no parentheses are needed.

**Solution 4.**

```NVGT
#pragma console

void main() {
	int first = 10, second = 15, third = 12;
	double average = (first + second + third) / 3.0;
	println("Average: " + round(average, 2)); // 12.33
}
```

The parentheses are necessary, because otherwise only the third number would be divided. The 3.0 makes NVGT calculate with fractions. With a plain 3, the result would be 12.

**Solution 5.**

```NVGT
#pragma console

void main() {
	string left = "sword";
	string right = "torch";
	string spare = left;
	left = right;
	right = spare;
	println("Left: " + left + ", right: " + right); // Left: torch, right: sword
}
```

It is the same as with real hands: to exchange two things, you have to put one of them down first. You will need this pattern often, for example to sort things.

**Solution 6.**

```NVGT
#pragma console

void main() {
	int health = 45;
	int max_health = 180;
	int percent = health * 100 / max_health;
	println(percent + " percent"); // 25 percent
}
```

First multiply, then divide. `health / max_health * 100` would be 0 times 100.

## Strings

**Exercise 7: Initials.** From a first name and a last name, make the initials in capital letters, separated by periods. "ada" and "lovelace" become "A.L.".

Hint: `text[0]` is the first character of a text, and `upper()` gives capital letters.

**Exercise 8: Understand the player.** Someone was asked a question and typed "  YES ". Write a program that recognizes this as yes. Also accept the single letter y.

Hint: clean the answer up first, and compare afterwards. See `trim_whitespace` and `lower`.

**Exercise 9: Palindrome.** Find out whether a word is the same when it is read backwards, such as "level". Capital letters shouldn't matter.

Hint: strings have a method `reverse()`.

### Solutions: Strings

**Solution 7.**

```NVGT
#pragma console

void main() {
	string first = "ada";
	string last = "lovelace";
	string initials = first[0].upper() + "." + last[0].upper() + ".";
	println(initials); // A.L.
}
```

`first[0]` is itself a string, so you can call a method on it right away. If one of the names were empty, the program would stop with "Out of range", because there is no first character. For names typed by a player you would test `is_empty()` before.

**Solution 8.**

```NVGT
#pragma console

void main() {
	string answer = "  YES ";
	string clean = answer.trim_whitespace().lower();
	if (clean == "yes" or clean == "y") println("Here we go!");
	else println("Maybe later.");
}
```

The methods are carried out from left to right: first the spaces are removed, then the result is turned into small letters. Note that both comparisons are written out in full. `clean == "yes" or "y"` isn't allowed.

**Solution 9.**

```NVGT
#pragma console

void main() {
	string word = "Level";
	string small = word.lower();
	if (small == small.reverse()) println(word + " is a palindrome.");
	else println(word + " is not a palindrome.");
}
```

Without the conversion to small letters, "Level" would be compared with "leveL".

## Conditions

**Exercise 10: How far?** A monster is a certain number of steps away. Print "right next to you" for 0 or 1 steps, "close" for up to 5, "in the distance" for up to 20, and "out of earshot" for everything beyond.

Hint: a chain of `if` and `else if`, beginning with the smallest distance.

**Exercise 11: The gate.** A gate opens for those who have the key, or who know the password and have at least 50 gold for the guard. Nobody gets through while the alarm is ringing. Print whether the gate opens.

Hint: use `and`, `or` and `not`, with parentheses.

**Exercise 12: Leap year.** A year is a leap year if it can be divided by 4. But years that can be divided by 100 are none, unless they can also be divided by 400. Test your program with 2023, 2024, 1900 and 2000.

Hint: `year % 4 == 0` means that the year can be divided by 4.

**Exercise 13: Six sides.** Roll a die, and use `switch` to print a comment: "Bad luck." for 1, "Not much." for 2 and 3, "Good." for 4 and 5, and "Excellent!" for 6.

Hint: two cases can share their statements.

### Solutions: Conditions

**Solution 10.**

```NVGT
#pragma console

void main() {
	int distance = 4;
	string text;
	if (distance <= 1) text = "right next to you";
	else if (distance <= 5) text = "close";
	else if (distance <= 20) text = "in the distance";
	else text = "out of earshot";
	println("The monster is " + text + ".");
}
```

When the second condition is tested, you already know that the distance is greater than 1. So there is no need for `distance > 1 and distance <= 5`.

**Solution 11.**

```NVGT
#pragma console

void main() {
	bool has_key = false;
	bool knows_password = true;
	int gold = 60;
	bool alarm = false;
	if (not alarm and (has_key or (knows_password and gold >= 50))) println("The gate opens.");
	else println("The gate stays shut.");
}
```

Read it from the outside to the inside: no alarm, and one of the two ways to get in. The inner parentheses aren't strictly necessary, since `and` comes before `or`, but they help the reader. The outer ones are necessary. Without them, somebody with a password and gold would get in during the alarm.

**Solution 12.**

```NVGT
#pragma console

bool is_leap_year(int year) {
	return year % 400 == 0 or (year % 4 == 0 and year % 100 != 0);
}

void main() {
	println("2023: " + is_leap_year(2023)); // false
	println("2024: " + is_leap_year(2024)); // true
	println("1900: " + is_leap_year(1900)); // false
	println("2000: " + is_leap_year(2000)); // true
}
```

If you haven't read the chapter about functions yet, you probably wrote an `if` and changed the year three times. With a function, all four tests fit into one program. NVGT has such a function already, by the way: `datetime_is_leap_year`. Rewriting something that exists is still a good exercise.

**Solution 13.**

```NVGT
#pragma console

void main() {
	int roll = random(1, 6);
	print(roll + ": ");
	switch (roll) {
		case 1:
			println("Bad luck.");
			break;
		case 2:
		case 3:
			println("Not much.");
			break;
		case 4:
		case 5:
			println("Good.");
			break;
		case 6:
			println("Excellent!");
			break;
	}
}
```

Case 2 has no statement and no `break`, so the program goes on into case 3. `print` is like `println`, but doesn't begin a new line afterwards.

## Loops

**Exercise 14: Countdown.** Print the numbers from 50 down to 0 in steps of 10, and then "Launch!".

Hint: the third part of a `for` loop can be any change, not only `i++`.

**Exercise 15: Fizz and buzz.** Print the numbers from 1 to 20. Replace those that can be divided by 3 with "fizz", those that can be divided by 5 with "buzz", and those that can be divided by both with "fizzbuzz".

Hint: which of the three tests has to come first?

**Exercise 16: Level up.** Reaching level 2 takes 100 points. Each further level takes one and a half times as many as the one before, without the fraction. How many levels can a player with 2000 points climb, beginning at level 1?

Hint: you don't know the number of rounds in advance, so use `while`.

**Exercise 17: Coordinates.** Print all positions of a field that is 4 wide and 3 high, one row per line: "0,0 1,0 2,0 3,0" and so on.

Hint: a loop inside a loop. Which one is responsible for the rows?

**Exercise 18: The duel.** A knight has 30 health and a dragon 50. They take turns, and the knight begins. The knight takes 5 to 12 points from the dragon, the dragon 3 to 8 from the knight. Print each hit and who wins.

Hint: the dragon may only strike back if it is still alive. `break` helps.

**Exercise 19: The computer guesses.** Turn the guessing game around: a variable contains a secret number from 1 to 100, and the program has to find it. It may only ask whether its guess is too high or too low. How many guesses does it need at most?

Hint: remember the lowest and the highest number that are still possible, and always guess the middle.

### Solutions: Loops

**Solution 14.**

```NVGT
#pragma console

void main() {
	for (int i = 50; i >= 0; i -= 10) println(i);
	println("Launch!");
}
```

With `i > 0` as the condition, the 0 would be missing. Such mistakes by one are among the most common of all, so always check the first and the last round of a loop.

**Solution 15.**

```NVGT
#pragma console

void main() {
	for (int i = 1; i <= 20; i++) {
		if (i % 15 == 0) println("fizzbuzz");
		else if (i % 3 == 0) println("fizz");
		else if (i % 5 == 0) println("buzz");
		else println(i);
	}
}
```

The special case comes first. If the test for 3 were at the top, 15 would become "fizz", and the other conditions wouldn't be looked at any more. A number that can be divided by both 3 and 5 can be divided by 15.

**Solution 16.**

```NVGT
#pragma console

void main() {
	int points = 2000;
	int level = 1;
	int needed = 100;
	while (points >= needed) {
		points -= needed;
		level++;
		needed = int(needed * 1.5);
	}
	println("Level " + level + ", with " + points + " points left."); // Level 6, with 683 points left.
}
```

The levels cost 100, 150, 225, 337 and 505 points. The next one would cost 757, but only 683 are left. `int(...)` removes the fraction. NVGT would also do this without it, but writing it shows that you mean it.

**Solution 17.**

```NVGT
#pragma console

void main() {
	for (int y = 0; y < 3; y++) {
		string line;
		for (int x = 0; x < 4; x++) {
			if (x > 0) line += " ";
			line += x + "," + y;
		}
		println(line);
	}
}
```

The outer loop goes through the rows, and the inner one builds one row. `line` is declared inside of the outer loop, so each row starts with an empty text.

**Solution 18.**

```NVGT
#pragma console

void main() {
	int knight = 30;
	int dragon = 50;
	while (true) {
		int hit = random(5, 12);
		dragon -= hit;
		println("The knight strikes for " + hit + ".");
		if (dragon <= 0) {
			println("The knight wins with " + knight + " health left.");
			break;
		}
		hit = random(3, 8);
		knight -= hit;
		println("The dragon bites for " + hit + ".");
		if (knight <= 0) {
			println("The dragon wins with " + dragon + " health left.");
			break;
		}
	}
}
```

The loop has two ends, one in the middle and one at the end. That is why `while (true)` with `break` is clearer here than a condition at the top. Run it a few times. Is the fight fair? Exercise 22 will show you how to find out.

**Solution 19.**

```NVGT
#pragma console

void main() {
	int secret = 73;
	int lowest = 1;
	int highest = 100;
	int tries = 0;
	while (true) {
		int guess = (lowest + highest) / 2;
		tries++;
		if (guess == secret) {
			println("It is " + guess + ". I needed " + tries + " tries.");
			break;
		}
		if (guess < secret) {
			println(guess + " is too low.");
			lowest = guess + 1;
		} else {
			println(guess + " is too high.");
			highest = guess - 1;
		}
	}
}
```

Each answer removes half of the numbers, so the program never needs more than 7 tries for 100 numbers. For a million it would need 20. This method is called binary search, and it is the reason why computers find things so quickly in sorted lists.

## Functions

**Exercise 20: Stay inside.** Write a function `move_player` that receives a position, a direction (-1 or 1) and the width of the field, and returns the new position. The player can't leave the field, whose positions go from 0 to the width minus 1.

Hint: calculate the new position, then test it.

**Exercise 21: Prime numbers.** Write a function `is_prime` that tells whether a number can only be divided by 1 and itself. Print all prime numbers below 50. 1 isn't a prime number.

Hint: try all possible divisors from 2 on. As soon as one fits, you can return false.

**Exercise 22: Is it fair?** Turn the duel of Exercise 18 into a function that prints nothing and returns true if the knight wins. Let them fight 10000 times and print how many percent of the fights the knight has won. Then find out how much health the dragon may have if the knight should win three out of four fights.

Hint: this works with the solution of Exercise 18 almost unchanged. Where there was a `break`, there is now a `return`.

**Exercise 23: Two results.** Write a function that receives a number of coins in copper and returns gold and silver through `&out` parameters. 1 gold is 100 silver, 1 silver is 100 copper. The return value is what is left over in copper.

Hint: the parameters are written as `int &out gold`.

**Exercise 24: Digit sum.** Write a function that calculates the sum of the digits of a number by calling itself. For 4096 it is 19.

Hint: the last digit is `number % 10`, and `number / 10` is the number without it.

### Solutions: Functions

**Solution 20.**

```NVGT
#pragma console

int move_player(int position, int direction, int width) {
	int target = position + direction;
	if (target < 0 or target >= width) return position;
	return target;
}

void main() {
	println(move_player(3, 1, 10)); // 4
	println(move_player(0, -1, 10)); // 0
	println(move_player(9, 1, 10)); // 9
}
```

In a game, the caller compares the old and the new position. If they are equal, the player has hit the wall and should hear it. It is good to test such a function exactly at the borders, as here.

**Solution 21.**

```NVGT
#pragma console

bool is_prime(int number) {
	if (number < 2) return false;
	for (int divisor = 2; divisor * divisor <= number; divisor++) {
		if (number % divisor == 0) return false;
	}
	return true;
}

void main() {
	string line;
	for (int i = 1; i < 50; i++) {
		if (is_prime(i)) line += i + " ";
	}
	println(line); // 2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
}
```

A loop up to `number - 1` is right too, only slower. If a number has a divisor, then it has one whose square isn't greater than the number, so the search can stop there. `return true` stands after the loop: only when all divisors have failed do you know the answer. Beginners often write it into the loop as an `else`, and then the function gives up after the first test.

**Solution 22.**

```NVGT
#pragma console

bool knight_wins(int knight, int dragon) {
	while (true) {
		dragon -= random(5, 12);
		if (dragon <= 0) return true;
		knight -= random(3, 8);
		if (knight <= 0) return false;
	}
	return false; // Never reached, but NVGT wants to see it.
}

void main() {
	int fights = 10000;
	int wins = 0;
	for (int i = 0; i < fights; i++) {
		if (knight_wins(30, 50)) wins++;
	}
	println("The knight wins " + round(wins * 100.0 / fights, 1) + " percent of the fights.");
}
```

The knight wins about 52 percent of the fights, and the number differs a little each time. So with 50 health for the dragon the fight is fair. With 45 health, the knight wins about three out of four. Real game developers do the same: instead of guessing how strong a monster should be, they let the computer play a few thousand times. This is only possible because the function doesn't print or ask anything.

**Solution 23.**

```NVGT
#pragma console

int change_money(int copper, int &out gold, int &out silver) {
	gold = copper / 10000;
	silver = copper % 10000 / 100;
	return copper % 100;
}

void main() {
	int gold, silver;
	int copper = change_money(123456, gold, silver);
	println(gold + " gold, " + silver + " silver, " + copper + " copper"); // 12 gold, 34 silver, 56 copper
}
```

The variables `gold` and `silver` in main don't need a starting value, because the function fills them. They only have the same names as the parameters by chance.

**Solution 24.**

```NVGT
#pragma console

int digit_sum(int number) {
	if (number < 10) return number;
	return number % 10 + digit_sum(number / 10);
}

void main() {
	println(digit_sum(4096)); // 19
}
```

For 4096, the function calculates 6 plus the digit sum of 409, which is 9 plus that of 40, which is 0 plus that of 4. The last one is answered directly, and then all the additions are done on the way back.

## Enums

**Exercise 25: Turning.** Write an enum with the four directions north, east, south and west, and a function `turn` that receives a direction and a number of quarter turns to the right. Negative numbers mean turning left. Write a second function that returns the name of a direction as text.

Hint: the values of the enum are 0 to 3. After west comes north again, which is a case for `%`. But be careful: `-1 % 4` is -1.

### Solutions: Enums

**Solution 25.**

```NVGT
#pragma console

enum direction {
	NORTH,
	EAST,
	SOUTH,
	WEST
}

direction turn(direction from, int quarters) {
	int result = (from + quarters) % 4;
	if (result < 0) result += 4;
	return direction(result);
}

string direction_name(direction d) {
	string[] names = {"north", "east", "south", "west"};
	return names[d];
}

void main() {
	println(direction_name(turn(WEST, 1))); // north
	println(direction_name(turn(NORTH, -1))); // west
	println(direction_name(turn(EAST, 2))); // west
	println(direction_name(turn(SOUTH, -7))); // west
}
```

An enum value turns into a number by itself, but the way back must be written: `direction(result)`. The array of names replaces a `switch` with four cases. It only works because the names stand in the same order as the values of the enum.

## Arrays

**Exercise 26: Statistics.** An array contains the points of several rounds. Print the highest, the lowest and the average number.

Hint: begin with the first element as the highest and the lowest, and compare all others with it.

**Exercise 27: No doubles.** Write a function that receives an array of strings and returns a new one in which each text occurs only once, in the same order.

Hint: `find` returns -1 if something isn't in an array.

**Exercise 28: Dealing cards.** Create a deck with 32 cards: the values 7, 8, 9, 10, jack, queen, king and ace in the suits hearts, diamonds, spades and clubs. Shuffle it, and deal 5 cards to each of two players.

Hint: two loops create the deck, and arrays have a method `shuffle`. A dealt card must disappear from the deck.

**Exercise 29: The best five.** Write a function `add_score` that inserts a number into a sorted list of high scores, highest first. The list keeps at most 5 entries. The function returns the place from 1 to 5, or 0 if the score wasn't good enough.

Hint: go through the list until you find an entry that is lower than the new one.

**Exercise 30: A map with walls.** Describe a room as an array of strings, in which `#` is a wall and `.` is floor. Put a player into it, and carry out the commands in a string such as "rrddl", where the letters mean right, left, up and down. The player can't walk through walls. Print each step.

Hint: with the rows in an array, the square at column x and row y is `room[y][x]`.

### Solutions: Arrays

**Solution 26.**

```NVGT
#pragma console

void main() {
	int[] points = {120, 45, 300, 80};
	int highest = points[0];
	int lowest = points[0];
	int total = 0;
	foreach (int p : points) {
		if (p > highest) highest = p;
		if (p < lowest) lowest = p;
		total += p;
	}
	println("Highest " + highest + ", lowest " + lowest); // Highest 300, lowest 45
	println("Average " + double(total) / points.length()); // Average 136.25
}
```

Why not begin with 0? With only negative numbers, the highest would then be 0, which isn't in the list at all. An empty array would stop this program at `points[0]`, so test `is_empty()` first if that can happen.

**Solution 27.**

```NVGT
#pragma console

string[]@ without_doubles(string[]@ list) {
	string[] result;
	foreach (string entry : list) {
		if (result.find(entry) == -1) result.insert_last(entry);
	}
	return result;
}

void main() {
	string[] sounds = {"step", "door", "step", "wind", "door"};
	println(join(without_doubles(sounds), ", ")); // step, door, wind
}
```

The search isn't in the original list but in the result: an entry is new if it hasn't been taken over yet. The `@` signs pass the arrays along without copying them.

**Solution 28.**

```NVGT
#pragma console

string[]@ create_deck() {
	string[] suits = {"hearts", "diamonds", "spades", "clubs"};
	string[] values = {"7", "8", "9", "10", "jack", "queen", "king", "ace"};
	string[] deck;
	foreach (string suit : suits) {
		foreach (string value : values) deck.insert_last(value + " of " + suit);
	}
	return deck;
}

string[]@ deal(string[]@ deck, int amount) {
	string[] hand;
	for (int i = 0; i < amount; i++) {
		hand.insert_last(deck[-1]);
		deck.remove_last();
	}
	return hand;
}

void main() {
	string[]@ deck = create_deck();
	deck.shuffle();
	println("First player: " + join(deal(deck, 5), ", "));
	println("Second player: " + join(deal(deck, 5), ", "));
	println(deck.length() + " cards are left."); // 22 cards are left.
}
```

`deal` takes the cards from the end of the deck, because removing the last element is quick and no other element has to move. It changes the deck of the caller, which is what we want here, and possible because it receives a handle.

Drawing a random card without shuffling, with `random(0, 31)`, looks simpler, but then two players could receive the same card.

**Solution 29.**

```NVGT
#pragma console

int add_score(int[]@ scores, int score) {
	uint place = 0;
	while (place < scores.length() and scores[place] >= score) place++;
	if (place >= 5) return 0;
	scores.insert_at(place, score);
	if (scores.length() > 5) scores.remove_last();
	return place + 1;
}

void main() {
	int[] scores;
	int[] rounds = {50, 80, 20, 80, 60, 10, 70};
	foreach (int score : rounds) println(score + " points: place " + add_score(scores, score));
	foreach (int score : scores) print(score + " "); // 80 80 70 60 50
	println("");
}
```

The condition of the loop first tests whether the place exists, and only then looks at the element. In the other order, the program would stop with "Index out of bounds" at the end of the list. Because of `>=`, a new score is placed behind an older equal one, which is only fair.

**Solution 30.**

```NVGT
#pragma console

void main() {
	string[] room = {
		"######",
		"#....#",
		"#.##.#",
		"######"
	};
	int x = 1, y = 1;
	string commands = "rrddrrrdlu";
	for (uint i = 0; i < commands.length(); i++) {
		int new_x = x, new_y = y;
		if (commands[i] == "r") new_x++;
		else if (commands[i] == "l") new_x--;
		else if (commands[i] == "d") new_y++;
		else if (commands[i] == "u") new_y--;
		if (room[new_y][new_x] == "#") {
			println(commands[i] + ": Bump!");
			continue;
		}
		x = new_x;
		y = new_y;
		println(commands[i] + ": You are at " + x + ", " + y + ".");
	}
}
```

The program first calculates where the player wants to go, looks at that square, and moves only if it is free. As the room is surrounded by walls, the player can never leave the array, so no further test is needed. Many real audio games use exactly this idea. Replace the string of commands by the arrow keys and "Bump!" by a sound, and you have the beginning of a maze game.

## Dictionaries

**Exercise 31: Counting words.** Count how often each word occurs in a sentence, and print the words with their numbers.

Hint: the word is the key, and the number the value. What must happen when a word appears for the first time?

**Exercise 32: The backpack.** Write functions to put a number of things into a backpack and to take them out. An entry disappears when nothing is left. Taking out more than there is must fail.

Hint: `get` returns false if a key doesn't exist.

### Solutions: Dictionaries

**Solution 31.**

```NVGT
#pragma console

void main() {
	string sentence = "the wind and the sea and the night";
	dictionary counts;
	string[]@ words = sentence.split(" ");
	foreach (string word : words) {
		int count = 0;
		counts.get(word, count);
		counts[word] = count + 1;
	}
	string[]@ keys = counts.get_keys();
	keys.sort_ascending();
	foreach (string key : keys) println(key + ": " + int(counts[key]));
}
```

If the word isn't there yet, `get` returns false, and `count` keeps the value 0. So the first occurrence needs no special treatment here. The keys of a dictionary come in no particular order, and that is why they are sorted before they are printed.

**Solution 32.**

```NVGT
#pragma console

dictionary backpack;

int amount_of(string thing) {
	int amount = 0;
	backpack.get(thing, amount);
	return amount;
}

void put_in(string thing, int amount = 1) {
	backpack[thing] = amount_of(thing) + amount;
}

bool take_out(string thing, int amount = 1) {
	int present = amount_of(thing);
	if (present < amount) return false;
	if (present == amount) backpack.delete(thing);
	else backpack[thing] = present - amount;
	return true;
}

void main() {
	put_in("arrow", 10);
	put_in("rope");
	println(take_out("arrow", 3)); // true
	println(take_out("rope", 2)); // false
	println(take_out("rope")); // true
	println("Arrows: " + amount_of("arrow") + ", kinds of things: " + backpack.size()); // Arrows: 7, kinds of things: 1
}
```

Only `amount_of` knows what a missing entry means. The other two functions rely on it. If you later decide to store something else in the backpack, there are few places to change.

## Timers, Keys and the Game Loop

**Exercise 33: Cooldown.** A gun can fire only once every 200 milliseconds. Simulate a player who presses the trigger every 50 milliseconds, 20 times, and count the shots. This works in the console, since only keys need a window.

Hint: a timer tells how long ago the last shot was. Think of the very first shot too.

**Exercise 34: Reaction test.** Open a window, wait for a random time of 2 to 5 seconds, say "Now!", and measure how long it takes until space is pressed. Whoever presses before the signal loses. This one needs a window and speech.

Hint: use two loops, one before the signal and one after it. Don't use one long `wait`, because you would miss a key that is pressed too early.

### Solutions: Timers, Keys and the Game Loop

**Solution 33.**

```NVGT
#pragma console

const int COOLDOWN = 200;

void main() {
	timer since_shot(COOLDOWN); // Begins as if the time had already passed.
	int shots = 0;
	for (int i = 0; i < 20; i++) {
		if (since_shot.elapsed >= COOLDOWN) {
			since_shot.restart();
			shots++;
		}
		wait(50);
	}
	println("20 attempts, " + shots + " shots.");
}
```

The result is about 5, since the program runs for a second. It isn't always the same, because `wait` may take a little longer than you asked for. A timer can be created with a starting value, and with this one the player can fire immediately. Without it, the first shot would only be possible after 200 milliseconds, and players notice such things.

**Solution 34.**

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Reaction Test");
	speak("Press space as soon as you hear: now.");
	wait(3000);
	int delay = random(2000, 5000);
	timer clock;
	while (clock.elapsed < delay) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_pressed(KEY_SPACE)) {
			speak("Too early!");
			wait(2000);
			return;
		}
	}
	speak("Now!");
	clock.restart();
	while (!key_pressed(KEY_SPACE)) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
	}
	int time = clock.elapsed;
	speak("That took " + time + " milliseconds.");
	wait(3000);
}
```

The time is stored in a variable before anything else happens. If you called `clock.elapsed` later, the time of the speech output would be included. A screen reader needs a moment before it begins to speak, so a short sound instead of "Now!" would give a more honest result. Exercise 36 shows how to make one.

## Sound

**Exercise 35: Where is it?** Write a function that calculates the pan and the volume for a sound from the positions of the listener and the sound on a line. Each step to the side changes the pan by 5, and each step of distance lowers the volume by 2 decibels. The pan must stay between -100 and 100, and the volume mustn't be lower than -60. Test it in the console with some positions.

Hint: `clamp(value, lowest, highest)` limits a number. For two results you need `&out`.

**Exercise 36: Signals.** Use `tone_synth` to create three sounds that belong together: one for "good", with rising notes, one for "bad", with falling ones, and one for "wait", a single long note. Play them when the keys 1, 2 and 3 are pressed.

Hint: the function `make_tune` of the tutorial does almost everything.

### Solutions: Sound

**Solution 35.**

```NVGT
#pragma console

void place_sound(int listener, int source, double &out pan, double &out volume) {
	int distance = source - listener;
	pan = clamp(distance * 5, -100, 100);
	int steps = abs(distance);
	volume = clamp(steps * -2, -60, 0);
}

void main() {
	int[] sources = {10, 14, 3, 60};
	foreach (int source : sources) {
		double pan, volume;
		place_sound(10, source, pan, volume);
		println("Sound at " + source + ": pan " + pan + ", volume " + volume);
	}
}
```

The results are pan 0 and volume 0 for position 10, 20 and -8 for 14, -35 and -14 for 3, and 100 and -60 for 60. The sign of the distance tells the direction, while the volume needs the distance without its sign. In a game you would assign both values to the properties `pan` and `volume` of a sound each time the player or the sound moves. By testing the function in the console, you know that the numbers are right before you begin to judge by ear.

**Solution 36.**

```NVGT
sound@ make_tune(string notes, int note_length) {
	tone_synth synth;
	synth.volume = -10;
	string[]@ list = notes.split(" ");
	foreach (string note : list) {
		synth.note_ms(note, note_length);
		synth.rest_ms(note_length);
	}
	return synth.write_wave_sound();
}

void main() {
	show_window("Signals: 1 good, 2 bad, 3 wait");
	sound@[] signals = {make_tune("C5 E5 G5", 80), make_tune("G4 E4 C4", 120), make_tune("A4", 600)};
	int[] keys = {KEY_1, KEY_2, KEY_3};
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		for (uint i = 0; i < keys.length(); i++) {
			if (!key_pressed(keys[i])) continue;
			signals[i].stop();
			signals[i].play();
		}
	}
}
```

The keys and the sounds are in two arrays with the same order, so a fourth signal needs only one more entry in each. The sounds are created once, before the loop. Creating them at each key press would work, but it takes time and could be heard as a delay.

## Classes and Handles

**Exercise 37: The chest.** Write a class for a treasure chest with an amount of gold and a code. A method `open` receives a code and returns the gold if it is right, otherwise 0. After three wrong attempts the lock is jammed, and even the right code doesn't work any more. The gold can be taken only once.

Hint: which things does the chest have to remember? These are its properties.

**Exercise 38: The heavy backpack.** Write a class `thing` with a name and a weight, and a class `backpack` that contains things and has a maximum weight. A method `add` returns false if a thing is too heavy to be added.

Hint: a method that calculates the current weight makes everything else simple.

**Exercise 39: Falling rocks.** Create three monsters with different names and health. In each round, a rock falls on a random one of them and takes 10 health. Dead monsters are removed. Print what happens until none is left.

Hint: store handles in an array. The random index must fit the current length of the array.

**Exercise 40: Things to use.** Write a base class `item` with a method `use(player@ p)`, and derive a healing potion, a poisonous mushroom and a key from it. Using an item changes the player: the potion adds 30 health up to 100, the mushroom removes 20, and the key gives the player the ability to open doors.

Hint: the player needs a class of its own, with the properties `health` and `has_key`.

**Exercise 41: Rooms.** Write a class `room` with a description and handles to the rooms in the north and south. Build three rooms in a row, and walk through them with a string of commands such as "nnnss".

Hint: a handle that is `null` means that there is no way in that direction.

### Solutions: Classes and Handles

**Solution 37.**

```NVGT
#pragma console

class chest {
	private int gold;
	private int code;
	private int mistakes = 0;

	chest(int gold, int code) {
		this.gold = gold;
		this.code = code;
	}

	int open(int attempt) {
		if (is_jammed()) return 0;
		if (attempt != code) {
			mistakes++;
			return 0;
		}
		int result = gold;
		gold = 0;
		return result;
	}

	bool is_jammed() {
		return mistakes >= 3;
	}
}

void main() {
	chest c(250, 1234);
	println(c.open(1111)); // 0
	println(c.open(1234)); // 250
	println(c.open(1234)); // 0, it is empty now.
	chest other(99, 7);
	for (int i = 1; i <= 7; i++) println("Code " + i + ": " + other.open(i)); // Always 0.
	println(other.is_jammed()); // true
}
```

The word `private` before a property means that only the methods of the class can use it. Nobody can look up the code or take the gold without calling `open`. In `open`, the gold is copied into a variable before it is set to 0. If the function returned first, the line after the return would never run.

**Solution 38.**

```NVGT
#pragma console

class thing {
	string name;
	int weight;
	thing(string name, int weight) {
		this.name = name;
		this.weight = weight;
	}
}

class backpack {
	int max_weight;
	thing@[] things;

	backpack(int max_weight) {
		this.max_weight = max_weight;
	}

	int get_total_weight() {
		int total = 0;
		foreach (thing@ t : things) total += t.weight;
		return total;
	}

	bool add(thing@ t) {
		if (get_total_weight() + t.weight > max_weight) return false;
		things.insert_last(t);
		return true;
	}
}

void main() {
	backpack b(20);
	println(b.add(thing("lamp", 3))); // true
	println(b.add(thing("anvil", 18))); // false
	println(b.add(thing("rope", 5))); // true
	println(b.things.length() + " things, weight " + b.get_total_weight()); // 2 things, weight 8
}
```

You could also store the total weight in a property and change it whenever something is added. But then you must never forget to do so, in every method that you will ever add. Calculating it each time can't go wrong, and for a few dozen things it costs nothing.

**Solution 39.**

```NVGT
#pragma console

class monster {
	string name;
	int health;
	monster(string name, int health) {
		this.name = name;
		this.health = health;
	}
}

void main() {
	monster@[] monsters = {monster("goblin", 20), monster("troll", 40), monster("bat", 5)};
	while (!monsters.is_empty()) {
		int index = random(0, monsters.length() - 1);
		monster@ victim = monsters[index];
		victim.health -= 10;
		if (victim.health <= 0) {
			println("The rock crushes the " + victim.name + ".");
			monsters.remove_at(index);
		} else {
			println("The rock hits the " + victim.name + ". It has " + victim.health + " health left.");
		}
	}
	println("Silence.");
}
```

`monsters.length() - 1` is normally dangerous when the array is empty. Here the condition of the loop makes sure that it isn't. The handle `victim` keeps the monster alive even after it was removed from the array, until the end of the round.

**Solution 40.**

```NVGT
#pragma console

class player {
	int health = 50;
	bool has_key = false;
}

class item {
	string name;
	item(string name) { this.name = name; }
	void use(player@ p) { println("Nothing happens."); }
}

class potion : item {
	potion() { super("potion"); }
	void use(player@ p) override {
		p.health += 30;
		if (p.health > 100) p.health = 100;
		println("You feel better.");
	}
}

class mushroom : item {
	mushroom() { super("mushroom"); }
	void use(player@ p) override {
		p.health -= 20;
		println("That tasted strange.");
	}
}

class key : item {
	key() { super("key"); }
	void use(player@ p) override {
		p.has_key = true;
		println("Now you can open doors.");
	}
}

void main() {
	player hero;
	item@[] items = {potion(), mushroom(), potion(), potion(), key(), item("pebble")};
	foreach (item@ i : items) {
		print("You use the " + i.name + ". ");
		i.use(hero);
	}
	println("Health " + hero.health + ", key " + hero.has_key); // Health 100, key true
}
```

The loop doesn't know what kind of item it uses, and doesn't need to. A new kind of item is one more class, and nothing else has to change. The player is passed as a handle, otherwise the items would heal and poison a copy.

**Solution 41.**

```NVGT
#pragma console

class room {
	string description;
	room@ north;
	room@ south;
	room(string description) { this.description = description; }
}

void connect(room@ southern, room@ northern) {
	@southern.north = northern;
	@northern.south = southern;
}

void main() {
	room beach("You are on a beach."), cave("You are in a cave."), hall("You are in an underground hall.");
	connect(beach, cave);
	connect(cave, hall);
	room@ current = beach;
	println(current.description);
	string commands = "nnnss";
	for (uint i = 0; i < commands.length(); i++) {
		room@ next = commands[i] == "n" ? current.north : current.south;
		if (next is null) {
			println("There is no way.");
			continue;
		}
		@current = next;
		println(current.description);
	}
}
```

Moving the player is nothing more than `@current = next;`. The `@` is essential. Without it, the program would copy the next room over the current one, and the world would slowly turn into many copies of the same room. The function `connect` makes sure that every way leads back as well.

## Files and Errors

**Exercise 42: Remember the settings.** Save a volume and a player name in a file, one per line, and load them again. If the file doesn't exist or is damaged, use the values 80 and "Player". The volume must always be between 0 and 100.

Hint: `file_put_contents`, `file_get_contents` and `split`. Think of what could be wrong with the file: nothing in it, only one line, a volume of 5000.

**Exercise 43: Quiz.** Read questions from a text file in which each line consists of a question, a vertical bar and the answer, such as `How many legs has a spider?|8`. Go through the questions with an array of given answers, and count the right ones.

Hint: split the text into lines first, and then each line at the bar.

**Exercise 44: Catch it.** Write a function that divides two integers and returns a default value if the divisor is 0. Write it in two ways: once with a test, and once with `try` and `catch`. Which one is better?

Hint: dividing by zero throws the exception "Divide by zero".

### Solutions: Files and Errors

**Solution 42.**

```NVGT
#pragma console

class settings_data {
	int volume = 80;
	string name = "Player";

	bool save(string filename) {
		return file_put_contents(filename, volume + "\n" + name);
	}

	void load(string filename) {
		volume = 80;
		name = "Player";
		if (!file_exists(filename)) return;
		string[]@ lines = file_get_contents(filename).split("\n");
		if (lines.length() < 2) return;
		if (lines[0].is_digits()) volume = clamp(parse_int(lines[0]), 0, 100);
		if (!lines[1].is_empty()) name = lines[1];
	}
}

void main() {
	settings_data s;
	s.volume = 35;
	s.name = "Ann";
	if (!s.save("exercise.txt")) println("The settings can't be saved.");
	settings_data other;
	other.load("exercise.txt");
	println(other.name + ", " + other.volume); // Ann, 35
	file_put_contents("exercise.txt", "nonsense"); // Damage the file on purpose.
	other.load("exercise.txt");
	println(other.name + ", " + other.volume); // Player, 80
	file_delete("exercise.txt");
	other.load("exercise.txt");
	println(other.name + ", " + other.volume); // Player, 80
}
```

`load` begins with the default values and only replaces those that it can read. No matter where it stops, the object is in a usable state. Most of the program tests what happens when something is wrong, and that is typical: the normal case is the easy part.

**Solution 43.**

```NVGT
#pragma console

class question_entry {
	string question;
	string answer;
	question_entry(string question, string answer) {
		this.question = question;
		this.answer = answer;
	}
	bool is_right(string given) {
		return given.trim_whitespace().lower() == answer.lower();
	}
}

question_entry@[]@ load_questions(string filename) {
	question_entry@[] result;
	string[]@ lines = file_get_contents(filename).split("\r\n", false);
	foreach (string line : lines) {
		string[]@ parts = line.split("|");
		if (parts.length() != 2) continue; // Leave out lines that can't be used.
		result.insert_last(question_entry(parts[0], parts[1]));
	}
	return result;
}

void main() {
	file_put_contents("quiz.txt", "How many legs has a spider?|8\r\nWhat is the capital of France?|Paris\r\n\r\nWhat do bees make?|honey\r\n");
	question_entry@[]@ questions = load_questions("quiz.txt");
	string[] given = {"8", "Lyon", " Honey"};
	int right = 0;
	for (uint i = 0; i < questions.length(); i++) {
		bool ok = questions[i].is_right(given[i]);
		if (ok) right++;
		println(questions[i].question + " " + given[i] + ": " + (ok ? "right" : "wrong, it is " + questions[i].answer));
	}
	println(right + " of " + questions.length()); // 2 of 3
	file_delete("quiz.txt");
}
```

The type `question_entry@[]@` looks frightening. Read it from left to right: handles to questions, an array of them, and a handle to this array. To make a real quiz of this, replace `given[i]` with `input_box("Quiz", questions[i].question)`. The program doesn't need to change when you add more questions to the file.

**Solution 44.**

```NVGT
#pragma console

int divide_with_test(int a, int b, int fallback = 0) {
	if (b == 0) return fallback;
	return a / b;
}

int divide_with_catch(int a, int b, int fallback = 0) {
	try {
		return a / b;
	} catch {
		return fallback;
	}
	return fallback;
}

void main() {
	println(divide_with_test(12, 4) + " " + divide_with_test(12, 0, -1)); // 3 -1
	println(divide_with_catch(12, 4) + " " + divide_with_catch(12, 0, -1)); // 3 -1
}
```

The test is better. It is shorter, faster, and says exactly what is expected to go wrong. The `catch` would also swallow every other mistake that you might add to the block one day, and you would never hear of it. Use exceptions when you can't know beforehand whether something will fail.

## Final Project

**Exercise 45: The safe.** Write a complete audio game. The player stands in front of a safe with a dial that shows the numbers 0 to 39. The arrow keys turn it by one, and it goes around: after 39 comes 0. Every step makes a click. Three secret numbers have to be found in order. The click sounds higher when the dial is closer to the current secret number, by the shortest way around. Space tries the number. Three wrong attempts set off the alarm, and the game is lost. At the end, tell the player the time.

Hint: split the problem into two parts. A class for the safe knows the rules, but nothing about keys and sounds. You can test it in the console first. The main program then connects it with the keyboard, the sounds and the speech. For the pitch, begin with a normal sound and lower its property `pitch` with the distance.

### Solution: Final Project

**Solution 45.** This is the class with a small test. Run it in the console before you build the rest.

```NVGT
#pragma console

const int DIAL_SIZE = 40;

class safe {
	int[] code;
	uint found = 0; // How many numbers have been found.
	int dial = 0;
	int mistakes = 0;

	safe() {
		for (int i = 0; i < 3; i++) code.insert_last(random(0, DIAL_SIZE - 1));
	}

	void turn(int direction) {
		dial = (dial + direction + DIAL_SIZE) % DIAL_SIZE;
	}

	// The number of steps to the current secret number, by the shortest way.
	int distance() {
		int way = abs(dial - code[found]);
		if (way > DIAL_SIZE / 2) way = DIAL_SIZE - way;
		return way;
	}

	bool try_number() {
		if (dial == code[found]) {
			found++;
			return true;
		}
		mistakes++;
		return false;
	}

	bool is_open() { return found >= code.length(); }
	bool is_alarm() { return mistakes >= 3; }
}

void main() {
	safe s;
	s.code = {38, 5, 20};
	println(s.distance()); // 2: from 0 to 38 is only two steps backwards.
	s.turn(-1);
	println(s.dial); // 39
	s.turn(-1);
	println(s.try_number()); // true
	println(s.distance()); // 7: from 38 past 0 to 5.
	println(s.try_number()); // false
	println(s.mistakes); // 1
}
```

In `turn`, the size of the dial is added before `%`, because the remainder of a negative number would be negative: `-1 % 40` is -1, but `(-1 + 40) % 40` is 39. The test replaces the random code by a known one. Otherwise you wouldn't know which results are right.

And this is the whole game. Only main and the function for the sounds are new.

```NVGT
#include "speech.nvgt"

const int DIAL_SIZE = 40;

class safe {
	int[] code;
	uint found = 0;
	int dial = 0;
	int mistakes = 0;

	safe() {
		for (int i = 0; i < 3; i++) code.insert_last(random(0, DIAL_SIZE - 1));
	}

	void turn(int direction) {
		dial = (dial + direction + DIAL_SIZE) % DIAL_SIZE;
	}

	int distance() {
		int way = abs(dial - code[found]);
		if (way > DIAL_SIZE / 2) way = DIAL_SIZE - way;
		return way;
	}

	bool try_number() {
		if (dial == code[found]) {
			found++;
			return true;
		}
		mistakes++;
		return false;
	}

	bool is_open() { return found >= code.length(); }
	bool is_alarm() { return mistakes >= 3; }
}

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

void replay(sound@ s) {
	if (s is null) return;
	s.stop();
	s.play();
}

void main() {
	show_window("The Safe");
	sound@ click = make_tune("A5", 30);
	sound@ right_sound = make_tune("C5 E5 G5 C6", 80);
	sound@ wrong_sound = make_tune("C3 C2", 150, 2);
	speak("Turn the dial with the left and right arrow keys. The higher the click, the closer you are. "
		"Press space to try a number, D to hear the dial, or escape to give up.");
	safe s;
	timer clock;
	while (!s.is_open() and !s.is_alarm()) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		int direction = 0;
		if (key_pressed(KEY_LEFT)) direction = -1;
		if (key_pressed(KEY_RIGHT)) direction = 1;
		if (direction != 0) {
			s.turn(direction);
			if (click !is null) click.pitch = 130 - s.distance() * 4;
			replay(click);
		}
		if (key_pressed(KEY_D)) speak(s.dial);
		if (key_pressed(KEY_SPACE)) {
			if (s.try_number()) {
				replay(right_sound);
				if (!s.is_open()) speak("Yes! Number " + (s.found + 1) + ".");
			} else {
				replay(wrong_sound);
				if (!s.is_alarm()) speak("No. Mistakes: " + s.mistakes + ".");
			}
		}
	}
	int seconds = clock.elapsed / 1000;
	if (s.is_open()) speak("The safe opens! You needed " + seconds + " seconds.");
	else speak("The alarm goes off! The code was " + s.code[0] + ", " + s.code[1] + ", " + s.code[2] + ".");
	wait(5000);
}
```

The distance is at most 20, so the pitch lies between 50 and 130 percent. Once the class was tested, the game loop became simple: it translates keys into calls of methods, and results into sounds.

If you want to go on, here are some ideas: store the best time in a file. Let the dial turn quickly while a key is held, using `key_down` and a timer. Offer difficulty levels with larger dials and more numbers. Or let steps in the corridor announce a guard, during whose visits the dial mustn't be touched.

## Where to Go from Here

* If the exercises about classes were hard, continue with Object Oriented Programming for Games, which explains classes slowly and with one growing example.
* If you want to write whole games, follow Game Programming in Practice.
* If you only forgot how something is written, the Language Quick Reference has the answer.

# Strings, Arrays and Dictionaries in Practice

Most of the code in a game doesn't play sounds. It decides what to say, remembers what the player carries, looks things up and puts lists in order. This page is a workshop for that part. It goes from joining two pieces of text to a small text adventure, with a complete program at each step.

You should know variables, functions, loops and simple classes. If you don't yet, start with the AngelScript Language Reference.

## How to Run the Programs

Every listing here is a complete script. They begin with this line:

```nvgt
#pragma console
```

It gives the script a console, so that `println` can write lines of text to it. That suits experiments better than `alert`, because you can read back everything that was printed. Save a listing as a `.nvgt` file, open a terminal in that folder and type `nvgt` followed by the name of the file.

The text a program prints is shown after it. Try to predict it before you read on. In a real game, you'd give the same strings to a screen reader or a menu.

## 1. Building Messages

You can build a message by adding pieces, or by filling in a template.

```nvgt
#pragma console
void main() {
	string name = "Mira";
	int health = 65;
	double weight = 12.5;
	println(name + " has " + health + " health and carries " + weight + " kilos.");
	println("%0 has %1 health and carries %2 kilos.".format(name, health, weight));
	println("%1 is attacked by %0!".format("a wolf", name));
	println(string("Values:", health, weight, true));
}
```

It prints:

	Mira has 65 health and carries 12.5 kilos.
	Mira has 65 health and carries 12.5 kilos.
	Mira is attacked by a wolf!
	Values: 65 12.5 true

The last line hands several values to `string`, which puts a space between them. That is handy for quick debugging messages.

Adding is fine for short messages. The template has two advantages. You can read the sentence as a whole, and a translator can move `%0` and `%1` around, which other languages often require. The numbers count from 0.

One trap: the parts of a sum are evaluated from left to right. `"Total: " + 2 + 3` gives "Total: 23", because the 2 has already become text when the 3 arrives. Write `"Total: " + (2 + 3)`.

### One coin, two coins

A speech synthesizer reads "1 coins" aloud exactly as it's written, so mistakes in grammar are more noticeable than on a screen. A tiny function solves it, and another one joins a list the way people speak.

```nvgt
#pragma console
string plural(int count, const string&in one, const string&in many) {
	return count + " " + (count == 1 ? one : many);
}
string spoken_list(string[]@ items) {
	if (items.length() == 0) return "nothing";
	if (items.length() == 1) return items[0];
	return join(items, ", ", 0, items.length() - 1) + " and " + items[-1];
}
void main() {
	println("You find " + plural(1, "coin", "coins") + ".");
	println("You find " + plural(12, "coin", "coins") + ".");
	println("You carry " + spoken_list({}) + ".");
	println("You carry " + spoken_list({"a rope"}) + ".");
	println("You carry " + spoken_list({"a rope", "a lamp", "three apples"}) + ".");
}
```

It prints:

	You find 1 coin.
	You find 12 coins.
	You carry nothing.
	You carry a rope.
	You carry a rope, a lamp and three apples.

`join` takes the array, the text to put between the items, the first index and the number of items. Here it joins all but the last. The index -1 means the last item of an array, -2 the one before it, and so on.

## 2. Cutting Strings Apart

Characters are numbered from 0. `find` tells you where some text begins, or gives -1 if it isn't there. `substr` returns a part, given the start and the number of characters. Without a number, it goes on to the end.

```nvgt
#pragma console
void main() {
	string setting = "  volume = 80 ";
	int pos = setting.find("=");
	if (pos < 0) {
		println("This line has no equals sign.");
		return;
	}
	string key = setting.substr(0, pos).trim_whitespace();
	string value = setting.substr(pos + 1).trim_whitespace();
	println("[" + key + "] [" + value + "]");

	string filename = "forest_night.ogg";
	println(filename.starts_with("forest"));
	println(filename.ends_with(".ogg"));
	println(filename.substr(-3)); // Counted from the end.
	println(filename.replace("_", " "));
	println(filename); // The original hasn't changed.
}
```

It prints:

	[volume] [80]
	true
	true
	ogg
	forest night.ogg
	forest_night.ogg

Two things are worth remembering here:

* Always check the result of `find` before you use it as a position. BGT returned -1 in the same situation, and forgetting the check is an old source of strange bugs.
* Methods such as `replace`, `lower` and `trim_whitespace` return a new string and leave the original alone. If you write `filename.replace("_", " ");` as a statement of its own, nothing happens. Assign the result, or use the version that ends in `_this`, such as `replace_this`, which changes the string itself.

The square brackets around the values are a debugging habit. They make spaces noticeable that you would otherwise miss.

### Splitting and joining

`split` cuts a string at each delimiter and returns an array. `join` does the opposite.

```nvgt
#pragma console
void main() {
	string[]@ words = "  take   the lamp ".split(" ");
	println(words.length() + " words: " + join(words, "|"));

	string record = "Mira,,7,mage";
	println(join(record.split(","), "|"));
	println(join(record.split(",", true, true), "|"));

	string[]@ parts = "say: hello: world".split(": ", true, false, 2);
	println(join(parts, "|"));

	string contents = "one\r\ntwo\nthree\n";
	println(contents.split("\r\n", false).length() + " lines");
}
```

It prints:

	3 words: take|the|lamp
	Mira|7|mage
	Mira||7|mage
	say|hello: world
	3 lines

The arguments after the delimiter matter:

* The second one, `full`, decides how a delimiter of several characters is understood. When it's true, which is the default, the whole text must match. When it's false, each of its characters is a delimiter. This is why `split("\r\n", false)` handles files from every operating system. You can list as many as you like: `"a,b;c".split(",; ", false)` returns a, b and c.
* The third one, `allow_blanks`, decides whether empty pieces are kept. The default drops them. That is what you want for words with too many spaces between them, but it's wrong for records with fixed columns. In the second line of the output, the 7 has moved into the place of the empty field.
* The fourth one limits the number of pieces. The last piece keeps the rest.

## 3. Understanding What the Player Types

Text games need to make sense of "take lamp", "Get the lamp" and "PICK UP LAMP" alike. The way to do this is to reduce the variety step by step: make everything lower case, split it into words, drop words that carry no meaning, and translate synonyms to one word that your game knows.

```nvgt
#pragma console
class command {
	string verb;
	string object;
	string target;
}
dictionary synonyms = {
	{"get", "take"}, {"grab", "take"}, {"examine", "look"}, {"x", "look"},
	{"l", "look"}, {"i", "inventory"}, {"place", "put"}, {"insert", "put"}
};
string[] ignored = {"the", "a", "an", "please", "at", "my"};
string[] separators = {"in", "into", "on", "to", "with"};

command@ parse(string text) {
	command result;
	text.lower_this();
	text.replace_characters_this("\t.,!?", "     "); // Five characters, so five spaces.
	text.replace_this("pick up", "take");
	bool after_separator = false;
	foreach (string word : text.split(" ")) {
		if (ignored.find(word) > -1) continue;
		if (result.verb == "") {
			synonyms.get(word, result.verb, word);
		} else if (result.object != "" and separators.find(word) > -1) after_separator = true;
		else if (after_separator) result.target += (result.target == "" ? "" : " ") + word;
		else result.object += (result.object == "" ? "" : " ") + word;
	}
	return result;
}
void main() {
	string[] typed = {"Get the lamp!", "PICK UP LAMP", "please put the rusty key into the wooden box", "i", "   "};
	foreach (string line : typed) {
		command@ c = parse(line);
		println("verb [%0] object [%1] target [%2]".format(c.verb, c.object, c.target));
	}
}
```

It prints:

	verb [take] object [lamp] target []
	verb [take] object [lamp] target []
	verb [put] object [rusty key] target [wooden box]
	verb [inventory] object [] target []
	verb [] object [] target []

Punctuation is handled by `replace_characters_this`, which turns each character of its first argument into the character at the same position in the second one. After that, a space is the only delimiter left, and `split` has an easy job.

Look at `synonyms.get(word, result.verb, word)`. The first argument is the key to look up, the second is the variable that receives the value, and the third is the value to use if the key doesn't exist. So a synonym is replaced and any other word stays as it is.

The rest of the game now has to handle only three plain strings. The empty line gives an empty verb, so check for that first. In a game with a window, the text would come from `input_box` or an input field instead of an array. Keeping a list of test phrases like this one is still useful, because you can check your parser after every change without typing anything.

### Did you mean...?

`string_distance` counts how many letters have to be added, removed or replaced to turn one word into another. With it, a game can forgive typing mistakes.

```nvgt
#pragma console
string closest(const string&in word, string[]@ known) {
	string best;
	uint best_distance = 3; // Anything this different or more isn't a typo.
	foreach (string candidate : known) {
		uint distance = string_distance(word, candidate);
		if (distance >= best_distance) continue;
		best_distance = distance;
		best = candidate;
	}
	return best;
}
void main() {
	string[] verbs = {"take", "drop", "look", "inventory", "north", "south"};
	string[] typed = {"tkae", "inventroy", "sing"};
	foreach (string word : typed) {
		string guess = closest(word, verbs);
		if (guess == "") println("I don't know how to " + word + ".");
		else println("I don't know " + word + ". Did you mean " + guess + "?");
	}
}
```

It prints:

	I don't know tkae. Did you mean take?
	I don't know inventroy. Did you mean inventory?
	I don't know how to sing.

Offer the guess, but don't carry it out by itself. "Drop" and "drip" are close, and the player might not agree with your choice. With very short words, almost everything is within two changes, so for those a limit of one change is better.

## 4. Numbers as Text

### Formatting

`format_int` and `format_float` give you control over the width and the number of decimals.

```nvgt
#pragma console
string clock_text(int seconds) {
	return (seconds / 60) + ":" + format_int(seconds % 60, "0", 2);
}
string with_commas(int64 number) {
	string digits = "" + number;
	int first = number < 0 ? 1 : 0; // Don't put a comma right after a minus sign.
	for (int pos = int(digits.length()) - 3; pos > first; pos -= 3) digits.insert(pos, ",");
	return digits;
}
void main() {
	println("" + 1.0 / 3);
	println(format_float(1.0 / 3, "", 0, 2));
	println(format_float(5, "", 0, 2));
	println(round(1.0 / 3, 2));
	println(clock_text(65));
	println(with_commas(1234567) + " and " + with_commas(-950));
	println(number_to_words(1234));
}
```

It prints:

	0.333333333333333
	0.33
	5.00
	0.33
	1:05
	1,234,567 and -950
	one thousand two hundred and thirty four

The option "0" of `format_int` fills the width with zeros, which is why 5 seconds become "05". `format_float` always writes the requested number of decimals, while `round` returns a number, so that zeros at the end disappear. Don't store a rounded number and go on calculating with it. Round at the last moment, when you create the message.

### Reading numbers

`parse_int` and `parse_double` never fail. They read as far as they can and return 0 if there is no number at all. This means that you can't tell "0" from "banana" by looking at the result. When a player or a file supplies the text, check it first.

```nvgt
#pragma console
bool read_number(string text, int minimum, int maximum, int&out result) {
	result = 0;
	text.trim_whitespace_this();
	if (not text.is_digits() or text.length() > 9) return false;
	int value = parse_int(text);
	if (value < minimum or value > maximum) return false;
	result = value;
	return true;
}
void main() {
	println(parse_int("5 apples") + " " + parse_int("banana"));
	string[] typed = {"7", " 12 ", "banana", "", "5 apples", "400", "-3"};
	foreach (string text : typed) {
		int amount;
		if (read_number(text, 1, 100, amount)) println("[" + text + "] accepted as " + amount);
		else println("[" + text + "] refused");
	}
}
```

It prints:

	5 0
	[7] accepted as 7
	[ 12 ] accepted as 12
	[banana] refused
	[] refused
	[5 apples] refused
	[400] refused
	[-3] refused

`is_digits` is false for an empty string, for a minus sign and for spaces. The limit of nine characters keeps the value within the range of an `int`.

### Money

It's tempting to store 2.50 as a `double`. Don't: most decimal fractions can't be stored exactly in binary, and the errors add up. Count the smallest unit in an integer instead, and only turn it into dollars or euros when you show it.

```nvgt
#pragma console
string money(int64 cents) {
	string sign = cents < 0 ? "-" : "";
	if (cents < 0) cents = -cents;
	return sign + "$" + (cents / 100) + "." + format_int(cents % 100, "0", 2);
}
void main() {
	println(0.1 + 0.2 == 0.3);
	int64 purse = 1000;
	int64 price = 249;
	int64 total = price * 3;
	println("Three potions cost " + money(total) + ".");
	purse -= total;
	println("You have " + money(purse) + " left.");
	println("With a 15 percent discount, one costs " + money((price * 85 + 50) / 100) + ".");
	println(money(-5));
}
```

It prints:

	false
	Three potions cost $7.47.
	You have $2.53 left.
	With a 15 percent discount, one costs $2.12.
	-$0.05

Dividing two integers drops the fraction, so 85 percent of 249 would always be rounded down. Adding half of the divisor first, here 50, rounds to the nearest cent. BGT had a function named `convert_to_currency` in one of its includes. NVGT has none, and the function above is easy to adapt to the currency of your game, whether that is dollars or gold, silver and copper.

## 5. Letters Outside of English

NVGT stores text as UTF-8. The letters a to z take one byte each, but é takes two, and an emoji takes four. The length and all positions count bytes, not letters.

```nvgt
#pragma console
int count_characters(const string&in text) {
	int count = 0;
	for (int pos = 0; pos < int(text.length()); pos = utf8next(text, pos)) count++;
	return count;
}
string[]@ characters(const string&in text) {
	string[] result;
	int pos = 0;
	while (pos < int(text.length())) {
		int next = utf8next(text, pos);
		result.insert_last(text.substr(pos, next - pos));
		pos = next;
	}
	return result;
}
void main() {
	string name = "Zoé";
	println("%0 bytes, %1 characters".format(name.length(), count_characters(name)));
	println(join(characters(name), " "));
	println(name.upper());
	println(name.reverse());
	println(name.is_alphabetic());
	println(name.find("é") + " " + name.replace("é", "e"));
}
```

It prints:

	4 bytes, 3 characters
	Z o é
	ZOÉ
	éoZ
	true
	2 Zoe

In practice, this means:

* Searching, replacing, splitting, joining and comparing for equality work with any language. You don't have to do anything special.
* `text[i]` and `substr` with a fixed number can cut a letter in half. Use `utf8next` to walk through text, as `characters` does above. A hangman game needs this function, for example.
* A limit such as "names may have 20 characters" should use `count_characters`, or it's unfair to players who write in Russian, where every letter takes two bytes.
* Comparing with `<` follows the numbers of the bytes. All capital letters come before all small ones, and accented letters come after z. The section about sorting shows what to do about the first of these.

## 6. Regular Expressions

A regular expression describes a pattern of text. For a fixed word, `find` is simpler and easier to read. A pattern is better when the text has a form but unknown content, such as "a number, the letter d, and another number".

A few building blocks take you far:

* `\d` is a digit, `\w` a letter, digit or underscore, `\s` a space or tab.
* `+` after something means once or more, `*` means any number of times including none, `?` means it's optional.
* `[abc]` is one of these characters, `.` is any character.
* `^` is the start of the text and `$` is the end.
* Parentheses make a group. You can get the text that matched each group.

A backslash in an NVGT string must be doubled, so the pattern `\d+` is written `"\\d+"`.

```nvgt
#pragma console
int roll_minimum, roll_maximum;
bool parse_dice(const string&in text) {
	regexp pattern("^(\\d+)d(\\d+)([+-]\\d+)?$");
	if (not pattern.match(text)) return false;
	string[]@ found = pattern.split(text);
	int count = parse_int(found[1]), sides = parse_int(found[2]), bonus = 0;
	if (found.length() > 3) {
		bonus = parse_int(found[3].replace("+", ""));
	}
	roll_minimum = count + bonus;
	roll_maximum = count * sides + bonus;
	return true;
}
void main() {
	string[] inputs = {"2d6", "1d20+4", "3d8-2", "d6", "two dice"};
	foreach (string text : inputs) {
		if (parse_dice(text)) println("%0 gives %1 to %2".format(text, roll_minimum, roll_maximum));
		else println(text + " isn't a dice roll.");
	}
	println(regexp_match("ada@example.com", "[^@\\s]+@[^@\\s]+"));
	println(regexp_replace("too    many   spaces", "\\s+", " "));
	regexp number("\\d+");
	println(number.extract("Room 214, second floor"));
}
```

It prints:

	2d6 gives 2 to 12
	1d20+4 gives 5 to 24
	3d8-2 gives 1 to 22
	d6 isn't a dice roll.
	two dice isn't a dice roll.
	true
	too many spaces
	214

Despite its name, the method `split` of `regexp` doesn't cut the text apart. It returns the whole match at index 0, followed by the text of each group. If an optional group at the end took no part in the match, the array is shorter, so check the length as in `parse_dice`.

`regexp_match` asks whether the whole text has the form. The `match` method of a `regexp` object looks for the pattern anywhere, which is why the pattern above has `^` and `$`. If you use the same pattern many times, create the object once and keep it, because preparing the pattern costs more than using it.

## 7. Arrays: Lists in Order

An array is right whenever you have a number of things of the same kind and care about their order, or simply want to go through all of them.

```nvgt
#pragma console
void main() {
	string[] party = {"Mira", "Tom", "Ash"};
	party.insert_last("Lena");
	party.insert_at(0, "Old Ben");
	println(join(party, ", "));
	int where = party.find("Tom");
	if (where > -1) party.remove_at(where);
	println(join(party, ", "));
	println("First: " + party[0] + ", last: " + party[-1]);
	foreach (string name, int i : party) println((i + 1) + " of " + party.length() + ": " + name);
}
```

It prints:

	Old Ben, Mira, Tom, Ash, Lena
	Old Ben, Mira, Ash, Lena
	First: Old Ben, last: Lena
	1 of 4: Old Ben
	2 of 4: Mira
	3 of 4: Ash
	4 of 4: Lena

An index outside the array throws an exception, which ends the program unless you catch it. The index -1 is not outside: it's the last item. So `party.remove_at(party.find("Nobody"))` and `party[party.find("Nobody")]` are both bugs, but only the first one is noticed immediately. The second one quietly gives you Lena.

### Removing while you loop

When you remove an item, all later items move down by one. A loop that counts upward then skips the item that moved into the gap. Go through the array backwards, and the items that move are ones you've already seen.

```nvgt
#pragma console
class enemy {
	string name;
	int health;
	enemy(string name, int health) {
		this.name = name;
		this.health = health;
	}
}
void main() {
	enemy@[] enemies = {enemy("rat", 0), enemy("bat", 0), enemy("troll", 30), enemy("wolf", 0)};
	for (int i = int(enemies.length()) - 1; i >= 0; i--) {
		if (enemies[i].health <= 0) enemies.remove_at(i);
	}
	foreach (enemy@ e : enemies) println(e.name + " is still standing.");
}
```

It prints:

	troll is still standing.

`enemies` is an array of handles, written `enemy@[]`. For objects with a life of their own this is nearly always what you want: a target variable or another array can refer to the same enemy, and moving an item doesn't copy it.

## 8. Sorting

Arrays of numbers and strings sort themselves with `sort_ascending` and `sort_descending`. For anything else, call `sort` with a small function that receives two items and returns true if the first one belongs before the second one.

```nvgt
#pragma console
class score {
	string name;
	int points;
	int seconds;
	score(string name, int points, int seconds) {
		this.name = name;
		this.points = points;
		this.seconds = seconds;
	}
}
void main() {
	string[] names = {"zoe", "Bob", "adam", "Carl"};
	names.sort_ascending();
	println(join(names, ", "));
	names.sort(function(a, b) { return a.lower() < b.lower(); });
	println(join(names, ", "));

	string[] files = {"level10", "level2", "level1"};
	files.sort(natural_number_sort);
	println(join(files, ", "));

	score@[] table = {score("Mira", 300, 95), score("Tom", 450, 120), score("Ash", 300, 80)};
	table.sort(function(a, b) {
		if (a.points != b.points) return a.points > b.points; // More points first.
		return a.seconds < b.seconds; // For equal points, the faster player first.
	});
	foreach (score@ s, int i : table) println("%0. %1, %2 points in %3 seconds".format(i + 1, s.name, s.points, s.seconds));
}
```

It prints:

	Bob, Carl, adam, zoe
	adam, Bob, Carl, zoe
	level1, level2, level10
	1. Tom, 450 points in 120 seconds
	2. Ash, 300 points in 80 seconds
	3. Mira, 300 points in 95 seconds

The function must return false for two items that are equal. Always use `<` or `>` in it, never `<=` or `>=`.

The pattern for sorting by several things is the one shown here: if the first criterion differs, let it decide. Otherwise go on to the next one. A sort keeps items that are equal in the order they had before.

In an audio game, sorting has one more use. A list of nearby objects is easier to understand when the closest comes first, so sort by distance before you let the player browse it.

## 9. Searching

`find` looks for an item that is equal to the one you give. Often you want something else: the first item with some property, all of them, or the best one. Each of these is a short loop.

```nvgt
#pragma console
class weapon {
	string name;
	int damage;
	int price;
	weapon(string name, int damage, int price) {
		this.name = name;
		this.damage = damage;
		this.price = price;
	}
}
weapon@[] shop = {weapon("dagger", 4, 20), weapon("long sword", 9, 120), weapon("short sword", 6, 60), weapon("axe", 8, 90)};

weapon@ find_weapon(const string&in name) {
	foreach (weapon@ w : shop) if (w.name == name) return w;
	return null;
}
weapon@[]@ search(const string&in text) {
	weapon@[] result;
	foreach (weapon@ w : shop) if (w.name.find(text.lower()) > -1) result.insert_last(w);
	return result;
}
weapon@ best_for(int money) {
	weapon@ best = null;
	foreach (weapon@ w : shop) {
		if (w.price > money) continue;
		if (best is null or w.damage > best.damage) @best = w;
	}
	return best;
}
void main() {
	weapon@ w = find_weapon("axe");
	if (w !is null) println("The axe costs " + w.price + ".");
	println(find_weapon("laser") is null);
	foreach (weapon@ found : search("Sword")) println("Found " + found.name);
	println("Best for 100 coins: " + best_for(100).name);
	println(best_for(5) is null);
}
```

It prints:

	The axe costs 90.
	true
	Found long sword
	Found short sword
	Best for 100 coins: axe
	true

A search can fail, so these functions return a handle, which can be null. Decide at every call what should happen in that case. The last two lines of `main` show both sides: `best_for(100)` is used directly because the shop is known to have something cheap enough, and `best_for(5)` finds nothing.

## 10. Dictionaries: Looking Things Up by Name

A dictionary stores values under keys. You ask for "volume" and get the value, without a loop and without knowing a position.

```nvgt
#pragma console
void main() {
	dictionary prices = {{"rope", 5}, {"lamp", 12}};
	prices["torch"] = 2;
	int price;
	if (prices.get("lamp", price)) println("The lamp costs " + price + ".");
	if (not prices.get("crown", price)) println("Nobody sells crowns.");
	prices.get("crown", price, 999);
	println("Price with a default: " + price);
	println(prices.exists("crown"));

	string[]@ names = prices.get_keys();
	names.sort_ascending();
	foreach (string name : names) println(name + ": " + int(prices[name]));
	prices.delete("rope");
	println(prices.size() + " left");
}
```

It prints:

	The lamp costs 12.
	Nobody sells crowns.
	Price with a default: 999
	false
	lamp: 12
	rope: 5
	torch: 2
	2 left

Three habits prevent most problems:

* **Read with `get`** and handle the case that the key is missing. Reading with square brackets creates the key if it doesn't exist, which is rarely what you want.
* **Convert when you use square brackets.** A dictionary can hold values of any type, so write `int(prices[name])` to say which type you expect.
* **Don't rely on the order.** A dictionary has none. If the player gets to hear the content, fetch the keys and sort them.

Keys are case sensitive. If they come from the player, use `lower` both when you store and when you look up.

### An inventory

A dictionary of names and amounts makes a good inventory for things that are all alike, such as arrows and potions. Wrap it in a class, so that the rules are in one place.

```nvgt
#pragma console
class inventory {
	private dictionary items;
	int capacity = 10;
	int count(const string&in name) const {
		int amount;
		items.get(name, amount, 0);
		return amount;
	}
	int total() const {
		int sum = 0;
		foreach (string name : items.get_keys()) sum += count(name);
		return sum;
	}
	bool add(const string&in name, int amount = 1) {
		if (amount < 1 or total() + amount > capacity) return false;
		items[name] = count(name) + amount;
		return true;
	}
	bool remove(const string&in name, int amount = 1) {
		int have = count(name);
		if (amount < 1 or have < amount) return false;
		if (have == amount) items.delete(name);
		else items[name] = have - amount;
		return true;
	}
	string describe() const {
		string[]@ names = items.get_keys();
		if (names.length() == 0) return "You carry nothing.";
		names.sort_ascending();
		string[] parts;
		foreach (string name : names) parts.insert_last(count(name) + " " + name);
		return "You carry " + join(parts, ", ") + ". " + (capacity - total()) + " places are free.";
	}
}
void main() {
	inventory bag;
	println(bag.describe());
	bag.add("potion", 2);
	bag.add("arrow", 6);
	println(bag.describe());
	if (not bag.add("rock", 5)) println("Five rocks don't fit.");
	bag.remove("potion", 2);
	if (not bag.remove("potion")) println("You have no potion.");
	println(bag.describe());
}
```

It prints:

	You carry nothing.
	You carry 6 arrow, 2 potion. 2 places are free.
	Five rocks don't fit.
	You have no potion.
	You carry 6 arrow. 4 places are free.

Notice that `add` and `remove` refuse to do anything impossible and tell the caller about it. There is no way to end up with minus one potion, wherever in the game a mistake is made. As an exercise, combine this with `plural` and `spoken_list` from the first section, so that the class says "6 arrows and 2 potions".

If each item is an individual with its own condition, such as a sword with 40 percent durability, a dictionary of amounts isn't enough. Use an array of handles to item objects instead.

## 11. Grids and Boards

Board games, tile maps and mazes need two coordinates. The class `grid` is made for this. All rows have the same width, the two indexes stand in one pair of brackets, and x comes first.

```nvgt
#pragma console
grid<string>@ load_map(string[]@ rows) {
	grid<string> map(rows[0].length(), rows.length(), "#");
	foreach (string row, int line : rows) {
		for (uint x = 0; x < row.length() and x < map.width(); x++) map[x, rows.length() - 1 - line] = row[x];
	}
	return map;
}
bool inside(grid<string>@ map, int x, int y) {
	return x >= 0 and y >= 0 and x < int(map.width()) and y < int(map.height());
}
string describe(grid<string>@ map, int x, int y) {
	if (not inside(map, x, y)) return "nothing, that is outside the map";
	if (map[x, y] == "#") return "a wall";
	if (map[x, y] == "D") return "a door";
	return "floor";
}
void main() {
	// The first row is the north end. # is a wall, D is a door, and a dot is floor.
	grid<string>@ map = load_map({
		"#####",
		"#...D",
		"#.#.#",
		"#####"
	});
	int x = 1, y = 1;
	println("You stand on " + describe(map, x, y) + " at %0, %1.".format(x, y));
	println("North: " + describe(map, x, y + 1));
	println("East: " + describe(map, x + 1, y));
	println("The tile at 4, 2: " + describe(map, 4, 2));
	println("Far away: " + describe(map, -1, 50));
}
```

It prints:

	You stand on floor at 1, 1.
	North: floor
	East: a wall
	The tile at 4, 2: a door
	Far away: nothing, that is outside the map

Writing a map as strings is practical because you can read it line by line with a screen reader and change it with any editor. The first string is at the top of the list but should be the north end, where y is highest. That is why the function counts the lines from the other end.

Every access outside a grid throws an exception, including negative indexes, which don't count from the end as they do in arrays. A function like `inside` belongs in front of every access with a position that depends on the player.

### Checking neighbours

Minesweeper, Battleship and many puzzles look at the squares around one square. Two nested loops from -1 to 1 visit all of them.

```nvgt
#pragma console
int count_around(grid<bool>@ mines, int x, int y) {
	int count = 0;
	for (int dx = -1; dx <= 1; dx++) {
		for (int dy = -1; dy <= 1; dy++) {
			if (dx == 0 and dy == 0) continue; // The square itself.
			int nx = x + dx, ny = y + dy;
			if (nx < 0 or ny < 0 or nx >= int(mines.width()) or ny >= int(mines.height())) continue;
			if (mines[nx, ny]) count++;
		}
	}
	return count;
}
void main() {
	grid<bool> mines(4, 3, false);
	mines[0, 0] = true;
	mines[2, 1] = true;
	mines[3, 2] = true;
	println("Around 1, 1: " + count_around(mines, 1, 1));
	println("Around 3, 1: " + count_around(mines, 3, 1));
	println("Around 0, 2: " + count_around(mines, 0, 2));
}
```

It prints:

	Around 1, 1: 2
	Around 3, 1: 2
	Around 0, 2: 0

You can also nest arrays: `int[][] rows(3, int[](4));` creates three rows with four numbers each, used as `rows[2][1]`. Each row can have a different length and you can insert and remove rows, so this fits better for a list of lists, such as the hands of several card players.

## 12. Nested Structures

Containers can hold other containers. This is how you describe a whole world in data. The question is when to use dictionaries for this and when to write a class.

```nvgt
#pragma console
class room {
	string name;
	dictionary exits; // Direction to the key of another room.
	string[] items;
	room() {}
	room(string name, dictionary exits, string[] items = {}) {
		this.name = name;
		this.exits = exits;
		this.items = items;
	}
}
dictionary rooms;
void add_room(const string&in key, room@ r) {
	@rooms[key] = r;
}
room@ get_room(const string&in key) {
	room@ result;
	rooms.get(key, @result);
	return result;
}
void main() {
	add_room("hall", room("Great Hall", {{"north", "garden"}, {"east", "kitchen"}}, {"candle", "sword"}));
	add_room("garden", room("Garden", {{"south", "hall"}}));
	add_room("kitchen", room("Kitchen", {{"west", "hall"}, {"down", "cellar"}}, {"knife"}));

	room@ here = get_room("hall");
	println("%0. Items: %1.".format(here.name, join(here.items, ", ")));
	string next;
	if (here.exits.get("north", next)) println("North leads to the " + get_room(next).name + ".");

	// Check the data once at the start of the game.
	string[]@ keys = rooms.get_keys();
	keys.sort_ascending();
	foreach (string key : keys) {
		room@ r = get_room(key);
		foreach (string direction : r.exits.get_keys()) {
			string target = string(r.exits[direction]);
			if (not rooms.exists(target)) println("Mistake: %0 leads %1 to %2, which doesn't exist.".format(key, direction, target));
		}
	}
}
```

It prints:

	Great Hall. Items: candle, sword.
	North leads to the Garden.
	Mistake: kitchen leads down to cellar, which doesn't exist.

The rule of thumb: if you know the names of the fields while writing the program, use a class. The compiler then finds a misspelled `r.nmae`, while a dictionary would silently give you an empty value for the key "nmae". Use a dictionary when the names are data, such as directions, room keys or the words of a language file.

The check at the end costs a few lines and saves players from falling into a hole in the world. Do the same for anything that refers to something else by name: sounds, items, enemies.

## 13. Which Container, and What It Costs

* **Array**: things in order, menus, lists of enemies, messages. Reaching an item by its index and adding at the end are cheap. Finding an item means looking at one after another.
* **Dictionary**: lookup by name, settings, translations, amounts. Finding a key takes about the same time whether there are ten or ten thousand. There is no order, and values need a conversion.
* **grid**: a rectangle of fixed size where every square exists. Reaching a square is cheap. A map of 1000 by 1000 squares has a million of them, whether they are interesting or not.
* **Dictionary with coordinates as keys**, such as `d[x + "," + y]`: a huge map where only few squares contain anything.
* **Class**: a fixed set of named properties that belong together.

To give you an idea of the scale, some figures measured on one ordinary computer. Yours will differ, but the proportions are what counts:

* Adding 2000 strings to an array: 3 milliseconds.
* Storing 2000 numbers in a dictionary: 3 milliseconds.
* Checking one key in that dictionary: less than a thousandth of a millisecond.
* Calling `find` for the last one of 2000 strings: 0.2 milliseconds in a small program, but 6 milliseconds in one that also held a dictionary with 2000 entries.
* Sorting 2000 strings: 3 to 4 milliseconds.

A game loop often waits only 5 milliseconds per round. So a `find` over 2000 strings in every round is a risk, while one over 20 items doesn't matter at all. If you search a long list again and again, build a dictionary once and ask that.

Don't choose the more complicated solution for speed before you've noticed that something is slow. Choose the one that describes your data best. That is nearly always fast enough, and you'll be able to read it in a year.

## 14. Putting It Together: a Small Text Adventure

This program uses most of what you've seen: the parser, rooms, an inventory, spoken lists and a check for winning. It plays through a list of prepared commands, so that you can run it and read the result.

```nvgt
#pragma console
class room {
	string name, text;
	dictionary exits;
	string[] items;
	room() {}
	room(string name, string text, dictionary exits, string[] items = {}) {
		this.name = name;
		this.text = text;
		this.exits = exits;
		this.items = items;
	}
}
string spoken_list(string[]@ items) {
	if (items.length() == 0) return "nothing";
	if (items.length() == 1) return items[0];
	return join(items, ", ", 0, items.length() - 1) + " and " + items[-1];
}
class adventure {
	dictionary rooms;
	dictionary synonyms = {{"get", "take"}, {"l", "look"}, {"i", "inventory"}, {"n", "north"}, {"s", "south"}, {"e", "east"}, {"w", "west"}, {"unlock", "open"}};
	string[] ignored = {"the", "a", "an", "to", "go", "with", "please"};
	string[] bag;
	string position = "hut";
	bool chest_open = false;
	bool finished = false;

	adventure() {
		@rooms["hut"] = room("Hut", "Rain drums on the roof. The door is to the north.", {{"north", "forest"}}, {"lamp"});
		@rooms["forest"] = room("Forest", "Branches creak above you. You hear water in the east.", {{"south", "hut"}, {"east", "river"}});
		@rooms["river"] = room("River Bank", "The water rushes past an old chest.", {{"west", "forest"}}, {"key"});
	}
	room@ here() {
		return cast<room>(rooms[position]);
	}
	string look() {
		room@ r = here();
		string[]@ ways = r.exits.get_keys();
		ways.sort_ascending();
		string result = r.name + ". " + r.text;
		if (r.items.length() > 0) result += " You can take: " + spoken_list(r.items) + ".";
		return result + " Exits: " + spoken_list(ways) + ".";
	}
	bool move_item(const string&in name, string[]@ from, string[]@ to) {
		int index = from.find(name);
		if (index < 0) return false;
		from.remove_at(index);
		to.insert_last(name);
		return true;
	}
	string open(const string&in object) {
		if (object.find("chest") != 0 or position != "river") return "There's nothing like that to open here.";
		if (chest_open) return "It's already open.";
		if (bag.find("key") < 0) return "The chest is locked.";
		chest_open = true;
		finished = true;
		return "The key turns. Inside, you find the lost crown. You win!";
	}
	string handle(string text) {
		string verb, object;
		text.lower_this();
		text.replace_characters_this(".,!?", "    ");
		foreach (string word : text.split(" ")) {
			if (ignored.find(word) > -1) continue;
			if (verb == "") synonyms.get(word, verb, word);
			else object += (object == "" ? "" : " ") + word;
		}
		string next;
		if (verb == "") return "Pardon?";
		if (verb == "look") return look();
		if (verb == "inventory") return "You carry " + spoken_list(bag) + ".";
		if (verb == "take") return move_item(object, here().items, bag) ? "Taken: " + object + "." : "There's no " + object + " here.";
		if (verb == "drop") return move_item(object, bag, here().items) ? "Dropped: " + object + "." : "You don't have that.";
		if (verb == "open") return open(object);
		if (here().exits.get(verb, next)) {
			position = next;
			return look();
		}
		if (verb == "north" or verb == "south" or verb == "east" or verb == "west") return "You can't go that way.";
		return "I don't understand \"" + verb + "\".";
	}
}
void main() {
	adventure game;
	string[] commands = {"look", "Take the lamp.", "take sword", "go north", "west", "e", "open the chest", "get key", "i", "dance", "unlock chest with key"};
	foreach (string command : commands) {
		println("> " + command);
		println(game.handle(command));
		if (game.finished) break;
	}
}
```

It prints:

	> look
	Hut. Rain drums on the roof. The door is to the north. You can take: lamp. Exits: north.
	> Take the lamp.
	Taken: lamp.
	> take sword
	There's no sword here.
	> go north
	Forest. Branches creak above you. You hear water in the east. Exits: east and south.
	> west
	You can't go that way.
	> e
	River Bank. The water rushes past an old chest. You can take: key. Exits: west.
	> open the chest
	The chest is locked.
	> get key
	Taken: key.
	> i
	You carry lamp and key.
	> dance
	I don't understand "dance".
	> unlock chest with key
	The key turns. Inside, you find the lost crown. You win!

To make it a real game, replace the list with a loop around `input_box`, and speak the answer or show it with `alert`:

```nvgt
void play(adventure@ game) {
	show_window("The Lost Crown");
	string answer = game.look();
	while (not game.finished) {
		string command = input_box("The Lost Crown", answer);
		if (command == "") break; // Cancelled or empty: stop playing.
		answer = game.handle(command);
	}
	alert("The Lost Crown", answer);
}
```

The class never prints or speaks anything itself. It takes a string and returns a string. Because of this, the same rules work with prepared commands, with an input box, or for a player who is connected over a network.

Here are some things to add, from easy to difficult:

1. A command `help` that lists the verbs.
2. "Did you mean...?" for unknown verbs, with the function `closest`.
3. A dark cellar that can only be entered with the lamp.
4. Saving and loading. You need the position, the bag and the items of each room. The Serialization Tutorial explains how to write them to a file.
5. Reading the rooms from a text file, so that somebody who doesn't program can write an adventure.

## Where to Read On

* The reference pages of the string, array, dictionary, grid and regexp classes list every method with an example.
* Math and Randomness for Games, the companion of this page, covers distances, directions and chance.

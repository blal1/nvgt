# Math and Randomness for Games

Where is the enemy? How far away is it, and should its sound come from the left? Does the arrow hit? What's in the treasure chest? Behind all these questions is a small amount of math, and always the same small amount. This page explains it from the beginning. You need to be able to add, multiply and read a simple NVGT program. You don't need to remember anything about angles from school, and nothing here depends on a picture.

As in Strings, Arrays and Dictionaries in Practice, every listing is a complete script with `#pragma console` that prints its results. Save it, and start it from a terminal with `nvgt` and the name of the file.

## 1. Positions

In a side scroller, one number is enough to say where something is. Call it `x`. If you stand at 10 and the enemy at 14, the enemy is 4 steps to the right, because 14 - 10 is 4. If the result is negative, it's on the left. The distance is the same number without the sign, which the function `abs` gives you.

This subtraction, **the other position minus my own**, is the most useful calculation in games. It answers "how do I get from here to there?". Keep the order in mind: target minus self.

On a flat map there are two numbers. Imagine standing in a large, empty square, facing north:

* `x` says how far east something is. To the east or right, x gets larger.
* `y` says how far north something is. Forward, y gets larger.

If there are floors or flying things, `z` is the height. NVGT's sound functions and its other tools for game worlds use the same directions.

```nvgt
#pragma console
string offset_text(double px, double py, double tx, double ty) {
	double dx = tx - px, dy = ty - py; // Target minus self.
	string result;
	if (dy > 0) result = dy + " north";
	else if (dy < 0) result = abs(dy) + " south";
	if (dx != 0 and dy != 0) result += ", ";
	if (dx > 0) result += dx + " east";
	else if (dx < 0) result += abs(dx) + " west";
	return result == "" ? "right here" : result;
}
void main() {
	println(offset_text(10, 10, 14, 13));
	println(offset_text(10, 10, 10, 2));
	println(offset_text(10, 10, 7, 10));
	println(offset_text(10, 10, 10, 10));
}
```

It prints:

	3 north, 4 east
	8 south
	3 west
	right here

For a game with tiles this is often the best thing to say. A player can act on "3 north, 4 east" directly.

## 2. Distance

Suppose something is 3 steps north and 4 steps east. Along the streets of a city you'd walk 7 steps. A bird flies straight and needs only 5. Which of them is "the distance" depends on your game.

* **Walking distance** without diagonals: add both parts, `abs(dx) + abs(dy)`.
* **Walking distance with diagonal steps**, as a king moves on a chessboard: the larger of the two parts.
* **Straight distance**, for sounds, shots and explosions: multiply each part by itself, add the results and take the square root. Here that's 9 plus 16, which is 25, and the square root of 25 is 5. The function `hypot` does all of this in one step and takes two or three parts.

```nvgt
#pragma console
void main() {
	double dx = 4, dy = 3;
	println("Streets: " + (abs(dx) + abs(dy)));
	println("King: " + (abs(dx) > abs(dy) ? abs(dx) : abs(dy)));
	println("Straight: " + hypot(dx, dy));
	println("With 12 steps of height as well: " + hypot(dx, dy, 12.0));
	double range = 6;
	println("In range: " + (hypot(dx, dy) <= range));
}
```

It prints:

	Streets: 7
	King: 4
	Straight: 5
	With 12 steps of height as well: 13
	In range: true

A common mistake is to check `abs(dx) <= range and abs(dy) <= range` for an explosion. This describes a square, and in its corners something is hit that is almost one and a half times as far away as the range.

## 3. Directions as Headings

Turn on the spot in the empty square. You start facing north and turn right until you face north again. This full turn is divided into 360 degrees. After a quarter of a turn, at 90, you face east. South is 180 and west is 270. The number is called a heading, and it always counts to the right, as on a compass.

Clock directions are the same thing with bigger units. There are 12 hours in a full turn, so each hour is 30 degrees: 3 o'clock is 90 degrees.

### One step in any direction

If you walk one step at heading 0, y grows by 1 and x stays the same. At heading 90, x grows by 1 and y stays the same. What about heading 45, exactly in between? You move a little east and a little north. It can't be half a step each, though: with `hypot(0.5, 0.5)`, that would only be a distance of about 0.71. It has to be about 0.71 each, so that the distance is 1 again.

Two functions know the right amounts for every heading:

* **`sin`** tells you how much of the step goes east.
* **`cos`** tells you how much of the step goes north.

A negative result means west or south. That is really all you need to know about them for now. To walk 5 steps, multiply both by 5.

There is one complication. These functions don't count in degrees, but in radians, where a full turn is 2 times pi, about 6.283. You don't have to think in radians. Convert when you call the functions, and use degrees everywhere else. NVGT has no built-in constant for pi, so define your own.

```nvgt
#pragma console
const double PI = 3.14159265358979;
double radians(double degrees) {
	return degrees * PI / 180;
}
void show_step(double heading) {
	double east = sin(radians(heading)), north = cos(radians(heading));
	println("Heading " + heading + ": east " + format_float(east, "", 0, 2) + ", north " + format_float(north, "", 0, 2));
}
void main() {
	show_step(0);
	show_step(45);
	show_step(90);
	show_step(135);
	show_step(225);
	double x = 100, y = 100, heading = 30;
	x += sin(radians(heading)) * 10;
	y += cos(radians(heading)) * 10;
	println("After 10 steps at heading 30: " + round(x, 2) + ", " + round(y, 2));
}
```

It prints:

	Heading 0: east 0.00, north 1.00
	Heading 45: east 0.71, north 0.71
	Heading 90: east 1.00, north 0.00
	Heading 135: east 0.71, north -0.71
	Heading 225: east -0.71, north -0.71
	After 10 steps at heading 30: 105, 108.66

Math books start at the east and count to the left, so there `cos` belongs to x and `sin` to y. If you copy a formula from somewhere and your character walks sideways, this is the reason. With compass headings it's always sin for x and cos for y.

### Which way is it?

The opposite question is: the target is 4 east and 3 north, so which heading leads there? The function `atan2` answers it. For compass headings, give it the east part first and the north part second. The result is in radians, from minus half a turn to plus half a turn, so convert it and add 360 if it's negative.

```nvgt
#pragma console
const double PI = 3.14159265358979;
double heading_to(double px, double py, double tx, double ty) {
	double heading = atan2(tx - px, ty - py) * 180 / PI;
	return heading < 0 ? heading + 360 : heading;
}
string compass(double heading) {
	string[] names = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"};
	return names[int(round(heading / 45, 0)) % 8];
}
void main() {
	println(round(heading_to(0, 0, 4, 3), 1));
	println(compass(heading_to(0, 0, 4, 3)));
	println(compass(heading_to(0, 0, 0, -5)));
	println(compass(heading_to(0, 0, -1, 10)));
	println(compass(350));
}
```

It prints:

	53.1
	northeast
	south
	north
	north

The function `compass` divides the circle into eight parts of 45 degrees. Rounding finds the nearest one. A heading of 350 is rounded to number 8, and the remainder `% 8` turns that into 0, which is north again.

### Turning, and the shortest way round

A player who turns right from 350 by 20 degrees should face 10, not 370. Bringing a number back into its range is called wrapping. The function `fmod` gives the remainder of a division, but keeps the sign, so a negative result needs another 360.

Subtracting headings has a similar problem. From 350 to 10 it's only 20 degrees to the right, but 10 - 350 is -340. The function `remainder` solves this. With 360 as its second argument, it always returns the shortest turn, between -180 and 180. A negative result means to the left.

```nvgt
#pragma console
double wrap_heading(double heading) {
	heading = fmod(heading, 360.0);
	return heading < 0 ? heading + 360 : heading;
}
double turn_needed(double from, double to) {
	return remainder(to - from, 360.0);
}
string relative(double facing, double target) {
	double turn = turn_needed(facing, target);
	double amount = abs(turn);
	if (amount <= 10) return "ahead";
	if (amount >= 170) return "behind you";
	return round(amount, 0) + " degrees to the " + (turn < 0 ? "left" : "right");
}
string clock_direction(double facing, double target) {
	int hour = int(round(wrap_heading(target - facing) / 30, 0)) % 12;
	return (hour == 0 ? 12 : hour) + " o'clock";
}
void main() {
	println(wrap_heading(350 + 20));
	println(wrap_heading(10 - 20));
	println(turn_needed(350, 10));
	println(turn_needed(10, 350));
	println(relative(350, 10));
	println(relative(90, 45));
	println(relative(0, 175));
	println(clock_direction(90, 0));
	println(clock_direction(90, 100));
}
```

It prints:

	10
	350
	20
	-20
	20 degrees to the right
	45 degrees to the left
	behind you
	9 o'clock
	12 o'clock

These few functions are enough for a first person game: `heading_to` finds the direction of the target on the map, and `relative` translates it for a player who faces some other way. The include rotation.nvgt contains ready-made versions of many of these calculations, such as `move`, `calculate_x_y_angle` and `get_2d_distance`. It uses the same headings.

## 4. Vectors: Several Numbers in One

Passing around x, y and z separately becomes tedious. A `vector` holds all three. Adding two vectors adds each of the parts, and the rule "target minus self" needs only one minus sign.

```nvgt
#pragma console
void main() {
	vector player(10, 10, 0);
	vector enemy(14, 13, 0);
	vector way = enemy - player;
	println("Way: " + way.x + ", " + way.y);
	println("Distance: " + way.length());
	vector step = way.normalized();
	println("One step: " + round(step.x, 2) + ", " + round(step.y, 2) + ", length " + round(step.length(), 2));
	player += step * 2;
	println("After two steps, the distance is " + round((enemy - player).length(), 2));
}
```

It prints:

	Way: 4, 3
	Distance: 5
	One step: 0.8, 0.6, length 1
	After two steps, the distance is 3

`normalized` keeps the direction and makes the length 1. Such a vector means "one step that way", and you can multiply it by any distance. It has one weakness: if player and enemy are at the same place, there is no direction, and the result contains invalid numbers that spread to everything they touch. Check that the length isn't 0 first. The next program does.

To move by a heading, build the step from `sin` and `cos`: `vector(sin(h), cos(h), 0)`.

### Is it in front of me?

The method `dot` compares two directions. If both have the length 1, the result is 1 for the same direction, 0 for a right angle and -1 for opposite directions. An enemy is in front of the player if `facing.dot(way)` is above 0. You don't need any angles for this, so it's a quick test for "can the guard see me?".

```nvgt
#pragma console
bool can_see(const vector&in guard, const vector&in facing, const vector&in target, double range) {
	vector way = target - guard;
	if (way.length() > range) return false;
	if (way.length() == 0) return true;
	return facing.dot(way.normalized()) > 0.5; // 60 degrees to each side.
}
void main() {
	vector guard(0, 0, 0), north(0, 1, 0);
	println(can_see(guard, north, vector(0, 5, 0), 10));
	println(can_see(guard, north, vector(2, 5, 0), 10));
	println(can_see(guard, north, vector(5, 1, 0), 10));
	println(can_see(guard, north, vector(0, -5, 0), 10));
	println(can_see(guard, north, vector(0, 50, 0), 10));
}
```

It prints:

	true
	true
	false
	false
	false

## 5. Moving at a Constant Speed

If a character moves by a fixed amount in every round of the loop, a faster computer makes a faster character. Instead, state the speed in steps per second, measure how much time has passed and multiply. At 4 steps per second, a quarter of a second is worth one step.

```nvgt
#pragma console
class walker {
	vector position;
	double speed; // Steps per second.
	walker(vector position, double speed) {
		this.position = position;
		this.speed = speed;
	}
	// Moves toward the target and returns true upon arrival.
	bool move_toward(const vector&in target, double seconds) {
		vector way = target - position;
		double step = speed * seconds;
		if (way.length() <= step) {
			position = target;
			return true;
		}
		position += way.normalized() * step;
		return false;
	}
}
double simulate(double seconds_per_round) {
	walker w(vector(0, 0, 0), 4);
	double time = 0;
	while (not w.move_toward(vector(6, 8, 0), seconds_per_round)) time += seconds_per_round;
	return time + seconds_per_round;
}
void main() {
	println("Slow computer: " + round(simulate(0.1), 1) + " seconds");
	println("Fast computer: " + round(simulate(0.005), 1) + " seconds");
}
```

It prints:

	Slow computer: 2.5 seconds
	Fast computer: 2.5 seconds

The distance is 10 and the speed is 4, so 2.5 seconds is right for both. The test `way.length() <= step` does two jobs. It stops the walker from running past the target and trembling around it, and it handles the case that both are at the same place, so that `normalized` never gets a length of 0.

In a real loop, a timer measures the time:

```nvgt
#pragma console
void main() {
	double position = 0;
	timer frame;
	timer total;
	while (total.elapsed < 500) {
		wait(5);
		double seconds = frame.elapsed / 1000.0; // With a decimal point, or the fraction is lost.
		frame.restart();
		position += 4 * seconds;
	}
	println(abs(position - 2) < 0.2 ? "About 2 steps in half a second." : "Unexpected: " + position);
}
```

It prints:

	About 2 steps in half a second.

One more trap concerns keys. When the player holds up and right together and you add a full step for each, the diagonal step has the length 1.41, and running diagonally becomes the fastest way to travel. Put the direction into a vector first, and normalize it if its length isn't 0.

## 6. Limits, Blending and Smoothing

### clamp

`clamp` keeps a value between a smallest and a largest one. Health, volumes and positions all need it.

### lerp

`lerp` finds a point between two values. The third argument says how far to go: 0 is the first value, 1 the second and 0.5 the middle. You can translate any range into another one with it. A typical case is turning a distance into a volume or a pitch.

```nvgt
#pragma console
double map_range(double value, double from_low, double from_high, double to_low, double to_high) {
	double part = clamp((value - from_low) / (from_high - from_low), 0.0, 1.0);
	return lerp(to_low, to_high, part);
}
void main() {
	int health = 30;
	health = int(clamp(health - 50, 0, 100));
	println("Health: " + health);
	println(lerp(10.0, 20.0, 0.25));
	// A radar that beeps faster the closer the target is: 100 milliseconds at 0 steps, 1000 at 50.
	double[] distances = {0, 10, 25, 50, 80};
	foreach (double distance : distances) println(distance + " steps: every " + map_range(distance, 0, 50, 100, 1000) + " milliseconds");
}
```

It prints:

	Health: 0
	12.5
	0 steps: every 100 milliseconds
	10 steps: every 280 milliseconds
	25 steps: every 550 milliseconds
	50 steps: every 1000 milliseconds
	80 steps: every 1000 milliseconds

### Smooth changes

If the pitch of an engine jumps from one value to another, it sounds like a machine with a loose wire. A simple remedy is to move a certain part of the remaining way in each round. The change starts quickly and becomes slower as it gets close. The part has to depend on the time, or again the speed of the computer decides. The function `exp` gives the right amount.

```nvgt
#pragma console
// quickness: about how many times per second the remaining difference shrinks to a third.
double smooth(double current, double target, double quickness, double seconds) {
	return lerp(target, current, exp(-quickness * seconds));
}
double after_one_second(int rounds) {
	double pitch = 100;
	for (int i = 0; i < rounds; i++) pitch = smooth(pitch, 200, 3, 1.0 / rounds);
	return pitch;
}
void main() {
	double pitch = 100;
	for (int i = 1; i <= 4; i++) {
		pitch = smooth(pitch, 200, 3, 0.25);
		println("After " + (i * 0.25) + " seconds: " + round(pitch, 1));
	}
	println("In 10 rounds: " + round(after_one_second(10), 1) + ", in 200 rounds: " + round(after_one_second(200), 1));
}
```

It prints:

	After 0.25 seconds: 152.8
	After 0.5 seconds: 177.7
	After 0.75 seconds: 189.5
	After 1 seconds: 195
	In 10 rounds: 195, in 200 rounds: 195

The value never quite arrives. When the difference is too small to hear, set it to the target.

If a change should take an exact time instead, such as a fade of two seconds, remember the start value and use `lerp(start, end, clamp(elapsed / 2000.0, 0.0, 1.0))`.

## 7. Chance

`random(1, 6)` returns a whole number from 1 to 6. Both ends are included, and each result is equally likely. Three relatives cover other needs: `random_bool(30)` is true in 30 out of 100 cases, `random_float()` gives a fraction from 0 up to but not including 1, and the method `random` of an array picks one of its items.

You don't have to prepare anything. NVGT starts its generator differently each time the program runs. The programs below create a generator of their own with a fixed seed. That way they print the same results for you as they do here. Section 11 explains seeds, and in your game you can simply use the global functions.

### Dice and how they feel

One die with 12 sides and two dice with 6 sides both reach 12. They play very differently, though. The program counts how often each total comes up in 36000 throws.

```nvgt
#pragma console
int roll(random_pcg@ dice, int count, int sides) {
	int total = 0;
	for (int i = 0; i < count; i++) total += dice.range(1, sides);
	return total;
}
void main() {
	random_pcg dice(7);
	int[] one(13), two(13);
	for (int i = 0; i < 36000; i++) {
		one[roll(dice, 1, 12)]++;
		two[roll(dice, 2, 6)]++;
	}
	for (int total = 1; total <= 12; total++) println("%0: one die %1, two dice %2".format(total, one[total], two[total]));
}
```

It prints:

	1: one die 3031, two dice 0
	2: one die 2973, two dice 1024
	3: one die 2974, two dice 1974
	4: one die 3029, two dice 2926
	5: one die 3027, two dice 3970
	6: one die 2983, two dice 4841
	7: one die 3021, two dice 5993
	8: one die 3047, two dice 5086
	9: one die 3070, two dice 4065
	10: one die 2919, two dice 3061
	11: one die 2968, two dice 2052
	12: one die 2958, two dice 1008

With one die, every total comes up about 3000 times. With two, a 7 is about six times as common as a 2, because there are six ways to throw a 7 but only one way to throw a 2. Use a single random number when anything should be possible, and the sum of several for things that are usually average, such as the damage of a sword. The more dice you add up, the rarer the extremes become.

### Does it hit?

```nvgt
#pragma console
void main() {
	random_pcg rng(3);
	int hits = 0, criticals = 0, damage = 0;
	for (int i = 0; i < 1000; i++) {
		if (not rng.next_bool(75)) continue; // 75 percent of the attacks hit.
		hits++;
		int strike = rng.range(1, 6) + rng.range(1, 6);
		if (rng.next_bool(10)) { // 10 percent of these do double damage.
			criticals++;
			strike *= 2;
		}
		damage += strike;
	}
	println("%0 hits, %1 critical, %2 damage per attack on average".format(hits, criticals, round(damage / 1000.0, 2)));
}
```

It prints:

	735 hits, 78 critical, 5.71 damage per attack on average

A loop like this is the easiest way to balance a game. You don't need any theory: let the computer fight a thousand times and look at the average. Here you'd expect 7 damage per hit, 10 percent more for the critical ones, and three quarters of that because of the misses, about 5.8.

## 8. Weighted Choices and Loot Tables

Often some results should be more common than others. Give each a weight. Imagine a row of 100 numbered tickets: 70 belong to the rat, 25 to the wolf and 5 to the dragon. Draw a ticket and see whose it is. In code, you walk along the row and subtract the tickets of each owner until you've reached the one that was drawn.

```nvgt
#pragma console
class weighted_table {
	string[] names;
	int[] weights;
	int total = 0;
	void add(const string&in name, int weight) {
		if (weight < 1) return;
		names.insert_last(name);
		weights.insert_last(weight);
		total += weight;
	}
	string pick(random_pcg@ rng) const {
		if (total == 0) return "";
		int ticket = rng.range(1, total);
		foreach (int weight, int i : weights) {
			if (ticket <= weight) return names[i];
			ticket -= weight;
		}
		return ""; // Never reached.
	}
}
void main() {
	weighted_table monsters;
	monsters.add("rat", 70);
	monsters.add("wolf", 25);
	monsters.add("dragon", 5);
	random_pcg rng(1);
	dictionary counts;
	for (int i = 0; i < 10000; i++) {
		string name = monsters.pick(rng);
		int n;
		counts.get(name, n, 0);
		counts[name] = n + 1;
	}
	foreach (string name : monsters.names) println(name + ": " + int(counts[name]));
}
```

It prints:

	rat: 6995
	wolf: 2486
	dragon: 519

The weights don't have to add up to 100. Weights of 14, 5 and 1 give the same result. This means that you can add another monster without changing the others.

### A treasure chest

A loot table goes one step further: a chest contains several things, some of them always, and "nothing" is one of the possible results. An entry can also have an amount from a range.

```nvgt
#pragma console
class loot {
	string name;
	int weight, minimum, maximum;
	loot(string name, int weight, int minimum = 1, int maximum = 1) {
		this.name = name;
		this.weight = weight;
		this.minimum = minimum;
		this.maximum = maximum;
	}
}
loot@ pick(loot@[]@ table, random_pcg@ rng) {
	int total = 0;
	foreach (loot@ entry : table) total += entry.weight;
	int ticket = rng.range(1, total);
	foreach (loot@ entry : table) {
		if (ticket <= entry.weight) return entry;
		ticket -= entry.weight;
	}
	return null;
}
string open_chest(loot@[]@ table, int draws, random_pcg@ rng) {
	dictionary found = {{"gold", rng.range(5, 15)}}; // There's always some gold.
	for (int i = 0; i < draws; i++) {
		loot@ entry = pick(table, rng);
		if (entry.name == "") continue; // Bad luck.
		int have;
		found.get(entry.name, have, 0);
		found[entry.name] = have + rng.range(entry.minimum, entry.maximum);
	}
	string[]@ names = found.get_keys();
	names.sort_ascending();
	string[] parts;
	foreach (string name : names) parts.insert_last(int(found[name]) + " " + name);
	return join(parts, ", ");
}
void main() {
	loot@[] wooden = {loot("", 40), loot("arrow", 35, 3, 8), loot("potion", 20), loot("ruby", 5)};
	random_pcg rng(11);
	for (int i = 1; i <= 5; i++) println("Chest %0: %1".format(i, open_chest(wooden, 3, rng)));
}
```

It prints:

	Chest 1: 13 gold
	Chest 2: 5 gold
	Chest 3: 8 arrow, 13 gold, 1 potion, 1 ruby
	Chest 4: 13 arrow, 9 gold
	Chest 5: 5 arrow, 7 gold, 1 potion

## 9. Shuffling

To mix a deck of cards or the order of questions, call `shuffle`. Every order is equally likely. Then take the cards from the end, one after another. No card can come up twice, which is difficult to guarantee if you pick random cards from a full deck.

```nvgt
#pragma console
void main() {
	string[] deck;
	string[] suits = {"hearts", "spades"};
	string[] values = {"jack", "queen", "king"};
	foreach (string suit : suits) {
		foreach (string value : values) deck.insert_last(value + " of " + suit);
	}
	random_pcg rng(5);
	deck.shuffle(rng);
	while (deck.length() > 0) {
		println(deck[-1]);
		deck.remove_last();
	}
}
```

It prints:

	king of hearts
	king of spades
	jack of spades
	jack of hearts
	queen of spades
	queen of hearts

## 10. When Chance Feels Wrong

Real chance produces streaks. In a game with four footstep sounds, the same one is played twice in a row every fourth time, and it's noticeable immediately. Players also feel cheated when a chance of 20 percent fails fifteen times, although this is bound to happen to someone. There are three common remedies.

**Never the same twice.** Choose among the others by drawing one number fewer and stepping over the last result.

**A shuffled bag.** Put everything into a bag, take things out in random order and refill it when it's empty. Everything comes up equally often, and long gaps are impossible.

**A growing chance.** Raise the chance a little after each failure and reset it after a success.

```nvgt
#pragma console
class no_repeat {
	int last = -1;
	int next(int count, random_pcg@ rng) { // From 0 to count - 1. count must be at least 2.
		int result;
		if (last < 0) result = rng.range(0, count - 1);
		else {
			result = rng.range(0, count - 2);
			if (result >= last) result++;
		}
		last = result;
		return result;
	}
}
class shuffle_bag {
	string[] content, remaining;
	shuffle_bag(string[]@ content) {
		this.content = content;
	}
	string next(random_pcg@ rng) {
		if (remaining.length() == 0) {
			remaining = content;
			remaining.shuffle(rng);
		}
		string result = remaining[-1];
		remaining.remove_last();
		return result;
	}
}
class growing_chance {
	int start, increase, chance;
	growing_chance(int start, int increase) {
		this.start = start;
		this.increase = increase;
		chance = start;
	}
	bool test(random_pcg@ rng) {
		bool success = rng.next_bool(chance);
		chance = success ? start : chance + increase;
		return success;
	}
}
void main() {
	random_pcg rng(2);
	no_repeat footsteps;
	string text;
	for (int i = 0; i < 12; i++) text += footsteps.next(4, rng) + " ";
	println("Footsteps: " + text);

	shuffle_bag pieces({"line", "square", "corner"});
	text = "";
	for (int i = 0; i < 9; i++) text += pieces.next(rng) + " ";
	println("Pieces: " + text);

	growing_chance rare(5, 5);
	int longest = 0, current = 0, successes = 0;
	for (int i = 0; i < 10000; i++) {
		current++;
		if (not rare.test(rng)) continue;
		successes++;
		if (current > longest) longest = current;
		current = 0;
	}
	println("%0 successes, longest wait %1 attempts".format(successes, longest));
}
```

It prints:

	Footsteps: 1 2 0 3 0 3 1 2 1 2 0 1
	Pieces: square corner line corner line square square corner line
	1884 successes, longest wait 16 attempts

A bag can still repeat something at the moment when it's refilled: the last item of one bag may be the first of the next. If that matters, swap the two ends of the new bag in this case.

With the growing chance, a success is certain after 20 attempts at the latest, because the chance has reached 100 percent by then. On the other hand, successes are now much more frequent than the 5 percent you started with: the output above shows nearly 19 percent. Measure the real average in a loop like this one instead of guessing.

## 11. Seeds and Levels That Come Back

A computer doesn't throw real dice. A random generator is a calculation that produces a long series of numbers without a recognizable pattern. Where the series starts depends on a number called the seed. **The same seed always gives the same series.** This makes some attractive things possible:

* A world with thousands of rooms that fits in one number. You save the seed instead of the rooms.
* A daily challenge, where everybody gets the same level.
* Players who tell each other "try level 4711".
* Mistakes that can be reproduced, because you can write the seed to a log file.

Create a generator of your own for this, such as `random_pcg`, and use it for everything that belongs to the level.

```nvgt
#pragma console
string make_level(uint seed) {
	random_pcg rng(seed);
	string[] things = {"pit", "enemy", "coin", "wall"};
	string result;
	int position = 0;
	for (int i = 0; i < 5; i++) {
		position += rng.range(3, 9);
		result += (i > 0 ? ", " : "") + things.random(rng) + " at " + position;
	}
	return result;
}
void main() {
	println("Level 4711: " + make_level(4711));
	println("Level 4712: " + make_level(4712));
	println("Level 4711: " + make_level(4711));
}
```

It prints:

	Level 4711: enemy at 3, pit at 12, enemy at 17, coin at 24, coin at 33
	Level 4712: wall at 8, enemy at 15, wall at 18, pit at 26, pit at 35
	Level 4711: enemy at 3, pit at 12, enemy at 17, coin at 24, coin at 33

For this to work, the numbers have to be requested in exactly the same order each time. So keep the generator of the level apart from all others. If the same generator also decided which footstep sound to play, every step of the player would change the rest of the world. The effects of the game can use the global functions, which are independent of your generator.

If the player should get a new level, take the seed from `random_seed()` and show it, so that it can be shared. For a seed made from text, such as the name of the player, a simple calculation over the characters is enough:

```nvgt
#pragma console
uint seed_from_text(const string&in text) {
	uint seed = 5381;
	for (uint i = 0; i < text.length(); i++) seed = seed * 33 + character_to_ascii(text[i]);
	return seed;
}
void main() {
	println(seed_from_text("Mira") == seed_from_text("Mira"));
	println(seed_from_text("Mira") == seed_from_text("Mirb"));
}
```

It prints:

	true
	false

### Saving in the middle

A generator can write down where it is in its series. Save this text along with the game, and after loading, the dice continue as if nothing had happened. It also stops players from reloading until they like the result.

```nvgt
#pragma console
void main() {
	random_pcg rng(99);
	rng.range(1, 100);
	string saved = rng.get_state();
	string first = rng.range(1, 100) + " " + rng.range(1, 100);
	random_pcg loaded;
	if (not loaded.set_state(saved)) println("The saved state is damaged.");
	string second = loaded.range(1, 100) + " " + loaded.range(1, 100);
	println(first == second);
}
```

It prints:

	true

None of this is meant for secrets. Someone who knows the method can predict the numbers, so don't create passwords or keys with it. The Security section of the reference has functions for that.

## 12. Noise: Chance Without Jumps

Independent random numbers jump about. The height of a landscape, the strength of the wind or the flicker of a torch should change gradually: random, but similar to the moment before. Such a gentle random curve is called noise.

NVGT has no function for it, but a simple kind takes only a few lines. Choose a random value for each whole number, and blend between the two neighbours for everything in between. So that the values don't have to be stored, calculate each from the seed and its position.

```nvgt
#pragma console
// A random value from 0 to 1 that depends only on the seed and the position.
double value_at(uint seed, int position) {
	uint h = seed + uint(position) * 374761393;
	h = (h ^ (h >> 13)) * 1274126177;
	h = h ^ (h >> 16);
	return (h % 10000) / 9999.0;
}
double noise(uint seed, double position) {
	double left = floor(position);
	double part = position - left;
	part = part * part * (3 - 2 * part); // Start and end each piece gently.
	return lerp(value_at(seed, int(left)), value_at(seed, int(left) + 1), part);
}
void main() {
	string heights;
	for (int x = 0; x <= 16; x++) heights += int(round(noise(8, x / 4.0) * 20, 0)) + " ";
	println("Heights: " + heights);
	double largest = 0;
	for (int i = -5000; i < 5000; i++) {
		double change = abs(noise(8, (i + 1) / 100.0) - noise(8, i / 100.0));
		if (change > largest) largest = change;
	}
	println("Largest change in one hundredth: " + (largest < 0.016 ? "tiny" : "too large"));
}
```

It prints:

	Heights: 5 7 12 16 18 16 14 11 10 11 12 13 14 12 7 3 1
	Largest change in one hundredth: tiny

The heights go up and down without jumping. Dividing the position by 4 stretches the curve, so that a hill is several steps wide. A larger number makes the land smoother. For something more natural, add a second noise with another seed, twice the detail and half the strength.

For wind, use the time instead of the position, such as `noise(seed, clock.elapsed / 2000.0)`, and turn the result into a volume with `lerp`. Because the value depends only on the seed and the position, you can ask for any place in any order. A landscape that is thousands of steps wide needs no memory at all, and it's still the same when the player returns.

## 13. Putting It Together: a Treasure Hunt

The last program combines headings, distances, wrapping and a seeded world into the core of a game. A treasure and three traps are hidden in a field. The player turns and walks, and gets told the direction of the treasure relative to where they face. So that it can run by itself, a simple automatic player decides what to do, which is also a way to find out whether every level can be won.

```nvgt
#pragma console
const double PI = 3.14159265358979;
class hunt {
	vector player, treasure;
	vector[] traps;
	double heading = 0;
	int steps = 0, health = 3;

	hunt(uint seed) {
		random_pcg rng(seed);
		player = vector(50, 50, 0);
		treasure = place(rng, 25);
		for (int i = 0; i < 3; i++) traps.insert_last(place(rng, 10));
	}
	// A place in the field that is at least the given distance away from the start.
	vector place(random_pcg@ rng, double minimum) {
		vector result;
		do {
			result = vector(rng.range(0, 100), rng.range(0, 100), 0);
		} while ((result - player).length() < minimum);
		return result;
	}
	void turn(double degrees) {
		heading = fmod(heading + degrees, 360.0);
		if (heading < 0) heading += 360;
	}
	string walk(int count) {
		double h = heading * PI / 180;
		for (int i = 0; i < count; i++) {
			player += vector(sin(h), cos(h), 0);
			player.x = clamp(player.x, 0, 100);
			player.y = clamp(player.y, 0, 100);
			steps++;
			for (int t = int(traps.length()) - 1; t >= 0; t--) {
				if ((traps[t] - player).length() >= 2) continue;
				traps.remove_at(t);
				health--;
				return "A trap snaps shut! Health: " + health + ".";
			}
			if (found()) break;
		}
		return "You walk.";
	}
	double distance() const {
		return (treasure - player).length();
	}
	bool found() const {
		return distance() < 2;
	}
	// How far to turn to face the treasure, from -180 on the left to 180 on the right.
	double bearing() const {
		vector way = treasure - player;
		return remainder(atan2(way.x, way.y) * 180 / PI - heading, 360.0);
	}
	string hint() const {
		double b = bearing();
		string side = abs(b) < 15 ? "ahead" : (abs(b) > 165 ? "behind you" : (b < 0 ? "to the left" : "to the right"));
		return "The treasure is " + side + ", " + round(distance(), 0) + " steps away.";
	}
}
bool play(uint seed, bool talk) {
	hunt game(seed);
	while (not game.found() and game.health > 0 and game.steps < 500) {
		if (talk) println(game.hint());
		// The automatic player can only turn by multiples of 30 degrees.
		game.turn(round(game.bearing() / 30, 0) * 30);
		string result = game.walk(10);
		if (talk) println(result);
	}
	if (talk) println(game.found() ? "Found after " + game.steps + " steps!" : "The hunt is over.");
	return game.found();
}
void main() {
	play(2, true);
	int won = 0;
	for (int seed = 1; seed <= 200; seed++) if (play(seed, false)) won++;
	println("The automatic player won " + won + " of 200 levels.");
}
```

It prints:

	The treasure is to the right, 33 steps away.
	You walk.
	The treasure is ahead, 23 steps away.
	You walk.
	The treasure is to the right, 13 steps away.
	You walk.
	The treasure is to the left, 4 steps away.
	A trap snaps shut! Health: 2.
	The treasure is to the right, 3 steps away.
	You walk.
	Found after 32 steps!
	The automatic player won 200 of 200 levels.

To turn this into a game that you play, replace the automatic player with keys: the left and right arrows call `turn(-30)` and `turn(30)`, the up arrow calls `walk(1)`. Replace the hint with a sound at the position of the treasure. The sound functions of NVGT take the same coordinates and a rotation in degrees, so the player hears where to go and `hint` can become an extra for a key.

Some ideas for extending it:

1. Let the traps tick. A sound that gets faster with `map_range` warns of the closest one.
2. Put a loot table into the treasure chest.
3. Add a guard that uses `can_see`, and that walks toward the player with `move_toward`.
4. Ask for the number of the level at the start, so that two players can compare their steps.

## A Short Summary

* The way to something is target minus self. `hypot` or `length` gives the distance.
* With compass headings: x changes by `sin`, y by `cos`, and `atan2(dx, dy)` finds the heading.
* Convert degrees to radians only when calling these functions.
* Use `remainder(difference, 360.0)` for the shortest turn.
* Multiply speeds by the time that has passed.
* Never normalize a vector of length 0.
* Use one seeded generator for the level and another for everything else.
* If you want to know how likely something is, let the computer try it ten thousand times.

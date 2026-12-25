# Object Oriented Programming for Games

You know variables, functions and arrays, and you have written a few classes. Your programs work, but as they grow, every change breaks something else. This page is about organizing larger games so that this doesn't happen. It explains classes, inheritance, interfaces, handles and events, and above all when to use which.

It assumes that you have read the Game Development Tutorial. The exact rules of the language are in the AngelScript Language Reference.

## The Game We Are Building

One game grows through the whole page. It is called Night Watch. You guard a dark corridor with a stick in your hand. Rats and ghosts come from both ends, and you hear them approach. You turn towards them and strike when they are close. Now and then a bandage lies somewhere and beeps. If you survive all the monsters of the night, you have won.

Most steps are small console programs that you can run on their own. They print text instead of playing sounds, so that you can see exactly what happens. At the end you get the complete game with sounds and speech. It needs no sound files.

## Why Classes?

Without classes, you could store the monsters in arrays that belong together:

```NVGT
string[] monster_names = {"rat", "ghost"};
int[] monster_health = {10, 15};
int[] monster_positions = {0, 20};
```

The rat is number 0 in all three arrays. This works until you remove a monster and forget one of the arrays, or sort one and not the others. Nothing in the program says that these arrays belong together. Only you know it.

A class says it. It defines a new type that contains everything about one monster, the data as well as the functions that work with them:

```NVGT
#pragma console

class monster {
	string name;
	int health;
	int position;

	monster(string name, int health, int position) {
		this.name = name;
		this.health = health;
		this.position = position;
	}

	void hurt(int amount) {
		health -= amount;
		if (health < 0) health = 0;
	}

	bool is_alive() const { return health > 0; }
}

void main() {
	monster rat("rat", 10, 0);
	monster ghost("ghost", 15, 20);
	rat.hurt(25);
	println(rat.name + ": " + rat.health + ", alive: " + rat.is_alive()); // rat: 0, alive: false
	println(ghost.name + ": " + ghost.health); // ghost: 15
}
```

Some words that you will meet everywhere:

* The class is the plan. `monster` exists once, in your text.
* An object, also called an instance, is a thing built from the plan. `rat` and `ghost` are two objects, each with its own values.
* Properties are the variables in an object, methods are its functions.
* The constructor is the method that sets up a new object. It has the name of the class. A good constructor leaves nothing half finished: whoever has a monster knows that it has a name and some health.

The `const` after `is_alive()` promises that the method doesn't change the object. Get used to writing it for methods that only answer a question. The compiler then checks that you keep the promise, and the method can also be called where only reading is allowed.

## Encapsulation: Protecting the Rules

A game has rules such as "health is never below 0" and "a dead monster can't be hurt again". The method `hurt` knows them. But somewhere else in the program somebody may write `rat.health -= 50;`, and all of the rules are bypassed. In a program with 3000 lines, that somebody is you, two months later.

So hide the property, and let everybody go through methods:

```NVGT
#pragma console

class monster {
	string name;
	private int hp;

	monster(string name, int health) {
		this.name = name;
		hp = health;
	}

	// Can be read like a variable, but not changed from outside.
	int health {
		get const { return hp; }
	}

	bool is_alive() const { return hp > 0; }

	void hurt(int amount) {
		if (!is_alive() or amount <= 0) return;
		hp -= amount;
		if (hp < 0) hp = 0;
		println(name + (is_alive() ? " has " + hp + " health left." : " dies."));
	}
}

void main() {
	monster rat("The rat", 10);
	rat.hurt(4); // The rat has 6 health left.
	rat.hurt(4); // The rat has 2 health left.
	rat.hurt(4); // The rat dies.
	rat.hurt(4); // Nothing. It is dead already.
	println(rat.health); // 0
	// rat.health = 100; // Error: there is no way to set it.
	// rat.hp = 100; // Error: hp is private.
}
```

`private` means that only the methods of this class can use the member. `health` is a virtual property: it looks like a variable, but reading it calls the code after `get`. Because there is no `set`, it is read-only.

This is called encapsulation. Its value isn't secrecy but certainty. If health is wrong, the mistake must be in this class, since nobody else can touch `hp`. And if you decide that every hit makes a sound, there is one place for it.

You don't have to hide everything. A name that nobody has a reason to protect can stay public. Ask yourself: is there a rule that must always be true for this value? If so, make it private.

### Tell, Don't Ask

Compare these two ways to let a player use a potion:

```
if (hero.potions > 0 and hero.health < 100) {
	hero.potions--;
	hero.health += 30;
	if (hero.health > 100) hero.health = 100;
}
```

```
hero.drink_potion();
```

In the first one, the caller must know everything about potions. If you drink in three places, this code exists three times. In the second, the hero knows. When you notice that you read several properties of an object, decide something, and write them back, the code probably belongs into a method of that object.

## Handles: Objects That Know Each Other

A monster must know whom it attacks. So one object needs access to another, not to a copy of it. This is what handles are for. A handle, written with `@`, refers to an existing object:

```NVGT
#pragma console

class fighter {
	string name;
	int health = 30;
	fighter@ target; // Whom this one attacks, or null.

	fighter(string name) { this.name = name; }

	void attack() {
		if (target is null) {
			println(name + " looks around.");
			return;
		}
		target.health -= 5;
		println(name + " hits " + target.name + ", who has " + target.health + " left.");
	}
}

void main() {
	fighter hero("The hero"), rat("the rat");
	rat.attack(); // the rat looks around.
	@rat.target = hero;
	rat.attack(); // the rat hits The hero, who has 25 left.
	println(hero.health); // 25
	@rat.target = null;
	rat.attack(); // the rat looks around.
}
```

Three rules cover most situations:

1. To change what a handle refers to, write the `@`: `@rat.target = hero;`. Without it you would copy the object, or get the exception "Null pointer access" if the handle is null.
2. Before you use a handle that may be null, test it with `is null` or `!is null`.
3. Pass objects to functions as handles, as in `void attack(fighter@ other)`. Otherwise the function receives a copy, and hurting a copy hurts nobody.

### Who Owns What?

An object lives for as long as at least one handle or variable refers to it. In a game, it helps to decide for each object who its owner is. The world owns the monsters: it keeps them in an array, and when it removes one, that monster is out of the game. A `target` is only a visitor. It knows the other one, but shouldn't decide about its life.

This leads to a typical mistake. The world removes a dead rat from its array, but a ghost still has a handle to it in `target`. The rat isn't destroyed. The ghost continues to attack an invisible, dead rat. There are two remedies:

* Ask before each use whether the target is still alive: `if (target is null or !target.is_alive())`. This is simple, and enough in most games.
* Use a `weakref`, which refers to an object without keeping it alive. When the last real handle is gone, it gives null.

```NVGT
#pragma console

class creature {
	string name;
	creature(string name) { this.name = name; }
}

void main() {
	creature@ rat = creature("rat"); // The owner.
	weakref<creature> target;
	@target = rat; // Only a visitor.

	creature@ t = target.get();
	if (t !is null) println("The target is the " + t.name + ".");
	@t = null; // Give back the handle that get returned.

	@rat = null; // The owner lets go, and the rat is destroyed.
	println(target.get() is null); // true
}
```

If two objects have handles to each other, such as a world to its monsters and the monsters to their world, both keep each other alive. NVGT has a garbage collector that finds such circles sooner or later, so this isn't a disaster. But it is tidier to cut the connection yourself when a monster leaves the world. Night Watch does this in its method `leave`. Memory Management Information explains the details.

## Inheritance: Different Kinds of the Same Thing

Rats and ghosts have a lot in common. Both have health, a position, and walk towards the hero. But a rat is quick and weak, and a ghost is slow and strong, and a stick goes halfway through it. Copying the class and changing the copy would mean that every mistake has to be repaired twice.

With inheritance you write the common part once, in a base class, and derive the special kinds from it:

```NVGT
#pragma console

abstract class monster {
	string name;
	int position;
	protected int hp;
	protected int strength;

	monster(string name, int position, int health, int strength) {
		this.name = name;
		this.position = position;
		hp = health;
		this.strength = strength;
	}

	bool is_alive() const { return hp > 0; }

	void hurt(int amount) {
		hp -= amount;
		println(name + " loses " + amount + ".");
	}

	void approach(int target) {
		if (position < target) position++;
		else if (position > target) position--;
	}

	string attack() { return name + " bites for " + strength + "."; }
}

class rat : monster {
	rat(int position) {
		super("The rat", position, 10, 6);
	}
}

class ghost : monster {
	ghost(int position) {
		super("The ghost", position, 15, 18);
	}

	void hurt(int amount) override {
		monster::hurt(amount / 2); // Let the base class do the rest.
	}

	string attack() override {
		return name + " walks through you. You lose " + strength + ".";
	}
}

void main() {
	monster@[] monsters = {rat(0), ghost(20)};
	foreach (monster@ m : monsters) {
		m.approach(10);
		m.hurt(8);
		println(m.attack());
	}
}
```

It prints that the rat loses 8 and bites, and that the ghost loses only 4 and walks through you. Let us go through the new elements:

* `class rat : monster` says that a rat is a monster. It has all properties and methods of monster without repeating them.
* `super(...)` calls the constructor of the base class. The base class makes sure that every monster is complete, and the rat only says what is special about it: its numbers.
* `override` replaces a method of the base class. The word can be left out, but then a typing mistake such as `hrut` would silently create a new method that nobody calls.
* `monster::hurt(...)` calls the version of the base class from within the new one.
* `protected` is between public and private: the class itself and the classes derived from it can use the member, nobody else.
* `abstract` forbids creating a plain `monster`. There are only particular monsters.

The array contains handles of the type `monster@`, and the loop calls `hurt` and `attack` without asking which kind it has. Each object uses the version of its own class. This is called polymorphism, and it is the main reason for using inheritance in games. You can add ten more kinds of monsters, and the loop stays the same.

### Always Store Derived Objects in Handles

`monster[]` without the `@` would be an array of plain monsters. Putting a ghost into it copies only the monster part of the ghost, and the copy behaves like any other monster. The same happens with a variable: `monster m = some_ghost;`. (Here the compiler even refuses, since monster is abstract.) So for base classes, always write `monster@` and `monster@[]`.

### Finding Out the Kind

Sometimes you have a handle to the base class and need something that only one kind has. `cast` tries to convert the handle, and gives null if the object isn't of this kind:

```NVGT
#pragma console

class monster {}
class rat : monster {}
class ghost : monster {
	void wail() { println("Hoooo!"); }
}

void main() {
	monster@[] monsters = {rat(), ghost()};
	foreach (monster@ m : monsters) {
		ghost@ g = cast<ghost>(m);
		if (g !is null) g.wail();
	}
}
```

Use this rarely. If you find yourself writing a long chain of "if it is a rat, else if it is a ghost", the thing you want is a method in the base class that each kind overrides. Here, a method `idle_sound()` would be better, which does nothing for rats.

### When Not to Use Inheritance

Inheritance is so elegant that people use it for everything, and then get trapped. You have `walking_monster` and `flying_monster`, then `poisonous_walking_monster`, and then you need a monster that walks, flies and is poisonous. Three pieces of advice:

* Test it with a sentence. "A ghost is a monster" is right. "A player is a weapon" is nonsense: a player has a weapon.
* If two kinds differ only in numbers, they don't need two classes. For a big rat, let the constructor receive the numbers, as in `rat(0, 25, 9)`, instead of writing a class `big_rat`.
* Keep it flat. One base class and one level of kinds is enough for most games. With more than three levels, nobody finds the code any more.

## Composition: Building Objects From Parts

The alternative to "is a" is "has a". An object contains other objects that each do one job. This is called composition.

In Night Watch, many things can only happen every so often: a step of the hero, a blow with the stick, a step of a monster, a bite. Instead of writing the calculation with the time four times, or putting it into a base class for everything, we write a small class that does only this:

```NVGT
#pragma console

// Something that can be done only every so many milliseconds.
class cooldown {
	int length;
	private int left = 0;

	cooldown(int length = 1000) { this.length = length; }

	void update(int ms) {
		if (left > 0) left -= ms;
	}

	// Returns whether the action is possible now, and starts the waiting time if so.
	bool use() {
		if (left > 0) return false;
		left = length;
		return true;
	}
}

class player {
	private cooldown step_time(200);
	private cooldown swing_time(400);
	int steps = 0;
	int swings = 0;

	void update(int ms) {
		step_time.update(ms);
		swing_time.update(ms);
	}
	void walk() { if (step_time.use()) steps++; }
	void swing() { if (swing_time.use()) swings++; }
}

void main() {
	player p;
	// Two seconds in rounds of 50 milliseconds, with both keys held down.
	for (int time = 0; time < 2000; time += 50) {
		p.update(50);
		p.walk();
		p.swing();
	}
	println(p.steps + " steps, " + p.swings + " swings"); // 10 steps, 5 swings
}
```

The player has two cooldowns, a monster will have two others, and a bandage uses one for its beeps. They have no common base class, and need none.

Look at `update(int ms)`. The class doesn't use a timer but is told how much time has passed. That makes a great difference: this program simulates two seconds of the game in an instant, without waiting. The whole game will work like this, and so we can test an entire night in the console. In the real game loop, a single timer measures the time since the last round and passes it on.

As a rule, prefer composition when you want to reuse code, and use inheritance when you want to treat different kinds alike.

## Interfaces: What Something Can Do

The hero can pick up a bandage. Later there may be keys, coins and food. Some of them may be things that stand in the corridor, others may not. What they have in common isn't what they are but what can be done with them: they can be collected. An interface describes this:

```NVGT
#pragma console

class player {
	int health = 50;
	int coins = 0;
}

interface collectable {
	void collect(player@ hero);
}

class bandage : collectable {
	void collect(player@ hero) {
		hero.health += 25;
		println("You feel better.");
	}
}

class purse : collectable {
	private int content;
	purse(int content) { this.content = content; }
	void collect(player@ hero) {
		hero.coins += content;
		println("Clink!");
	}
}

void main() {
	player hero;
	collectable@[] finds = {bandage(), purse(12)};
	foreach (collectable@ c : finds) c.collect(hero);
	println(hero.health + " health, " + hero.coins + " coins"); // 75 health, 12 coins
}
```

An interface contains only the heads of methods, each with a semicolon. It is a promise. If a class names the interface but lacks one of the methods, the script doesn't compile.

A class can have one base class and any number of interfaces: `class bandage : thing, collectable`. The base class may stand anywhere in the list, but writing it first is customary.

You can also ask an object whether it keeps a promise. If `t` is a handle to any thing in the corridor, `cast<collectable>(t)` gives a handle to the interface, or null if this thing can't be collected. That is how the finished game finds out what happens when the hero steps on something. This use of `cast` is fine: it asks what something can do, not which class it is, and future classes will fit in without a change.

## Mixins: Sharing Code Without a Base Class

An interface shares no code. If ten classes promise `describe()`, all ten must write it. If the code would be the same everywhere, and a common base class doesn't make sense, use a mixin. Its content is copied into every class that names it:

```NVGT
#pragma console

mixin class describable {
	string name = "thing";
	string description;
	void describe() {
		println("This is a " + name + ". " + (description.is_empty() ? "Nothing special." : description));
	}
}

class door : describable {
	door() {
		name = "door";
		description = "It is locked.";
	}
}

class stone : describable {
	stone() { name = "stone"; }
}

void main() {
	door d;
	stone s;
	d.describe(); // This is a door. It is locked.
	s.describe(); // This is a stone. Nothing special.
}
```

A mixin isn't a type: you can't have a handle to a `describable`. If you need that as well, let the mixin implement an interface: `mixin class describable : has_description`. Then every class that uses the mixin also implements the interface.

How to choose?

* Base class: the kinds belong together, share code, and are treated alike.
* Interface: different classes can do the same thing, each in its own way.
* Mixin: different classes need the same members, and nobody else has to know.
* A part, such as `cooldown`: the shared code has its own data and makes sense on its own. This is the most flexible choice, and often the best.

## Operators for Your Own Types

Suppose that Night Watch should leave its corridor and get rooms with two dimensions. You need positions with x and y, which are added and compared all the time. With operator methods, you can write this like normal arithmetic:

```NVGT
#pragma console

class point {
	int x, y;
	point(int x = 0, int y = 0) {
		this.x = x;
		this.y = y;
	}
	point(const point &in other) {
		x = other.x;
		y = other.y;
	}
	point opAdd(const point &in other) const { return point(x + other.x, y + other.y); }
	point opSub(const point &in other) const { return point(x - other.x, y - other.y); }
	point& opAddAssign(const point &in other) {
		x += other.x;
		y += other.y;
		return this;
	}
	bool opEquals(const point &in other) const { return x == other.x and y == other.y; }
	string opImplConv() const { return x + ", " + y; }

	// The number of steps to another point without diagonal steps.
	int distance(const point &in other) const { return abs(x - other.x) + abs(y - other.y); }
}

void main() {
	point hero(3, 4);
	const point NORTH(0, 1);
	hero += NORTH; // opAddAssign
	point goal = hero + point(2, 0); // opAdd
	println("You are at " + string(hero) + "."); // You are at 3, 5.
	println(goal == point(5, 5)); // opEquals: true
	println(hero.distance(goal)); // 2
}
```

Each operator belongs to a method with a fixed name. The most useful ones are `opAdd`, `opSub`, `opMul`, `opEquals` for `==` and `!=`, `opCmp` for `<` and `>`, `opIndex` for brackets, and `opImplConv` for turning the object into something else. The Language Reference lists all of them.

`opCmp` also teaches arrays how to sort your objects. It returns a negative number if this object comes first, 0 if both are equal, and a positive number if the other one comes first:

```NVGT
#pragma console

class score_entry {
	string name;
	int points;
	score_entry(string name, int points) {
		this.name = name;
		this.points = points;
	}
	int opCmp(const score_entry &in other) const { return points - other.points; }
}

void main() {
	score_entry@[] list = {score_entry("Ann", 70), score_entry("Bob", 120), score_entry("Cem", 95)};
	list.sort_descending();
	foreach (score_entry@ e : list) println(e.name + " " + e.points); // Bob, Cem, Ann
}
```

Use operators only where everybody would guess the meaning. `inventory + sword` may be acceptable. `player - monster` for an attack is a riddle. NVGT has a ready-made type for positions with fractions, by the way: `vector`, with x, y and z and all of the operators.

## Events: Saying What Happened

Now comes the idea that improves most games at once. When a monster dies, a sound should be played, the points should go up, the screen reader should say something, and perhaps a door opens. If the monster does all of this itself, the class `monster` must know the sounds, the score, the speech and the doors. It can't be tested without them, or used in another game.

Turn it around: the monster only announces that it has died. Whoever is interested listens. For this we need handles to functions. A `funcdef` describes which kind of function fits:

```NVGT
#pragma console

funcdef void death_listener(monster@ who);

class monster {
	string name;
	int hp = 10;
	private death_listener@[] listeners;

	monster(string name) { this.name = name; }

	void add_listener(death_listener@ listener) { listeners.insert_last(listener); }

	void hurt(int amount) {
		if (hp <= 0) return;
		hp -= amount;
		if (hp > 0) return;
		for (uint i = 0; i < listeners.length(); i++) listeners[i](this);
	}
}

class scoreboard {
	int points = 0;
	void on_death(monster@ who) { points += 10; }
}

void announce(monster@ who) { println("The " + who.name + " is dead."); }

void main() {
	scoreboard board;
	monster rat("rat");
	rat.add_listener(announce); // A normal function.
	rat.add_listener(death_listener(board.on_death)); // A method of an object.
	rat.add_listener(function(who) { println("Somewhere, a door opens."); }); // A function without a name.
	rat.hurt(50);
	println(board.points); // 10
}
```

The three calls of `add_listener` show the three things that a function handle can refer to:

* A normal function, by its name.
* A method together with its object. This is called a delegate, and it is created with the name of the funcdef: `death_listener(board.on_death)`.
* An anonymous function, written on the spot. It can use its parameters and global variables, but not the local variables around it.

The monster doesn't know who is listening, or whether anybody is. You can add an achievement or a log file without touching the class.

Some practical points:

* Keep the handle if you want to remove a delegate later. Each time you write `death_listener(board.on_death)`, a new object is created. The array method `find_by_ref` finds the handle that you have kept. `find` doesn't work with functions.
* A delegate keeps its object alive. If you delete a menu but it still listens to something, it continues to exist and to react. Remove listeners when you no longer need them.
* Don't rely on the order in which listeners are called.
* Don't use events for everything. If the hero swings a stick at a monster, `target.hurt(10)` is a normal call, because it is the very purpose of swinging. Events are for the side effects.

In Night Watch, one list of listeners belongs to the world, and every event consists of its kind, an enum value, and the thing that caused it. The rules send events, and a class called `audio_presenter` turns them into sounds. In the test there is no presenter, and the events are printed instead.

## Patterns You Will Use Again and Again

Some solutions have proved themselves in so many programs that they have names. You don't need to learn them by heart. But when you meet the problem, remember that there is a known answer.

### The Update Loop

Every object that does something by itself has a method `update`. The world calls it for each of its objects in every round of the game loop. The game loop itself doesn't grow when you add new kinds.

Removing objects is the dangerous part. If a monster dies while the world goes through its list, and is removed on the spot, the loop skips the next one. So the objects are only marked during the round, for instance by having no health left, and removed afterwards in a second loop, which runs backwards. New objects can be added at the end of the array during a round, provided that you use an index and compare it with the length in each round, not `foreach`.

### The State Machine

A monster that sleeps, hunts and flees behaves differently in each of these states. With a few bool variables such as `is_sleeping` and `is_fleeing`, you soon get combinations that make no sense. Store one state instead:

```NVGT
#pragma console

enum guard_state {
	STATE_SLEEP,
	STATE_HUNT,
	STATE_FLEE
}

class guard {
	int health = 30;
	private guard_state state = STATE_SLEEP;
	private int time = 0; // Milliseconds in the current state.

	void change_state(guard_state new_state) {
		state = new_state;
		time = 0;
		switch (state) {
			case STATE_SLEEP: println("The guard falls asleep."); break;
			case STATE_HUNT: println("The guard has heard you!"); break;
			case STATE_FLEE: println("The guard runs away."); break;
		}
	}

	void update(int ms, bool hears_something) {
		time += ms;
		switch (state) {
			case STATE_SLEEP:
				if (hears_something) change_state(STATE_HUNT);
				break;
			case STATE_HUNT:
				if (health < 10) change_state(STATE_FLEE);
				else if (time > 5000) change_state(STATE_SLEEP);
				break;
			case STATE_FLEE:
				break; // Keeps running.
		}
	}
}

void main() {
	guard g;
	g.update(1000, false);
	g.update(1000, true); // The guard has heard you!
	g.update(1000, false);
	g.health = 5;
	g.update(1000, false); // The guard runs away.
}
```

All changes go through `change_state`, so that is the place to play the matching sound. For larger cases, the include state_machine.nvgt offers a ready class. The screens of a game, such as menu, playing, paused and game over, are a state machine too.

### The Factory

Somebody must decide whether the next monster is a rat or a ghost. A factory is a function that creates objects and returns them as handles to the base class. Because functions can be stored in arrays and dictionaries, you get a table of everything that can be created:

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

funcdef monster@ monster_factory();

monster@ create_monster(dictionary@ factories, string kind) {
	monster_factory@ create;
	if (!factories.get(kind, @create)) return null;
	return create();
}

void main() {
	dictionary factories;
	monster_factory@ make_rat = function() { return monster("rat", 10); };
	monster_factory@ make_ghost = function() { return monster("ghost", 15); };
	factories.set("rat", @make_rat);
	factories.set("ghost", @make_ghost);

	// In a real game, this line could come from a level file.
	string[]@ level = "rat rat ghost dragon".split(" ");
	foreach (string kind : level) {
		monster@ m = create_monster(factories, kind);
		if (m is null) println("Unknown monster: " + kind);
		else println(m.name + " with " + m.health);
	}
}
```

Now a level is a line of text, and a person who can't program can write one.

### Data Instead of Classes

If twenty weapons differ in name, damage and speed, write one class `weapon` and a table with twenty lines, not twenty classes. Put the table in an array or a file. Balancing the game then means changing numbers in one place. Only a weapon with really different behavior, such as one that heals, deserves its own class.

### The Object Pool

Creating many objects per second, such as bullets or sounds, costs time. A pool keeps finished objects and hands them out again. For sounds, NVGT already has one: sound_pool.nvgt. For your own objects, only think of it when you have measured that creating them is a problem.

### One Object That Everyone Needs

Some things exist once, such as the settings or the sound system. A global variable is an honest solution: `game_settings settings;`. But keep the number small. If a class gets what it needs through its constructor, as `audio_presenter(world@ stage)` does below, you can see at first sight what it depends on, and you can give it something else in a test.

## Organizing a Project in Files

A class that is longer than your patience deserves its own file. Night Watch is divided like this:

* events.nvgt: the kinds of events and the list of listeners.
* cooldown.nvgt: the class `cooldown`.
* thing.nvgt: the base class of everything in the corridor, the interface `collectable` and the bandage.
* player.nvgt: the hero.
* monsters.nvgt: the monsters.
* world.nvgt: the corridor with everything in it.
* director.nvgt: decides when monsters appear.
* presenter.nvgt: turns events into sounds and speech.
* night_watch.nvgt: the main script with `main`, the menu and the game loop.

The main script begins with an `#include` line for each of the others. Some hints:

* The order of the includes doesn't matter, and neither does the order of classes in a file. A file is included only once, even if several others ask for it. The files may refer to each other: player.nvgt uses the class `world` and world.nvgt uses `player`.
* Let each file include what it needs. Then you can use it in another project without searching for the missing parts.
* Put files that you use in several games into a folder of their own, and name it with `#pragma include "../my_library"` in the main script.
* If two files use the same name for different things, put one of them into a namespace: `namespace ui { class button {} }` is used as `ui::button`.
* The dependencies should point in one direction. The presenter knows the world, but the world doesn't know the presenter. If you find a `speak` in monsters.nvgt, something is in the wrong place.

## The Complete Game

Here is Night Watch as a whole. It is a single script, so that you can copy and run it at once. The comments that begin with "File:" show where you would cut it. Doing this is a good exercise: create the files, move the parts, add the includes, and check that everything still works.

```NVGT
#include "speech.nvgt"

// File: events.nvgt

enum game_event {
	EVENT_SOUND, // Something can be heard: a step, or the beep of a bandage.
	EVENT_BLOCKED,
	EVENT_SWING,
	EVENT_HIT,
	EVENT_BITE,
	EVENT_DEATH,
	EVENT_PICKUP
}

funcdef void event_listener(game_event event, thing@ source);

class event_list {
	private event_listener@[] listeners;

	void add(event_listener@ listener) { listeners.insert_last(listener); }

	void remove(event_listener@ listener) {
		int index = listeners.find_by_ref(listener);
		if (index >= 0) listeners.remove_at(index);
	}

	void send(game_event event, thing@ source) {
		for (uint i = 0; i < listeners.length(); i++) listeners[i](event, source);
	}
}

// File: cooldown.nvgt

// Something that can be done only every so many milliseconds.
class cooldown {
	int length;
	private int left = 0;

	cooldown(int length = 1000) { this.length = length; }

	void update(int ms) {
		if (left > 0) left -= ms;
	}

	// Returns whether the action is possible now, and starts the waiting time if so.
	bool use() {
		if (left > 0) return false;
		left = length;
		return true;
	}
}

// File: thing.nvgt

// Everything that stands in the corridor.
abstract class thing {
	string name;
	int position;
	protected world@ home; // The world that contains this thing, or null.
	private int hp;

	thing(string name, int position, int health) {
		this.name = name;
		this.position = position;
		hp = health;
	}

	int health {
		get const { return hp; }
	}

	bool is_alive() const { return hp > 0; }

	void enter(world@ w) { @home = w; }
	void leave() { @home = null; }

	void hurt(int amount) {
		if (!is_alive() or amount <= 0) return;
		hp -= amount;
		if (hp < 0) hp = 0;
		send(is_alive() ? EVENT_HIT : EVENT_DEATH);
	}

	void heal(int amount, int limit) {
		if (is_alive()) hp = hp + amount > limit ? limit : hp + amount;
	}

	void update(int ms) {}

	// Disappears without a sound at the next update of the world.
	protected void vanish() { hp = 0; }

	protected void send(game_event event) {
		if (home !is null) home.events.send(event, this);
	}
}

// Things that the hero can collect by stepping on them.
interface collectable {
	void collect(player@ hero);
}

class bandage : thing, collectable {
	private cooldown beep_time(1500);

	bandage(int position) { super("bandage", position, 1); }

	void update(int ms) override {
		beep_time.update(ms);
		if (beep_time.use()) send(EVENT_SOUND);
	}

	void collect(player@ hero) {
		hero.heal(25, 100);
		send(EVENT_PICKUP);
		vanish(); // It is used up.
	}
}

// File: player.nvgt

class player : thing {
	int facing = 1;
	int kills = 0;
	int reach = 2;
	private cooldown step_time(180);
	private cooldown swing_time(400);

	player(int position) { super("you", position, 100); }

	void update(int ms) override {
		step_time.update(ms);
		swing_time.update(ms);
	}

	void walk(int direction) {
		if (!step_time.use()) return;
		facing = direction;
		int target = position + direction;
		if (!home.is_inside(target)) {
			send(EVENT_BLOCKED);
			return;
		}
		position = target;
		send(EVENT_SOUND);
		home.collect_at(position);
	}

	void swing() {
		if (!swing_time.use()) return;
		send(EVENT_SWING);
		monster@ target = home.find_monster(position, facing, reach);
		if (target is null) return;
		target.hurt(10);
		if (!target.is_alive()) kills++;
	}
}

// File: monsters.nvgt

abstract class monster : thing {
	protected int strength;
	protected cooldown step_time;
	protected cooldown bite_time(1000);

	monster(string name, int position, int health, int step_length, int strength) {
		super(name, position, health);
		step_time.length = step_length;
		this.strength = strength;
	}

	void update(int ms) override {
		step_time.update(ms);
		bite_time.update(ms);
		int way = home.hero.position - position;
		if (abs(way) <= 1) bite();
		else if (step_time.use()) {
			position += way > 0 ? 1 : -1;
			send(EVENT_SOUND);
		}
	}

	protected void bite() {
		if (!bite_time.use()) return;
		send(EVENT_BITE);
		home.hero.hurt(strength);
	}
}

class rat : monster {
	rat(int position) { super("rat", position, 10, 450, 6); }
}

// Slow and strong, and a stick goes halfway through it.
class ghost : monster {
	ghost(int position) { super("ghost", position, 15, 900, 18); }

	void hurt(int amount) override { thing::hurt(amount / 2); }
}

// File: world.nvgt

class world {
	player@ hero;
	event_list events;
	private thing@[] things;
	private int width;

	world(int width) {
		this.width = width;
		@hero = player(width / 2);
		add(hero);
	}

	void add(thing@ t) {
		things.insert_last(t);
		t.enter(this);
	}

	bool is_inside(int position) const { return position >= 0 and position < width; }

	int get_width() const { return width; }

	void update(int ms) {
		for (uint i = 0; i < things.length(); i++) {
			if (things[i].is_alive() and hero.is_alive()) things[i].update(ms);
		}
		for (int i = things.length() - 1; i >= 0; i--) {
			if (things[i].is_alive() or things[i] is hero) continue;
			things[i].leave();
			things.remove_at(i);
		}
	}

	int count_monsters() const {
		int count = 0;
		for (uint i = 0; i < things.length(); i++) {
			if (cast<const monster>(things[i]) !is null and things[i].is_alive()) count++;
		}
		return count;
	}

	// The closest living monster in a direction, or null.
	monster@ find_monster(int from, int direction, int reach) {
		monster@ best;
		int best_way = reach + 1;
		foreach (thing@ t : things) {
			monster@ m = cast<monster>(t);
			if (m is null or !m.is_alive()) continue;
			int way = (m.position - from) * direction;
			if (way < 0 or way >= best_way) continue;
			@best = m;
			best_way = way;
		}
		return best;
	}

	void collect_at(int position) {
		for (uint i = 0; i < things.length(); i++) {
			collectable@ c = cast<collectable>(things[i]);
			if (c !is null and things[i].is_alive() and things[i].position == position) c.collect(hero);
		}
	}
}

// File: director.nvgt

funcdef monster@ monster_factory(int position);

// Decides when new monsters appear, and how many there are in one night.
class director {
	private world@ stage;
	private cooldown pause(4000);
	private int remaining;
	private monster_factory@[] factories = {
		function(position) { return rat(position); },
		function(position) { return rat(position); },
		function(position) { return ghost(position); }
	};

	director(world@ stage, int monsters) {
		@this.stage = stage;
		remaining = monsters;
	}

	void update(int ms) {
		pause.update(ms);
		if (remaining == 0 or !pause.use()) return;
		int position = random_bool() ? 0 : stage.get_width() - 1;
		monster_factory@ create = factories[random(0, factories.length() - 1)];
		stage.add(create(position));
		remaining--;
		if (pause.length > 1500) pause.length -= 200;
		if (remaining % 4 == 0) stage.add(bandage(random(0, stage.get_width() - 1)));
	}

	bool is_finished() const { return remaining == 0 and stage.count_monsters() == 0; }
}

// File: presenter.nvgt

sound@ make_tune(string notes, int note_length, int waveform = 3) {
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = -12;
	string[]@ list = notes.split(" ");
	foreach (string note : list) {
		synth.note_ms(note, note_length);
		synth.rest_ms(note_length);
	}
	return synth.write_wave_sound();
}

// Turns events into sounds and speech. The rules of the game know nothing about it.
class audio_presenter {
	private world@ stage;
	private dictionary sounds;

	audio_presenter(world@ stage) {
		@this.stage = stage;
		load("you", "C4", 20, 1);
		load("rat", "E5", 40);
		load("ghost", "A2 B2", 150);
		load("bandage", "C6", 40);
		load("blocked", "C2", 60, 2);
		load("swing", "G3 C4", 30, 1);
		load("hit", "C3", 60, 2);
		load("bite", "C3 G2", 60, 1);
		load("death", "E4 C4 A3", 70, 2);
		load("pickup", "C5 G5 C6", 60);
	}

	private void load(string name, string notes, int length, int waveform = 3) {
		sounds.set(name, @make_tune(notes, length, waveform));
	}

	private void play(string name, int position) {
		sound@ s;
		if (!sounds.get(name, @s) or s is null) return;
		int way = position - stage.hero.position;
		s.stop();
		s.pan = clamp(way * 10, -100, 100);
		s.volume = -abs(way) * 1.5;
		s.play();
	}

	void on_event(game_event event, thing@ source) {
		switch (event) {
			case EVENT_SOUND: play(source.name, source.position); break;
			case EVENT_BLOCKED: play("blocked", source.position); break;
			case EVENT_SWING: play("swing", source.position); break;
			case EVENT_HIT: play("hit", source.position); break;
			case EVENT_BITE: play("bite", source.position); break;
			case EVENT_DEATH: play("death", source.position); break;
			case EVENT_PICKUP:
				play("pickup", source.position);
				speak("Bandage! Health " + stage.hero.health);
				break;
		}
	}
}

// File: night_watch.nvgt

const int CORRIDOR_WIDTH = 21;
const int MONSTERS = 12;

void play_night() {
	world w(CORRIDOR_WIDTH);
	director d(w, MONSTERS);
	audio_presenter presenter(w);
	w.events.add(event_listener(presenter.on_event));
	timer clock;
	while (w.hero.is_alive() and !d.is_finished()) {
		wait(5);
		int ms = clock.elapsed;
		clock.restart();
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_down(KEY_LEFT)) w.hero.walk(-1);
		else if (key_down(KEY_RIGHT)) w.hero.walk(1);
		if (key_pressed(KEY_SPACE)) w.hero.swing();
		if (key_pressed(KEY_H)) speak("Health " + w.hero.health + ", kills " + w.hero.kills);
		d.update(ms);
		w.update(ms);
	}
	if (w.hero.is_alive()) speak("The sun rises. You are safe! Health " + w.hero.health + ".");
	else speak("The night has won. You stopped " + w.hero.kills + " of " + MONSTERS + " monsters.");
}

// Lets the computer play a night without window and sound. Start it with: nvgt night_watch.nvgt -- test
void test_night() {
	world w(CORRIDOR_WIDTH);
	director d(w, MONSTERS);
	w.events.add(function(event, source) {
		if (event == EVENT_BITE) println("The " + source.name + " bites.");
		if (event == EVENT_DEATH) println(source.name + ": gone.");
		if (event == EVENT_PICKUP) println("Bandage!");
	});
	int time = 0;
	while (w.hero.is_alive() and !d.is_finished() and time < 300000) {
		if (w.find_monster(w.hero.position, 1, 2) !is null) w.hero.facing = 1;
		else if (w.find_monster(w.hero.position, -1, 2) !is null) w.hero.facing = -1;
		if (w.find_monster(w.hero.position, w.hero.facing, 2) !is null) w.hero.swing();
		d.update(50);
		w.update(50);
		time += 50;
	}
	println("After " + time / 1000 + " seconds: health " + w.hero.health + ", kills " + w.hero.kills);
}

void main() {
	if (ARGS.length() > 1 and ARGS[1] == "test") {
		test_night();
		return;
	}
	show_window("Night Watch");
	string prompt = "Press enter to begin the night, or escape to quit.";
	speak("Night Watch. Walk with the left and right arrow keys, strike with space, and press H for your health. " + prompt);
	while (true) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) break;
		if (key_pressed(KEY_RETURN)) {
			play_night();
			speak(prompt, false);
		}
	}
}
```

### How the Parts Work Together

Follow one blow with the stick. You press space, and the game loop calls `w.hero.swing()`. The hero asks its cooldown whether a blow is possible, announces it with `EVENT_SWING`, and asks the world for the closest monster in the direction it is facing. The world goes through its things and uses `cast` to leave out everything that isn't a monster. The hero calls `hurt` on the monster that was found. If this is a ghost, its own version halves the number and then calls the one of `thing`. There the health goes down, and the event `EVENT_HIT` or `EVENT_DEATH` is sent to the list of the world. The presenter hears of it, calculates the direction, and plays a sound. In the next `update`, the world notices that the ghost is dead, calls `leave`, and removes it.

No part needed to know how the next one works inside. That is what all of the techniques on this page are for.

Some decisions are worth a second look:

* `rat` consists of a single line. Everything about it is its numbers. The ghost has one special behavior, and exactly this is written in its class.
* `player` and `monster` are both derived from `thing`, since both have health and a position and stand in the corridor. This is why `EVENT_HIT` works for both.
* `private int hp` stays private even for the derived classes. They must use `hurt`, `heal` and `vanish`, so nobody can forget to send the event.
* The director has three factories, two of them for rats. So rats are twice as frequent as ghosts. Nothing is simpler than changing this.
* The world is passed to the presenter and the director through their constructors. Neither uses a global variable. That is why `play_night` can create everything anew for every night, and nothing remains of the previous one.

### Testing Without Playing

Start the game with `nvgt night_watch.nvgt -- test` in a terminal. The computer plays a night and prints the bites and deaths, and at the end the number of seconds, the health and the kills. This takes less than a second, although about 40 seconds pass in the game, and there is no window and no sound. The player in the test is simple: it stands in the middle, turns to whatever is close, and strikes.

Such a test finds mistakes that you would need hours of playing to discover. It also answers questions of balance. How often does this simple player win if there are 30 monsters? What if the ghosts are faster? Let it play a hundred nights and count.

This is only possible because the rules are separated from the sounds and the keys, and because the time comes in from outside. If the monsters used timers and played their sounds themselves, you could only test by listening.

### Ideas for Extending It

1. Add a new monster: a bat that reaches the hero quickly, bites once and flies away again. A class derived from `monster` that overrides `update` or `bite` is enough, plus a line in the director and one in the presenter.
2. Add a crate that blocks the way of the monsters until it is destroyed. Which class should it be derived from? What must `monster::update` ask the world before it takes a step?
3. Give the hero a class `weapon` with reach, damage and a cooldown, and let a better one appear as something collectable. The numbers in `swing` then move into the weapon.
4. Keep statistics for the whole night, such as bites and swings that missed, in a class that listens to the events. You don't need to change any existing class for this, only add one line in `play_night`.
5. Let several nights follow each other, each with more monsters. What should the hero keep from one night to the next?

## Summary

* Put data and the functions that belong to them into one class. Make private what has rules.
* Handles let objects know each other. Decide who owns an object, and test handles that may be null.
* Inherit when something is a special kind of something else and should be treated alike. Otherwise build objects from parts.
* An interface says what an object can do, a mixin shares code.
* Send events for side effects, and keep sounds and speech away from the rules.
* Pass the time into `update`, and you can test the game without playing it.

And one last piece of advice: don't plan all of this in advance. Begin simply, and introduce a class, a base class or an event when you feel the need for it, because you are writing something for the second time or are afraid to change something. Rebuilding a program that works is a normal part of programming.

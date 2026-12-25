# Game Mechanics Cookbook

This page is a collection of small, finished solutions for things that almost every game needs: health, weapons, inventories, quests, waves of enemies, high scores and many more. Each recipe explains the problem, shows a program that you can run, and tells you what usually goes wrong. You can read the recipes in any order, but the first one is used by most of the others.

You should know functions, classes and arrays. If you don't, begin with the AngelScript Language Reference and the Game Programming in Practice series.

## How the Recipes Are Made

Each recipe is a class or two and a `main()` function that demonstrates them. The demonstration prints its results, and `#pragma console` in the first line makes that possible: start the program from a command prompt, or with the console output of your editor, and read what it says. Nothing on this page needs a window, a key or a sound file.

This isn't only convenient for a documentation. It is a good way to build a game. All of these classes contain the rules and nothing else. They don't speak, don't play sounds and don't look at the keyboard. Your main loop does that, using what the methods return. The advantages are considerable:

* You can test a rule in a second, without playing the game up to the point where it matters.
* The player and the enemies can use the same class.
* When you decide that the weapon should make a different sound, you change one line in the main loop rather than something deep inside the rules.

This is how a weapon and its sounds come together:

```
if (key_pressed(KEY_SPACE)) {
	shot_result r = pistol.fire(clock.now);
	if (r == SHOT_FIRED) shot_sound.play();
	else if (r == SHOT_EMPTY) click_sound.play();
}
if (pistol.update(clock.now)) speak("Loaded");
```

Random numbers come from a `random_pcg` object, which each class receives from outside. With a fixed seed, as in `random_pcg rng(7);`, the program does the same thing every time, so that you can compare results after a change. In the finished game, write `random_pcg rng(random_seed());`.

## 1. A Clock for the Whole Game

Reload times, power-ups, poison: many rules depend on the time. It is tempting to give each of them a `timer`. Then the player opens the pause menu, reads for a minute and returns to find that all power-ups are over. With one clock for the whole game, you only have to pause a single thing, and slow motion is free.

```NVGT
#pragma console

class game_clock {
	int64 now = 0;
	double speed = 1; // 0.5 is slow motion.
	bool paused = false;
	private timer real;
	private double rest = 0;
	void update() {
		int64 passed = real.elapsed;
		real.restart();
		if (passed > 250) passed = 250; // The program was held up, for example by a dialog.
		advance(passed);
	}
	// Also used by tests, which don't want to wait.
	void advance(int64 milliseconds) {
		if (paused) return;
		rest += milliseconds * speed;
		int64 whole = int64(rest);
		now += whole;
		rest -= whole;
	}
}

void main() {
	game_clock clock;
	clock.advance(1000);
	clock.paused = true;
	clock.advance(1000);
	clock.paused = false;
	clock.speed = 0.5;
	clock.advance(1000);
	println("Game time: " + clock.now); // 1500
	int minutes = int(clock.now / 100) % 1440; // A day of 24 hours lasts 144 seconds.
	println("It is " + minutes / 60 + ":" + (minutes % 60 < 10 ? "0" : "") + minutes % 60);
}
```

Call `clock.update()` once at the start of each iteration of the main loop and pass `clock.now` to everything that needs the time. This is why the methods in the other recipes have an argument called `now`. It is always in milliseconds.

Two details matter. After a long interruption, no more than 250 milliseconds are added, because nobody wants to be killed by the seconds during which a message box was open. And the fractions that slow motion produces are kept in `rest`, otherwise a speed of 0.1 could stop the clock altogether on a fast computer.

The last lines show another use: a day in the game. One minute of the game takes 100 milliseconds here.

## 2. Health and Damage

Health is a number that goes down. The questions are at the edges. What happens if two hits arrive at the same moment? Can a dead character be healed? Can armor make somebody invincible?

```NVGT
#pragma console

class health_points {
	int current, maximum;
	int armor = 0; // Taken off every hit.
	int protection_time = 500; // Milliseconds without further damage after a hit.
	private int64 protected_until = 0;
	health_points(int maximum) {
		this.maximum = maximum;
		current = maximum;
	}
	bool is_dead { get const { return current <= 0; } }
	// Returns the damage that was really done.
	int hurt(int amount, int64 now) {
		if (is_dead or now < protected_until) return 0;
		amount -= armor;
		if (amount < 1) amount = 1; // Every hit counts for something.
		if (amount > current) amount = current;
		current -= amount;
		protected_until = now + protection_time;
		return amount;
	}
	// Returns by how much the health really went up.
	int heal(int amount) {
		if (is_dead or amount <= 0) return 0;
		if (amount > maximum - current) amount = maximum - current;
		current += amount;
		return amount;
	}
}

void main() {
	health_points player(20);
	player.armor = 2;
	println("Hit for " + player.hurt(7, 1000) + ", " + player.current + " left"); // 5, 15 left
	println("Hit for " + player.hurt(7, 1200) + ", " + player.current + " left"); // 0, still protected
	println("Healed by " + player.heal(50) + ", " + player.current + " left"); // 5, 20 left
	println("Hit for " + player.hurt(100, 2000) + ", dead: " + player.is_dead); // 20, true
	println("Healed by " + player.heal(10)); // 0, too late
}
```

The protection time after a hit is important in games that are played by ear. If three enemies hit in the same instant, the player hears one confused noise and has lost before they could react. With half a second of protection, every hit can be heard and answered.

`hurt()` returns the damage that was really done. Use it for the sound, for the message and for the score, rather than the number you passed. And let only one place in your program decide that somebody is dead. If you check `is_dead` right after `hurt()` returned something other than 0, the death happens exactly once.

How does the player learn how they are? A spoken number after each hit is precise but slow. Many games use a heartbeat that gets faster, or a hit sound with a pitch that falls with the health, and a key that speaks the number.

## 3. Poison, Stun and Other Effects

Some things last for a while: poison that hurts every second, a stun that prevents all actions, a curse.

```NVGT
#pragma console

class effect {
	string name;
	int64 next_tick, end;
	int interval, damage;
	effect(const string&in name, int damage, int interval, int duration, int64 now) {
		this.name = name;
		this.damage = damage;
		this.interval = interval;
		next_tick = now + interval;
		end = now + duration;
	}
}

class creature {
	int health = 30;
	effect@[] effects;
	effect@ find_effect(const string&in name) {
		for (uint i = 0; i < effects.length(); i++) {
			if (effects[i].name == name) return effects[i];
		}
		return null;
	}
	void add_effect(effect@ e) {
		effect@ old = find_effect(e.name);
		if (@old == null) effects.insert_last(e);
		else if (e.end > old.end) old.end = e.end; // The same effect again lasts longer, but doesn't get stronger.
	}
	bool can_act { get { return @find_effect("stunned") == null; } }
	void update(int64 now) {
		for (int i = int(effects.length()) - 1; i >= 0; i--) { // Backwards, because effects are removed on the way.
			effect@ e = effects[i];
			while (e.interval > 0 and e.next_tick <= now and e.next_tick <= e.end) {
				health -= e.damage;
				e.next_tick += e.interval;
			}
			if (now >= e.end) effects.remove_at(i);
		}
	}
}

void main() {
	creature rat;
	rat.add_effect(effect("poisoned", 2, 1000, 5000, 0));
	rat.add_effect(effect("stunned", 0, 0, 1500, 0));
	for (int64 now = 500; now <= 6000; now += 500) {
		rat.update(now);
		if (now % 1000 == 0) println(now + " ms: health " + rat.health + ", can act: " + rat.can_act);
	}
}
```

Think about what should happen when the same effect is applied twice. If you just add another one, a fast enemy with a poisoned dagger kills everybody. Here, the second dose only extends the time.

The loop in `update()` runs backwards. When an element is removed from an array, all the later ones move up by one, and a forward loop would skip the next one. You will need this trick whenever you remove something while you go through an array.

An effect must be audible while it lasts, for example through a quiet loop. If the controls stop reacting and there is no sound to explain it, the player will think that the game has crashed.

## 4. Weapons and Reloading

A weapon that fires as fast as somebody can press a key is boring. The magazine, the pause between shots and the reload time give it a character.

```NVGT
#pragma console

enum shot_result { SHOT_FIRED, SHOT_TOO_SOON, SHOT_RELOADING, SHOT_EMPTY }

class weapon {
	string name;
	int magazine_size, loaded, reserve;
	int shot_delay, reload_time;
	private int64 ready_at = 0, reload_done = -1;
	weapon(const string&in name, int magazine_size, int reserve, int shot_delay, int reload_time) {
		this.name = name;
		this.magazine_size = magazine_size;
		loaded = magazine_size;
		this.reserve = reserve;
		this.shot_delay = shot_delay;
		this.reload_time = reload_time;
	}
	bool is_reloading { get const { return reload_done >= 0; } }
	shot_result fire(int64 now) {
		if (is_reloading) return SHOT_RELOADING;
		if (now < ready_at) return SHOT_TOO_SOON;
		if (loaded == 0) return SHOT_EMPTY;
		loaded--;
		ready_at = now + shot_delay;
		return SHOT_FIRED;
	}
	bool start_reload(int64 now) {
		if (is_reloading or loaded == magazine_size or reserve == 0) return false;
		reload_done = now + reload_time;
		return true;
	}
	void cancel_reload() { reload_done = -1; } // For example when the player switches to another weapon.
	// Returns true at the moment in which the weapon is ready again.
	bool update(int64 now) {
		if (!is_reloading or now < reload_done) return false;
		int needed = magazine_size - loaded;
		if (needed > reserve) needed = reserve;
		loaded += needed;
		reserve -= needed;
		reload_done = -1;
		return true;
	}
}

void main() {
	weapon pistol("pistol", 3, 4, 300, 1200);
	string[] names = {"bang", "too soon", "reloading", "click"};
	for (int64 now = 0; now <= 3000; now += 200) { // The player hammers on the key.
		if (pistol.update(now)) println(now + ": loaded " + pistol.loaded + ", " + pistol.reserve + " in reserve");
		shot_result r = pistol.fire(now);
		if (r != SHOT_TOO_SOON and r != SHOT_RELOADING) println(now + ": " + names[r]);
		if (r == SHOT_EMPTY and pistol.start_reload(now)) println(now + ": reloading");
	}
}
```

The method `fire()` doesn't return just true or false, but the reason. That is what lets you play a click for an empty magazine and remain silent if the player was merely too fast.

The output shows a problem that is worth thinking about: the player pressed the key every 200 milliseconds, but the weapon fires only every 400, since a shot is possible after 300. If a weapon fires slowly, tell the player with a sound when it is ready again. Otherwise they have to guess.

Ideas for variations: a shotgun that loads one shell at a time and can be interrupted, a weapon that overheats, or a reload that is faster if the player presses the key again at the right moment. The last one uses the timing windows from recipe 23.

## 5. Critical Hits and Fair Luck

A chance of 20 percent sounds simple: `rng.range(1, 100) <= 20`. But chance has no memory. In a long game, there will be a player who misses thirty times in a row and is convinced that your game cheats.

If you want the same average without the extremes, draw tickets from a bag instead of rolling dice. The bag contains 10 tickets, 2 of which win. Only when it is empty is it filled again.

```NVGT
#pragma console

class chance_bag {
	private bool[] tickets;
	private int hits, size;
	private random_pcg@ rng;
	chance_bag(int hits, int size, random_pcg@ rng) {
		this.hits = hits;
		this.size = size;
		@this.rng = rng;
	}
	bool draw() {
		if (tickets.length() == 0) {
			for (int i = 0; i < size; i++) tickets.insert_last(i < hits);
		}
		uint i = rng.range(0, tickets.length() - 1);
		bool result = tickets[i];
		tickets.remove_at(i);
		return result;
	}
}

void main() {
	random_pcg rng(7);
	chance_bag critical(2, 10, rng); // 20 percent.
	int hits = 0, streak = 0, longest = 0;
	int plain_hits = 0, plain_streak = 0, plain_longest = 0;
	for (int i = 0; i < 100000; i++) {
		if (critical.draw()) {
			hits++;
			streak = 0;
		} else if (++streak > longest) longest = streak;
		if (rng.range(1, 100) <= 20) {
			plain_hits++;
			plain_streak = 0;
		} else if (++plain_streak > plain_longest) plain_longest = plain_streak;
	}
	println("Dice: " + round(plain_hits / 1000.0, 1) + " percent, at worst " + plain_longest + " misses in a row");
	println("Bag: " + round(hits / 1000.0, 1) + " percent, at worst " + longest + " misses in a row");
}
```

Both have the same average. But with the bag there can never be more than 16 misses in a row, 8 at the end of one bag and 8 at the start of the next. Use dice for things that happen rarely or where surprises are welcome, and a bag for things that the player depends on.

## 6. Loot and Weighted Choices

What does the goblin leave behind? Mostly nothing, sometimes a coin, and once in a blue moon a magic ring. Give each possibility a weight:

```NVGT
#pragma console

class loot_table {
	private string[] names;
	private int[] weights;
	private int total = 0;
	loot_table@ add(const string&in name, int weight) {
		names.insert_last(name);
		weights.insert_last(weight);
		total += weight;
		return this;
	}
	string roll(random_pcg@ rng) const {
		int number = rng.range(1, total);
		for (uint i = 0; i < names.length(); i++) {
			number -= weights[i];
			if (number <= 0) return names[i];
		}
		return ""; // Only reached if the table is empty.
	}
}

void main() {
	loot_table goblin;
	goblin.add("nothing", 50).add("copper coin", 30).add("dagger", 15).add("magic ring", 5);
	random_pcg rng(2024);
	dictionary found;
	for (int i = 0; i < 10000; i++) {
		string name = goblin.roll(rng);
		int n = 0;
		found.get(name, n);
		found.set(name, n + 1);
	}
	string[] names = {"nothing", "copper coin", "dagger", "magic ring"};
	for (uint i = 0; i < names.length(); i++) {
		int n = 0;
		found.get(names[i], n);
		println(names[i] + ": " + round(n / 100.0, 1) + " percent");
	}
}
```

The weights don't have to add up to 100. An entry with a weight of 30 is simply twice as likely as one with 15. That makes it easy to add something later without recalculating the others.

You can use the same class for everything that should be varied: which enemy appears, which phrase the shopkeeper says, which footstep sound is played.

## 7. Jumping and Falling

A jump is an upward speed that gravity eats away. In small steps of time, add the gravity to the speed and the speed to the height.

```NVGT
#pragma console

const float GRAVITY = 25, JUMP_SPEED = 9; // Meters and seconds.
const float LATE_JUMP = 0.12; // How long after leaving an edge a jump still works.
const float EARLY_JUMP = 0.15; // How long before landing the key may be pressed.

class jumper {
	float height = 0, speed = 0;
	bool on_ground = true;
	private float air_time = 0, wish_time = 100;
	void press_jump() { wish_time = 0; }
	// Returns the speed of the impact when the character lands, otherwise 0.
	float update(float seconds, float ground) {
		wish_time += seconds;
		if (on_ground and height > ground) on_ground = false; // Walked over an edge.
		air_time = on_ground ? 0 : air_time + seconds;
		if (wish_time <= EARLY_JUMP and air_time <= LATE_JUMP) {
			speed = JUMP_SPEED;
			on_ground = false;
			air_time = 100; // No second jump in the air.
			wish_time = 100;
		}
		if (on_ground) return 0;
		speed -= GRAVITY * seconds;
		height += speed * seconds;
		if (height > ground or speed > 0) return 0;
		float impact = -speed;
		height = ground;
		speed = 0;
		on_ground = true;
		air_time = 0;
		return impact;
	}
}

int fall_damage(float impact) {
	const float HARMLESS = 12; // Reached after a fall of about 3 meters.
	return impact <= HARMLESS ? 0 : int((impact - HARMLESS) * 5);
}

void main() {
	const float STEP = 1.0 / 60;
	jumper j;
	j.press_jump();
	float top = 0, impact = 0, time = 0;
	while (impact == 0) {
		impact = j.update(STEP, 0);
		top = fmax(top, j.height);
		time += STEP;
	}
	println("The jump was " + round(top, 1) + " meters high and took " + round(time, 2) + " seconds. Damage: " + fall_damage(impact));
	// Now walk off a roof 6 meters above the ground.
	j.height = 6;
	impact = 0;
	while (impact == 0) impact = j.update(STEP, 0);
	println("Fell from the roof with " + round(impact, 1) + " meters per second. Damage: " + fall_damage(impact));
	// Step off the same roof, but press jump 5 updates later.
	j.height = 6;
	for (int i = 0; i < 5; i++) j.update(STEP, 0);
	j.press_jump();
	j.update(STEP, 0);
	println("The late jump worked: " + (j.speed > 0));
}
```

The two constants `LATE_JUMP` and `EARLY_JUMP` are what separates a jump that feels right from one that feels broken. Players press the key a few hundredths of a second after they ran over the edge, or shortly before they landed, and are sure that they did it correctly. A little tolerance makes them right. This matters even more if the edge can only be heard, since a sound needs time to be recognized.

The jump lasts for 0.72 seconds. If you know the walking speed, you know how wide a gap can be: at 5 meters per second, 3.6 meters. The Side Scroller Tutorial goes through this calculation in detail.

The height of the jump is `JUMP_SPEED * JUMP_SPEED / (2 * GRAVITY)`. Real gravity is 9.81, but most games use two or three times as much, because a realistic jump feels as if it happened on the moon.

The argument `ground` is the height of the floor below the character. Where it comes from is explained in Building Game Worlds, in the section about stairs and heights.

## 8. Stamina

If running is always better than walking, nobody will ever walk. A bar that empties turns it into a decision.

```NVGT
#pragma console

class stamina_bar {
	float value = 100;
	bool exhausted = false;
	private float rest = 0;
	// Returns true if the character can run in this step.
	bool update(float seconds, bool wants_to_run) {
		if (wants_to_run and !exhausted) {
			value -= 25 * seconds;
			rest = 0;
			if (value <= 0) {
				value = 0;
				exhausted = true;
			}
			return !exhausted;
		}
		rest += seconds;
		if (rest > 1) value = fmin(100, value + 20 * seconds); // Recovery begins after a second of rest.
		if (value >= 30) exhausted = false;
		return false;
	}
}

void main() {
	stamina_bar s;
	const float STEP = 0.1;
	bool running = true;
	for (int i = 1; i <= 100; i++) { // 10 seconds with the key held down.
		bool now_running = s.update(STEP, true);
		if (now_running != running) println("After " + round(i * STEP, 1) + " seconds: " + (now_running ? "running" : "out of breath") + " at " + round(s.value, 0));
		running = now_running;
	}
}
```

Without the flag `exhausted`, a player who holds the key would run for a tenth of a second, stop, run again and so on, which sounds dreadful. It makes sure that the bar must recover to 30 before the character runs again. Whenever something switches on and off at a limit, use two different limits.

Breathing is the natural sound for this. Let it start before the bar is empty, so that the player can plan.

## 9. Inventory

An inventory has to answer: what do I have, does this still fit, and can I pay with it?

```NVGT
#pragma console

class item_type {
	string id, name;
	int stack; // How many fit into one slot.
	int price;
	item_type(const string&in id, const string&in name, int stack, int price) {
		this.id = id;
		this.name = name;
		this.stack = stack;
		this.price = price;
	}
}
dictionary item_types;
void define_item(const string&in id, const string&in name, int stack, int price) { item_types.set(id, @item_type(id, name, stack, price)); }
item_type@ get_item(const string&in id) {
	item_type@ t;
	if (!item_types.get(id, @t)) throw("There is no item called " + id);
	return t;
}

class item_slot {
	string id;
	int amount;
	item_slot(const string&in id, int amount) {
		this.id = id;
		this.amount = amount;
	}
}

class inventory {
	item_slot@[] slots;
	uint size;
	inventory(uint size) { this.size = size; }
	int count(const string&in id) const {
		int total = 0;
		for (uint i = 0; i < slots.length(); i++) {
			if (slots[i].id == id) total += slots[i].amount;
		}
		return total;
	}
	// Returns how many did NOT fit.
	int add(const string&in id, int amount) {
		int stack = get_item(id).stack;
		for (uint i = 0; i < slots.length() and amount > 0; i++) { // Fill up what is there first.
			if (slots[i].id != id) continue;
			int fits = stack - slots[i].amount;
			if (fits > amount) fits = amount;
			slots[i].amount += fits;
			amount -= fits;
		}
		while (amount > 0 and slots.length() < size) {
			int fits = amount > stack ? stack : amount;
			slots.insert_last(item_slot(id, fits));
			amount -= fits;
		}
		return amount;
	}
	// Takes all or nothing.
	bool remove(const string&in id, int amount) {
		if (amount < 1 or count(id) < amount) return false;
		for (int i = int(slots.length()) - 1; i >= 0 and amount > 0; i--) {
			if (slots[i].id != id) continue;
			int taken = amount > slots[i].amount ? slots[i].amount : amount;
			slots[i].amount -= taken;
			amount -= taken;
			if (slots[i].amount == 0) slots.remove_at(i);
		}
		return true;
	}
	string describe(uint i) const {
		item_type@ t = get_item(slots[i].id);
		return slots[i].amount == 1 ? t.name : t.name + ", " + slots[i].amount;
	}
}

void main() {
	define_item("arrow", "Arrow", 20, 1);
	define_item("potion", "Healing potion", 5, 25);
	define_item("sword", "Short sword", 1, 120);
	inventory bag(5);
	bag.add("sword", 1);
	bag.add("arrow", 15);
	bag.add("arrow", 30);
	println("Potions that didn't fit: " + bag.add("potion", 7));
	for (uint i = 0; i < bag.slots.length(); i++) println((i + 1) + ": " + bag.describe(i));
	println("Took 30 arrows: " + bag.remove("arrow", 30) + ", left: " + bag.count("arrow"));
	println("Took 30 more: " + bag.remove("arrow", 30) + ", left: " + bag.count("arrow"));
}
```

What an item is, such as its name and its price, is stored only once in the item type. The slots only contain the id and the amount. That keeps saved games small, and if you correct a price, it is right everywhere.

Two rules prevent the most common bugs. `add()` returns what didn't fit, so that the game can leave the rest on the floor instead of letting it vanish. And `remove()` takes either everything or nothing, so that nobody can pay with 30 arrows when they only have 15.

For the player, an inventory is a menu. Speak the name first and the amount after it, since the name is what they are looking for. Keep the order stable: a list that rearranges itself has to be read again from the start every time.

## 10. Equipment

A sword adds 4 to the strength, and a ring increases it by half. The obvious solution is to change the strength when the ring is put on and to change it back when it is taken off. This goes wrong sooner or later, because the strength was increased by something else in the meantime. After a week of play, the hero has a strength of 11.5 with bare hands.

Instead, never touch the base value. Keep a list of modifiers and calculate the result whenever it is needed:

```NVGT
#pragma console

class modifier {
	string source, stat;
	int add, percent;
	modifier(const string&in source, const string&in stat, int add, int percent = 0) {
		this.source = source;
		this.stat = stat;
		this.add = add;
		this.percent = percent;
	}
}

class character_stats {
	dictionary base;
	modifier@[] modifiers;
	int get(const string&in stat) {
		int value = 0, percent = 100;
		base.get(stat, value);
		for (uint i = 0; i < modifiers.length(); i++) {
			if (modifiers[i].stat != stat) continue;
			value += modifiers[i].add;
			percent += modifiers[i].percent;
		}
		value = value * percent / 100;
		return value < 0 ? 0 : value;
	}
	// Takes off a ring, or ends a spell, with everything that belongs to it.
	void remove_source(const string&in source) {
		for (int i = int(modifiers.length()) - 1; i >= 0; i--) {
			if (modifiers[i].source == source) modifiers.remove_at(i);
		}
	}
}

void main() {
	character_stats hero;
	hero.base.set("strength", 10);
	hero.modifiers.insert_last(modifier("iron sword", "strength", 4));
	hero.modifiers.insert_last(modifier("ring of rage", "strength", 0, 50));
	hero.modifiers.insert_last(modifier("ring of rage", "defense", -2));
	println("With everything: " + hero.get("strength")); // (10 + 4) * 1.5 = 21
	hero.remove_source("ring of rage");
	println("Without the ring: " + hero.get("strength")); // 14
	hero.remove_source("iron sword");
	println("With bare hands: " + hero.get("strength")); // Exactly 10 again
}
```

First everything is added, and then the percentages are added up and applied once. Another order gives other numbers, so decide on one and tell your players.

Spells and power-ups fit in here as well. The source is then the name of the spell.

## 11. Shops

```NVGT
#pragma console

enum trade_result { TRADE_DONE, TRADE_TOO_EXPENSIVE, TRADE_SOLD_OUT, TRADE_NO_ROOM, TRADE_NOTHING_TO_SELL }

class shop_offer {
	string name;
	int price, stock; // A stock of -1 never runs out.
	shop_offer(const string&in name, int price, int stock = -1) {
		this.name = name;
		this.price = price;
		this.stock = stock;
	}
}

class customer {
	int gold = 100, room = 3;
	dictionary goods;
	int count(const string&in name) {
		int n = 0;
		goods.get(name, n);
		return n;
	}
}

class shop {
	shop_offer@[] offers;
	int buy_back_percent = 50;
	int sale_price(shop_offer@ o) { return o.price * buy_back_percent / 100; }
	trade_result buy(customer@ c, uint index) {
		shop_offer@ o = offers[index];
		// Check everything first, and only then change anything.
		if (o.stock == 0) return TRADE_SOLD_OUT;
		if (c.gold < o.price) return TRADE_TOO_EXPENSIVE;
		if (c.room < 1) return TRADE_NO_ROOM;
		c.gold -= o.price;
		c.room--;
		c.goods.set(o.name, c.count(o.name) + 1);
		if (o.stock > 0) o.stock--;
		return TRADE_DONE;
	}
	trade_result sell(customer@ c, uint index) {
		shop_offer@ o = offers[index];
		if (c.count(o.name) < 1) return TRADE_NOTHING_TO_SELL;
		c.goods.set(o.name, c.count(o.name) - 1);
		c.room++;
		c.gold += sale_price(o);
		if (o.stock >= 0) o.stock++;
		return TRADE_DONE;
	}
	string describe(customer@ c, uint index) {
		shop_offer@ o = offers[index];
		string text = o.name + ", " + o.price + " gold";
		if (o.stock == 0) text += ", sold out";
		else if (o.price > c.gold) text += ", " + (o.price - c.gold) + " more than you have";
		if (c.count(o.name) > 0) text += ", you have " + c.count(o.name);
		return text;
	}
}

void main() {
	string[] messages = {"Thank you!", "You can't afford that.", "Sold out.", "Your bag is full.", "You don't have one."};
	shop smith;
	smith.offers.insert_last(shop_offer("Bandage", 10));
	smith.offers.insert_last(shop_offer("Silver sword", 80, 1));
	customer hero;
	println(messages[smith.buy(hero, 1)]);
	println(messages[smith.buy(hero, 1)]);
	println(messages[smith.buy(hero, 0)]);
	println(messages[smith.buy(hero, 0)]);
	println(messages[smith.buy(hero, 0)]);
	println(messages[smith.sell(hero, 1)] + " " + hero.gold + " gold");
	for (uint i = 0; i < smith.offers.length(); i++) println(smith.describe(hero, i));
}
```

Look at the order in `buy()`. All conditions are checked before the first change. If you take the money first and then notice that the bag is full, you have to give it back, and in every program that does this there is one case in which it is forgotten.

The shop buys for half of its price. If it paid more than it asks, even by a single coin after rounding, players would find out within a day and be rich.

`describe()` is made for a menu. It begins with what matters for the choice and says how much money is missing, so the player doesn't have to do arithmetic.

## 12. Crafting

```NVGT
#pragma console

class recipe {
	string result;
	string[] ingredients;
	recipe(const string&in result, string[]@ ingredients) {
		this.result = result;
		this.ingredients = ingredients;
		this.ingredients.sort_ascending();
	}
}

class workbench {
	recipe@[] recipes;
	// The order in which the player picks the ingredients doesn't matter.
	string craft(string[] chosen) {
		chosen.sort_ascending();
		for (uint i = 0; i < recipes.length(); i++) {
			if (join(recipes[i].ingredients, "+") == join(chosen, "+")) return recipes[i].result;
		}
		return "";
	}
}

void main() {
	workbench w;
	w.recipes.insert_last(recipe("torch", {"stick", "cloth", "oil"}));
	w.recipes.insert_last(recipe("rope", {"cloth", "cloth", "cloth"}));
	println("Oil, stick and cloth: " + w.craft({"oil", "stick", "cloth"}));
	println("Three times cloth: " + w.craft({"cloth", "cloth", "cloth"}));
	string result = w.craft({"oil", "oil"});
	println("Twice oil: " + (result.empty() ? "nothing useful" : result));
}
```

Both lists are sorted before they are compared, so the order doesn't matter, and an ingredient can be needed several times. If a combination is unknown, say something about it rather than nothing. "Oil doesn't stick to oil" is a joke and a hint at the same time. Never take away the ingredients of a failed attempt, or players will stop experimenting.

## 13. Experience and Levels

```NVGT
#pragma console

class hero {
	int level = 1, experience = 0, max_health = 20, strength = 5;
	int needed() const { return 50 * level * (level + 1); } // In total, for the next level: 100, 300, 600, 1000...
	// Returns the number of levels gained, as one big reward can be enough for several.
	int gain(int amount) {
		int gained = 0;
		experience += amount;
		while (level < 20 and experience >= needed()) {
			level++;
			gained++;
			max_health += 5;
			strength += level % 2 == 0 ? 1 : 2;
		}
		return gained;
	}
}

void main() {
	hero h;
	int[] rewards = {60, 30, 40, 500};
	for (uint i = 0; i < rewards.length(); i++) {
		int gained = h.gain(rewards[i]);
		string text = rewards[i] + " points.";
		if (gained > 0) text += " You reach level " + h.level + "! Health " + h.max_health + ", strength " + h.strength + ".";
		text += " " + (h.needed() - h.experience) + " to go.";
		println(text);
	}
}
```

The `while` loop is there because a single reward can be enough for several levels, as the last line of the output shows. With an `if` in its place, the hero would stay at level 3 until the next rat.

The formula in `needed()` decides how the game feels. Here, each level takes 100 points more than the one before: 100, 200, 300. If the enemies also give more and more points, that remains about the same number of fights. Print a table of your levels, along with the points of the enemies that the player meets at that stage, before you believe that it works.

## 14. Quests

A quest usually means: do something a certain number of times. The danger is that the code for quests ends up everywhere, in the fighting, in the doors and in the dialogues. Avoid that with events. Every part of the game reports what has happened, and the quest log finds out whether somebody is interested.

```NVGT
#pragma console

class quest {
	string id, title;
	string event; // What counts, such as "killed rat".
	int needed, progress = 0;
	string after; // The quest that must be finished first, or nothing.
	bool started = false, finished = false;
	quest(const string&in id, const string&in title, const string&in event, int needed, const string&in after = "") {
		this.id = id;
		this.title = title;
		this.event = event;
		this.needed = needed;
		this.after = after;
	}
}

class quest_log {
	quest@[] quests;
	quest@ find(const string&in id) {
		for (uint i = 0; i < quests.length(); i++) {
			if (quests[i].id == id) return quests[i];
		}
		return null;
	}
	bool can_start(quest@ q) {
		if (@q == null or q.started) return false;
		if (q.after.empty()) return true;
		quest@ before = find(q.after);
		return @before != null and before.finished;
	}
	bool start(const string&in id) {
		quest@ q = find(id);
		if (!can_start(q)) return false;
		q.started = true;
		return true;
	}
	// The rest of the game only reports what has happened. It doesn't need to know any quest.
	string[]@ report(const string&in event, int amount = 1) {
		string[] messages;
		for (uint i = 0; i < quests.length(); i++) {
			quest@ q = quests[i];
			if (!q.started or q.finished or q.event != event) continue;
			q.progress += amount;
			if (q.progress >= q.needed) {
				q.progress = q.needed;
				q.finished = true;
				messages.insert_last("Quest finished: " + q.title);
			} else messages.insert_last(q.title + ": " + q.progress + " of " + q.needed);
		}
		return messages;
	}
}

void main() {
	quest_log quests;
	quests.quests.insert_last(quest("rats", "Rats in the cellar", "killed rat", 2));
	quests.quests.insert_last(quest("king", "The rat king", "killed rat king", 1, "rats"));
	println("The king first? " + quests.start("king"));
	println("The rats? " + quests.start("rats"));
	string[] events = {"killed rat", "opened door", "killed rat", "killed rat"};
	for (uint i = 0; i < events.length(); i++) {
		string[]@ messages = quests.report(events[i]);
		for (uint j = 0; j < messages.length(); j++) println(messages[j]);
	}
	println("The king now? " + quests.start("king"));
}
```

A new quest is now a single line. Collecting, visiting a place and talking to a person work in the same way, with events such as "entered harbor" or "talked to smith".

Decide what counts before the quest was accepted. If the player has already killed all rats and only then hears about the reward, they must not be stuck. Either let new rats appear, or keep a statistic of all events and look at it when the quest starts.

A key that speaks all unfinished quests and their progress is indispensable. A player who comes back after a week remembers nothing.

## 15. Dialogue Trees

A conversation is a set of nodes. Each has something that is said, and answers that lead to other nodes.

```NVGT
#pragma console

class answer {
	string text, target; // An empty target ends the conversation.
	string needs, sets; // Flags, or nothing.
	answer(const string&in text, const string&in target, const string&in needs, const string&in sets) {
		this.text = text;
		this.target = target;
		this.needs = needs;
		this.sets = sets;
	}
}
class dialogue_node {
	string text;
	answer@[] answers;
	dialogue_node(const string&in text) { this.text = text; }
	dialogue_node@ add(const string&in text, const string&in target, const string&in needs = "", const string&in sets = "") {
		answers.insert_last(answer(text, target, needs, sets));
		return this;
	}
}

class dialogue {
	dictionary nodes;
	dictionary@ flags; // What the player has learned and done, shared by the whole game.
	string current;
	dialogue(dictionary@ flags) { @this.flags = flags; }
	dialogue_node@ add(const string&in id, const string&in text) {
		dialogue_node n(text);
		nodes.set(id, @n);
		return n;
	}
	dialogue_node@ get_node() {
		dialogue_node@ n;
		nodes.get(current, @n);
		return n;
	}
	answer@[]@ get_answers() {
		answer@[] result;
		dialogue_node@ n = get_node();
		for (uint i = 0; i < n.answers.length(); i++) {
			if (n.answers[i].needs.empty() or flags.exists(n.answers[i].needs)) result.insert_last(n.answers[i]);
		}
		return result;
	}
	void choose(answer@ a) {
		if (!a.sets.empty()) flags.set(a.sets, true);
		current = a.target;
	}
	// Finds answers that lead nowhere because of a typing error. Call it once when the game starts.
	string check() {
		string errors;
		string[]@ ids = nodes.get_keys();
		for (uint i = 0; i < ids.length(); i++) {
			dialogue_node@ n;
			nodes.get(ids[i], @n);
			for (uint j = 0; j < n.answers.length(); j++) {
				string target = n.answers[j].target;
				if (!target.empty() and !nodes.exists(target)) errors += ids[i] + " leads to " + target + ", which doesn't exist.\n";
			}
		}
		return errors;
	}
}

void main() {
	dictionary flags;
	dialogue smith(flags);
	smith.add("hello", "Welcome to my forge. What do you need?")
		.add("Do you know anything about the old mine?", "mine")
		.add("I have the key to the mine.", "key", "found key")
		.add("Goodbye.", "");
	smith.add("mine", "It has been closed for years. The key was lost at the river.")
		.add("I'll look for it.", "", "", "knows about key");
	smith.add("key", "Then take this lamp. You will need it.")
		.add("Thank you.", "", "", "has lamp");
	print(smith.check());
	// The player always takes the first answer. A game would offer them in a menu.
	for (int visit = 1; visit <= 2; visit++) {
		smith.current = "hello";
		while (!smith.current.empty()) {
			println("Smith: " + smith.get_node().text);
			answer@[]@ answers = smith.get_answers();
			for (uint i = 0; i < answers.length(); i++) println("  " + (i + 1) + ". " + answers[i].text);
			smith.choose(answers[visit == 2 and answers.length() > 2 ? 1 : 0]);
		}
		println("---");
		flags.set("found key", true);
	}
	println("Lamp: " + flags.exists("has lamp"));
}
```

The flags are the memory. An answer can set one, and another answer, even with a different person, only appears if it is set. Because the dictionary belongs to the whole game, finding the key can set a flag as well.

`check()` finds answers with a target that doesn't exist. Such typing errors otherwise remain hidden until a player takes that path. Call it when the program starts, at least while you are developing.

In the game, speak the text and offer the answers in a menu. Use the `menu` class from `menu.nvgt`, and make sure that the player can hear the text again, for example with the space bar. If you have recorded voices, the include `voiceover.nvgt` can play them. For long dialogues, it is more pleasant to keep the texts in files than in the code.

## 16. Combos

In a fighting game, down, forward and punch in quick succession throw a fireball. The program remembers the last keys and looks whether they end with a known combination.

```NVGT
#pragma console

class combo {
	string name, keys;
	combo(const string&in name, const string&in keys) {
		this.name = name;
		this.keys = keys;
	}
}

class combo_reader {
	combo@[] combos;
	int longest_pause = 400; // Milliseconds between two keys.
	private string history;
	private int64 last_time = 0;
	// Returns the name of the combo that this key completes, or an empty string.
	string press(const string&in key, int64 now) {
		if (now - last_time > longest_pause) history = "";
		last_time = now;
		history += key;
		combo@ best;
		for (uint i = 0; i < combos.length(); i++) {
			if (!history.ends_with(combos[i].keys)) continue;
			if (@best == null or combos[i].keys.length() > best.keys.length()) @best = combos[i];
		}
		if (@best == null) return "";
		history = ""; // The same keys don't count for the next combo.
		return best.name;
	}
}

void main() {
	combo_reader reader;
	// D is down, F is forward, P is punch and K is kick.
	reader.combos.insert_last(combo("fireball", "DFP"));
	reader.combos.insert_last(combo("whirlwind", "FDFP"));
	reader.combos.insert_last(combo("sweep", "DDK"));
	string keys = "DFPFDFPDDK";
	int[] pauses = {100, 150, 200, 100, 100, 120, 90, 700, 100, 900};
	int64 now = 0;
	for (uint i = 0; i < keys.length(); i++) {
		now += pauses[i];
		string name = reader.press(keys[i], now);
		if (!name.empty()) println(now + ": " + name);
	}
}
```

The output shows the fireball and the whirlwind, but no sweep: the player hesitated for 900 milliseconds before the last key.

If the keys end with several combos, the longest wins. Down, forward and punch are also the end of the whirlwind, and without this rule it could never be performed. The opposite case is a trap, though. If one combo is the *beginning* of another, such as DF and DFP, the short one is triggered first and clears the history. Avoid such pairs when you invent your combos.

Be generous with the time. 400 milliseconds between two keys are comfortable for most people, 200 only for practiced ones. Better still, make it an option.

## 17. Power-Ups

```NVGT
#pragma console

class power_ups {
	private dictionary ends;
	int longest = 30000; // Nobody can collect more than 30 seconds.
	void collect(const string&in name, int duration, int64 now) {
		int64 end = time_left(name, now) + duration;
		if (end > longest) end = longest;
		ends.set(name, now + end);
	}
	int64 time_left(const string&in name, int64 now) {
		int64 end = 0;
		if (!ends.get(name, end) or end <= now) return 0;
		return end - now;
	}
	bool is_active(const string&in name, int64 now) { return time_left(name, now) > 0; }
	// Returns the names of those that have ended since the last call, so that each end can be announced once.
	string[]@ update(int64 now) {
		string[] over;
		string[]@ names = ends.get_keys();
		for (uint i = 0; i < names.length(); i++) {
			if (is_active(names[i], now)) continue;
			over.insert_last(names[i]);
			ends.delete(names[i]);
		}
		return over;
	}
}

void main() {
	power_ups p;
	p.collect("double speed", 5000, 0);
	p.collect("shield", 3000, 1000);
	p.collect("double speed", 5000, 2000); // 3 seconds were left, so this makes 8.
	for (int64 now = 0; now <= 12000; now += 1000) {
		string[]@ over = p.update(now);
		for (uint i = 0; i < over.length(); i++) println(now + ": " + over[i] + " is over");
	}
}
```

There are three ways to treat a second power-up of the same kind: start over, add the time, or increase the strength. This class adds the time, up to a limit. Increasing the strength is the most exciting one and the hardest to balance.

`update()` returns the names of those that have just ended, so the end can be announced. An earlier warning is even better. When `time_left()` falls below three seconds, play a ticking sound, so that nobody is surprised in the middle of a horde without a shield.

## 18. Waves of Enemies

```NVGT
#pragma console

class wave_director {
	int wave = 0;
	int alive = 0; // Lowered by the game when an enemy dies.
	int max_alive = 3; // More at once can't be told apart by ear.
	int pause = 5000;
	private int to_spawn = 0;
	private int64 next_time = 0;
	private random_pcg@ rng;
	wave_director(random_pcg@ rng) { @this.rng = rng; }
	// Returns the kind of enemy to create now, or an empty string.
	string update(int64 now) {
		if (now < next_time) return "";
		if (to_spawn == 0) {
			if (alive > 0) return ""; // The last ones of this wave are still there.
			wave++;
			to_spawn = 2 + wave * 2;
			next_time = now + pause;
			return "";
		}
		if (alive >= max_alive) return "";
		to_spawn--;
		alive++;
		next_time = now + 800;
		if (to_spawn == 0 and wave % 3 == 0) return "ogre"; // Every third wave ends with a big one.
		return rng.range(1, 10) <= wave ? "wolf" : "rat"; // Wolves become more and more common.
	}
}

void main() {
	random_pcg rng(5);
	wave_director director(rng);
	string[] line;
	int last_wave = 0;
	int64 next_death = 0;
	for (int64 now = 0; director.wave < 4; now += 100) {
		string enemy = director.update(now);
		if (director.wave != last_wave) {
			if (last_wave > 0) println("Wave " + last_wave + ": " + join(line, ", "));
			line.resize(0);
			last_wave = director.wave;
		}
		if (!enemy.empty()) line.insert_last(enemy);
		if (director.alive > 0 and now >= next_death) { // The player defeats one enemy every 2 seconds.
			director.alive--;
			next_death = now + 2000;
		}
	}
}
```

A wave has a rhythm: the pause in which the player reloads and breathes, the trickle of enemies, the end. The pause matters more than you may think. Without it, a game is exhausting but not exciting.

`max_alive` limits how many enemies exist at once, no matter how large the wave is. This protects the player's ears. Hardly anybody can keep track of more than three or four moving sounds. Beyond that, a crowd becomes noise. The page about enemies and artificial intelligence discusses this further.

The difficulty comes from two numbers, the size of the wave and the chance of a wolf. Print the first 20 waves as in this program and read them. If wave 10 consists of 22 wolves, as it does here, you notice that before your players do.

## 19. Score and Multiplier

```NVGT
#pragma console

class score_counter {
	int score = 0, multiplier = 1;
	private int streak = 0;
	private int64 last_hit = -100000;
	void hit(int points, int64 now) {
		if (now - last_hit > 3000) reset_streak();
		last_hit = now;
		streak++;
		multiplier = 1 + streak / 3; // Every third hit in a row.
		if (multiplier > 5) multiplier = 5;
		score += points * multiplier;
	}
	void miss() { reset_streak(); }
	private void reset_streak() {
		streak = 0;
		multiplier = 1;
	}
}

void main() {
	score_counter s;
	for (int i = 1; i <= 7; i++) {
		s.hit(10, i * 1000);
		println("Hit " + i + ": times " + s.multiplier + ", score " + s.score);
	}
	s.miss();
	s.hit(10, 8000);
	println("After a miss: times " + s.multiplier + ", score " + s.score);
}
```

A multiplier rewards those who play well without interruption, and gives them something to lose. Let the player hear it: raise the pitch of the hit sound with each level, and play something disappointing when it falls back. Then nobody has to ask for the number during the game.

Give points for what you want to see. If waiting in a corner is safe and brings the same score as an attack, players will wait in a corner and complain that your game is boring.

## 20. High Scores

```NVGT
#pragma console

class high_scores {
	string[] names;
	int[] scores;
	uint size = 10;
	// Returns the rank from 1, or 0 if the score isn't good enough.
	int add(const string&in name, int score) {
		uint position = 0;
		while (position < scores.length() and scores[position] >= score) position++; // Who came first stays ahead.
		if (position >= size) return 0;
		scores.insert_at(position, score);
		names.insert_at(position, name);
		if (scores.length() > size) {
			scores.resize(size);
			names.resize(size);
		}
		return position + 1;
	}
	string to_text() const {
		string text;
		for (uint i = 0; i < names.length(); i++) text += scores[i] + "\t" + names[i] + "\n";
		return text;
	}
	void from_text(const string&in text) {
		names.resize(0);
		scores.resize(0);
		string[]@ lines = text.split("\n");
		for (uint i = 0; i < lines.length(); i++) {
			int tab = lines[i].find("\t");
			if (tab < 1) continue; // Skip what isn't a score.
			add(lines[i].substr(tab + 1), parse_int(lines[i].substr(0, tab)));
		}
	}
}

void main() {
	high_scores table;
	table.size = 3;
	println("Anna: rank " + table.add("Anna", 500));
	println("Ben: rank " + table.add("Ben", 800));
	println("Chris: rank " + table.add("Chris", 500));
	println("Dana: rank " + table.add("Dana", 100));
	println("Eve: rank " + table.add("Eve", 600));
	high_scores loaded;
	loaded.from_text(table.to_text());
	for (uint i = 0; i < loaded.names.length(); i++) println((i + 1) + ". " + loaded.names[i] + ", " + loaded.scores[i]);
}
```

To save the table, pass the result of `to_text()` to `file_put_contents()`, and the content returned by `file_get_contents()` to `from_text()`. Write to a folder that belongs to the user, such as one within `DIRECTORY_APPDATA`, because the folder of an installed program is often write-protected.

If the score of a newcomer equals an old one, the old one stays ahead. The name comes last in each line, so it may contain spaces. It must not contain line breaks or tabs, so remove those from what the player types.

Such a file can be changed with any text editor. If that bothers you, encrypt it with `string_aes_encrypt()`, or save it with the include `save_game.nvgt`. That is enough against curious players, but not for a contest on the internet, as the key is within your game.

## 21. Achievements

Achievements are easy if the game keeps statistics anyway. The include `stat_set.nvgt` does that.

```NVGT
#pragma console
#include "stat_set.nvgt"

class achievement {
	string title, stat_name;
	int needed;
	bool unlocked = false;
	achievement(const string&in title, const string&in stat_name, int needed) {
		this.title = title;
		this.stat_name = stat_name;
		this.needed = needed;
	}
}

class achievement_list {
	stat_set stats;
	achievement@[] achievements;
	void define(const string&in title, const string&in stat_name, int needed) {
		if (!stats.exists(stat_name)) stats.add(stat_name, 0);
		achievements.insert_last(achievement(title, stat_name, needed));
	}
	// Changes a statistic and returns the titles that this has unlocked.
	string[]@ count(const string&in stat_name, int amount = 1) {
		stats.mod(stat_name, amount);
		string[] unlocked;
		for (uint i = 0; i < achievements.length(); i++) {
			achievement@ a = achievements[i];
			if (a.unlocked or a.stat_name != stat_name or double(stats[stat_name]) < a.needed) continue;
			a.unlocked = true;
			unlocked.insert_last(a.title);
		}
		return unlocked;
	}
}

void main() {
	achievement_list list;
	list.define("First steps", "steps", 1);
	list.define("Wanderer", "steps", 1000);
	list.define("Collector", "coins", 50);
	string[]@ titles = list.count("steps");
	println(join(titles, ", "));
	@titles = list.count("steps", 5000);
	println(join(titles, ", "));
	@titles = list.count("coins", 20);
	println("Coins: " + int(list.stats["coins"].val) + " of 50, new: " + titles.length());
}
```

As with quests, the rest of the game only counts, and doesn't know which achievements exist. A statistic that is added later begins at 0, even for players who have already walked thousands of steps, so count more than you need from the first version on.

Save the statistics with `serialize()` and the titles of what was unlocked along with them. Announce an achievement with a short sound and speak its title when things are calm. In the middle of a fight, it is a distraction.

## 22. Turn Order

In the simplest game, everybody has a turn one after the other. If the characters have different speeds, a fast one should get more turns:

```NVGT
#pragma console

class fighter {
	string name;
	int speed, charge = 0;
	bool alive = true;
	fighter(const string&in name, int speed) {
		this.name = name;
		this.speed = speed; // Must be at least 1, or nobody's turn ever comes.
	}
}

class turn_order {
	fighter@[] fighters;
	// Everybody gains charge according to their speed. Whoever has 100 first acts.
	fighter@ next() {
		int living = 0;
		for (uint i = 0; i < fighters.length(); i++) {
			if (fighters[i].alive) living++;
		}
		if (living == 0) return null;
		while (true) {
			fighter@ best;
			for (uint i = 0; i < fighters.length(); i++) {
				fighter@ f = fighters[i];
				if (f.alive and f.charge >= 100 and (@best == null or f.charge > best.charge)) @best = f;
			}
			if (@best != null) {
				best.charge -= 100;
				return best;
			}
			for (uint i = 0; i < fighters.length(); i++) fighters[i].charge += fighters[i].speed;
		}
		return null;
	}
	// The names of the next few turns, without changing anything.
	string preview(int count) {
		int[] charges;
		string text;
		for (uint i = 0; i < fighters.length(); i++) charges.insert_last(fighters[i].charge);
		for (int i = 0; i < count; i++) text += (i > 0 ? ", " : "") + next().name;
		for (uint i = 0; i < fighters.length(); i++) fighters[i].charge = charges[i];
		return text;
	}
}

void main() {
	turn_order order;
	order.fighters.insert_last(fighter("Hero", 10));
	order.fighters.insert_last(fighter("Wolf", 15));
	order.fighters.insert_last(fighter("Troll", 5));
	println(order.preview(12));
	order.fighters[1].alive = false;
	println("Without the wolf: " + order.preview(6));
}
```

The wolf with a speed of 15 has three turns for each one of the troll. Nobody has to wait forever, because the charge is kept when somebody else is quicker.

The preview is a gift to those who like to plan. Without it, players can't know that they had better defend themselves now. Call it with a key, and speak the next four or five names.

If a spell changes the speed of a fighter, the order changes by itself from that moment on. If a fighter joins the battle later, give them a charge of 0.

## 23. Timing Windows

In a rhythm game, but also when parrying a blow, it is about pressing a key at the right moment. The result should not only be right or wrong, but tell the player in which direction they were off.

```NVGT
#pragma console

enum judgement { JUDGE_MISS, JUDGE_LATE, JUDGE_EARLY, JUDGE_GOOD, JUDGE_PERFECT }

judgement judge(int64 pressed, int64 expected) {
	int64 difference = pressed - expected;
	int64 distance = difference < 0 ? -difference : difference;
	if (distance <= 50) return JUDGE_PERFECT;
	if (distance <= 110) return JUDGE_GOOD;
	if (distance <= 200) return difference < 0 ? JUDGE_EARLY : JUDGE_LATE;
	return JUDGE_MISS;
}

void main() {
	string[] names = {"miss", "too late", "too early", "good", "perfect"};
	int[] presses = {980, 1090, 1180, 850, 1400};
	int offset = 30; // This player's equipment is 30 milliseconds late, as measured by a small test.
	for (uint i = 0; i < presses.length(); i++) println(presses[i] + ": " + names[judge(presses[i] - offset, 1000)]);
}
```

A window of 50 milliseconds in both directions is what trained players achieve. For a parry in an adventure game, 200 or more are appropriate.

The variable `offset` deserves attention. Between the command to play a sound and the moment the player hears it lies a delay, which can exceed 200 milliseconds with wireless headphones. Offer a small test in your options: play a regular beat, let the player tap along 16 times, and take the average difference as the offset.

## 24. Cards

```NVGT
#pragma console

class card_deck {
	string[] draw_pile, discard_pile;
	private random_pcg@ rng;
	card_deck(random_pcg@ rng) { @this.rng = rng; }
	// Returns false if no card is left anywhere.
	bool draw(string&out card) {
		if (draw_pile.length() == 0) {
			draw_pile = discard_pile;
			discard_pile.resize(0);
			draw_pile.shuffle(rng);
		}
		if (draw_pile.length() == 0) return false;
		card = draw_pile[draw_pile.length() - 1];
		draw_pile.remove_last();
		return true;
	}
	void discard(const string&in card) { discard_pile.insert_last(card); }
}

void main() {
	random_pcg rng(11);
	card_deck deck(rng);
	string[] suits = {"clubs", "hearts"};
	for (uint s = 0; s < suits.length(); s++) {
		for (int value = 1; value <= 4; value++) deck.draw_pile.insert_last(value + " of " + suits[s]);
	}
	deck.draw_pile.shuffle(rng);
	for (int turn = 1; turn <= 3; turn++) {
		string[] hand;
		for (int i = 0; i < 3; i++) {
			string card;
			if (deck.draw(card)) hand.insert_last(card);
		}
		println("Turn " + turn + ": " + join(hand, ", "));
		for (uint i = 0; i < hand.length(); i++) deck.discard(hand[i]);
	}
}
```

A deck has three places: the pile you draw from, the hand, and the discard pile. When the first is empty, the discarded cards are shuffled and used again. Every card is always in exactly one of these places. If cards seem to multiply in your game, count all three and find the moment at which the sum changes.

In the program, the third hand contains the 3 of hearts from the first one, because the pile ran out after two cards.

For the player, sort the hand and let them move through it with the arrow keys. Announce the position only on request, and say what is playable. Those who can see recognize that at a glance, and those who listen should not have to try every card.

## 25. Save Points

```NVGT
#pragma console

class run_state {
	int x = 0, health = 10, coins = 0;
	dictionary taken; // Ids of the coins that are gone.
	string save() const {
		dictionary d;
		d.set("x", x);
		d.set("health", health);
		d.set("coins", coins);
		d.set("taken", join(taken.get_keys(), ","));
		return d.serialize();
	}
	bool load(const string&in text) {
		dictionary@ d = deserialize(text);
		int new_x, new_health, new_coins;
		string ids;
		if (@d == null or !d.get("x", new_x) or !d.get("health", new_health) or !d.get("coins", new_coins) or !d.get("taken", ids)) return false;
		x = new_x;
		health = new_health;
		coins = new_coins;
		taken.delete_all();
		string[]@ list = ids.split(",");
		for (uint i = 0; i < list.length(); i++) {
			if (!list[i].empty()) taken.set(list[i], true);
		}
		return true;
	}
}

void main() {
	run_state state;
	state.x = 40;
	state.coins = 1;
	state.taken.set("coin 1", true);
	string checkpoint = state.save(); // The player reaches a save point.
	state.x = 62;
	state.health = 0; // And then a trap.
	state.coins = 2;
	state.taken.set("coin 2", true);
	println("Loaded: " + state.load(checkpoint));
	println("x " + state.x + ", health " + state.health + ", coins " + state.coins + ", coin 2 taken: " + state.taken.exists("coin 2"));
}
```

The state of the run consists of everything that must be the same after loading: the position, the health, the coins, and which coins are gone. The last one is forgotten most often. Either the coins come back every time and players collect them again and again, or they are missing although the player never got them.

Because the state is in a class of its own, there is no danger of leaving something out when starting over. All values are read into variables first, and are only used once all of them were found. A damaged save thus leaves the running game untouched.

The checkpoint here is a string in memory, which is right for a trap that throws you back by a minute. For saves on the disk, use `save_game.nvgt`. It takes care of slots, versions, damaged files and an interruption during the writing.

Where should save points be? After something difficult, not before a long walk. Nobody wants to listen to the same story three times because the fight comes after it.

## 26. Cutscenes That Can Be Skipped

A cutscene is a list of steps with pauses. It must be possible to skip it, since a player who hears it for the fifth time loses their patience. But some steps change the world, and those must happen in any case.

```NVGT
#pragma console

funcdef void scene_action();

class scene_step {
	int duration;
	scene_action@ action;
	bool essential; // Must also happen if the scene is skipped.
	scene_step(int duration, scene_action@ action, bool essential) {
		this.duration = duration;
		@this.action = action;
		this.essential = essential;
	}
}

class cutscene {
	private scene_step@[] steps;
	private uint position = 0;
	private int64 next_time = 0;
	cutscene@ add(int duration, scene_action@ action, bool essential = false) {
		steps.insert_last(scene_step(duration, action, essential));
		return this;
	}
	void start(int64 now) {
		position = 0;
		next_time = now;
	}
	// Returns false when the scene is over.
	bool update(int64 now) {
		while (now >= next_time) {
			if (position >= steps.length()) return false;
			scene_step@ s = steps[position++];
			next_time += s.duration;
			s.action();
		}
		return true;
	}
	void skip() {
		for (; position < steps.length(); position++) {
			if (steps[position].essential) steps[position].action();
		}
		next_time = 0;
	}
}

bool gate_open = false;
void king_speaks() { println("King: The enemy is at the gate!"); }
void gate_opens() {
	gate_open = true;
	println("The gate opens.");
}
void king_leaves() { println("King: Good luck."); }

void main() {
	cutscene intro;
	intro.add(3000, king_speaks).add(1500, gate_opens, true).add(1000, king_leaves);
	intro.start(0);
	for (int64 now = 0; intro.update(now); now += 100) {
		if (now == 1000) { // The player has heard this before and presses enter.
			println("Skipped.");
			intro.skip();
		}
	}
	println("The game starts. Gate open: " + gate_open);
}
```

The step that opens the gate is marked as essential, so it is also carried out when the scene is skipped. Forgetting this is a classic: the gate stays shut for everybody who is in a hurry.

The scene is updated by the main loop instead of using `wait()`. This way, the player can skip it at any time, and ambient sounds continue. When you skip, remember to stop the voice that is still speaking.

For longer scenes with branches, the include `task_scheduler.nvgt` is an alternative.

## 27. Tweening

Values that jump sound cheap. Music shouldn't switch off but fade out, and a lift should start gently. The include `tween.nvgt` moves a number from one value to another within a given time, along a curve.

```NVGT
#pragma console
#include "tween.nvgt"

void main() {
	tween_group tweens;
	// Danger music that fades in quickly at first and then settles.
	tween@ volume = tweens.add(tween(-40, -5, 400, ease_out_quad));
	// A lift that starts and stops gently, from one position to another.
	tween@ ride = tweens.add(tween(0, 1, 400, ease_in_out_sine));
	vector bottom(5, 5, 0), top(5, 5, 12);
	timer report;
	while (tweens.size > 0) {
		wait(5);
		tweens.update();
		if (report.tick(100)) println("Volume " + round(volume.value, 0) + " decibels, lift at a height of " + round(ride.interpolate(bottom, top).z, 1));
	}
	// Danger comes back while the music is still fading out: no jump, whatever the present value is.
	volume.retarget(-40, 1000);
	wait(200);
	double before = volume.value;
	volume.retarget(-5, 300);
	println("Continues where it was: " + (abs(volume.value - before) < 1));
}
```

`interpolate()` moves a position with the same curve. `retarget()` is for a change of mind on the way: it continues from the present value, so nothing jumps if the danger returns while the music is still fading.

Which curve? `ease_out` functions react at once and settle gently, which suits everything the player has triggered. `ease_in_out` functions suit things that move by themselves, such as lifts and doors. Leave `ease_out_bounce` and `ease_out_elastic` for jokes and for menus.

The tweens measure real time. When your game is paused, call `pause()` and `resume()` of the group.

## Putting Recipes Together

A few habits help when these classes meet in a real game:

* **Pass the time and the random generator in**, as all recipes do. Then everything pauses together, and you can test with fixed seeds.
* **Check everything before you change anything.** This applies to shops, inventories, spells and saves alike.
* **Return what happened.** The caller decides what it sounds like.
* **Refer to things by an id** rather than by a position in a list, at the latest when they are saved. Positions change when you add something in the next version.
* **Give every silent state a sound.** Stunned, protected, exhausted, reloading: if the player can't hear it, it feels like a bug.

## Exercises

1. Combine the recipes for health and equipment, so that the armor comes from the modifiers.
2. Write a weapon that does poison damage, with the classes from recipes 3 and 4.
3. Extend the quest log so that a quest gives a reward from a loot table.
4. Let the shop raise its prices by ten percent for each day on which the player buys something, and lower them again while the player stays away. Use the clock from recipe 1.
5. Add a card game for two to the deck, in which the higher card wins. Play it a thousand times with fixed seeds, and find out whether the player who begins has an advantage.
6. Take the wave director and print for each wave the total health of all enemies. By how much does it grow, and would your weapon keep up?

The page Enemies and Artificial Intelligence shows how to fill the waves with opponents who think, and Building Game Worlds creates the places in which all this happens.

# Enemies and Artificial Intelligence

An enemy in a game doesn't have to be intelligent. It has to be interesting. This page begins with a creature that does nothing but walk towards the player, and gives it, step by step, warnings, ears, eyes, a memory, a plan and a pack. At the end you will find a complete little game with a guard to sneak past, and a way to try out opponents thousands of times without playing yourself.

You should know functions, classes and arrays. The programs print what happens, so you can run them from the console and read the result. Only the last game opens a window and makes sounds, which it generates itself.

All of the programs receive the time in milliseconds as an argument called `now`, instead of using timers. This way, a fight of a minute can be calculated in an instant, and everything stops when the game is paused. In your main loop, use the clock from the first recipe of the Game Mechanics Cookbook.

## The Creature That Walks Towards You

This is all that an enemy needs:

```NVGT
#pragma console

int player_x = 12;
int player_health = 10;

class zombie {
	int x = 0;
	int step_time = 600; // Milliseconds from one step to the next.
	int attack_time = 1200;
	int64 next_action = 0;
	string update(int64 now) {
		if (now < next_action) return "";
		int distance = player_x > x ? player_x - x : x - player_x;
		if (distance <= 1) {
			next_action = now + attack_time;
			player_health -= 2;
			return "attack";
		}
		next_action = now + step_time;
		x += player_x > x ? 1 : -1;
		return "step";
	}
}

void main() {
	zombie z;
	for (int64 now = 0; player_health > 0; now += 50) {
		string action = z.update(now);
		if (action == "attack") println(now + ": the zombie hits you, " + player_health + " health left");
		else if (action == "step" and z.x % 5 == 0) println(now + ": the zombie is at " + z.x);
	}
}
```

There is one rule: if the player is next to me, hit, otherwise take a step. The variable `next_action` makes it wait in between. Without it, the zombie would act in each iteration of the loop, take 200 steps per second, and the player would be dead before the first sound had ended.

Don't underestimate this creature. Ten of them, with different speeds and coming from both sides, are a complete game. Before you make something more clever, ask yourself whether the player would notice.

It has a weakness, however. It hits without any warning.

## A Fair Attack

People who see the screen watch how the monster raises its arm. People who listen need a sound for that. So divide each attack into three parts: the windup, which can be heard, the strike, and the recovery, in which the monster is helpless.

```NVGT
#pragma console

enum monster_phase { PHASE_READY, PHASE_WINDUP, PHASE_RECOVERY }

class monster {
	int x = 0;
	int reach = 1;
	int windup = 500, recovery = 900; // Milliseconds.
	monster_phase phase = PHASE_READY;
	private int64 phase_end = 0;
	// Returns what can be heard at this moment: "growl", "hit", "miss" or nothing.
	string update(int64 now, int player_x) {
		if (now < phase_end) return "";
		if (phase == PHASE_READY) {
			if (abs(player_x - x) > reach) return "";
			phase = PHASE_WINDUP;
			phase_end = now + windup;
			return "growl";
		}
		if (phase == PHASE_WINDUP) { // Now it strikes. Only now it matters where the player is.
			phase = PHASE_RECOVERY;
			phase_end = now + recovery;
			return abs(player_x - x) <= reach ? "hit" : "miss";
		}
		phase = PHASE_READY;
		return "";
	}
}

void main() {
	int[] reactions = {300, 700}; // The first player steps back quickly, the second one slowly.
	for (uint i = 0; i < reactions.length(); i++) {
		monster m;
		int player_x = 1;
		int64 flee_at = -1;
		string log;
		for (int64 now = 0; now < 1400; now += 10) {
			if (now == flee_at) player_x = 3;
			string heard = m.update(now, player_x);
			if (heard == "growl") flee_at = now + reactions[i];
			if (!heard.empty()) log += now + " " + heard + "  ";
		}
		println("Reaction " + reactions[i] + ": " + log);
	}
}
```

The output shows why this makes a game out of it. Both players hear the growl at 0. The first one steps back after 300 milliseconds, and the strike misses. The second one takes 700 and is hit.

The most important line is the one that checks the distance at the moment of the *strike*. If the decision were made at the growl, stepping back would be useless, and the warning a mockery.

How long should the warning be? A simple reaction to an expected sound takes about a quarter of a second. Recognizing a sound, deciding what to do and pressing the right key takes two to three times as long. Add the length of the sound itself, if only its end tells what is coming. For a first enemy, 800 milliseconds are a good value. Under 400, only those who know the pattern by heart will succeed.

The recovery is a gift: it is the time in which the player can strike back. Long windups and long recoveries make a heavy, slow opponent, short ones a nervous one. With these two numbers, you can create a dozen characters without any further code.

## Hearing

An enemy that always knows where you are can't be fooled. If it has to hear you, the player has something to do: sneak, wait, or throw a stone into the other corner.

Every action of the player makes a noise with a certain loudness. Whether it is heard depends on the distance and on the walls in between.

```NVGT
#pragma console

string[] rows = {
	"###########",
	"#....#....#",
	"#....#....#",
	"#.........#",
	"###########"
};
bool is_wall(int x, int y) { return rows[rows.length() - 1 - y].substr(x, 1) == "#"; }

class noise {
	int x, y;
	double loudness; // From how many steps away it can be heard without any walls.
	noise(int x, int y, double loudness) {
		this.x = x;
		this.y = y;
		this.loudness = loudness;
	}
}

// Counts the walls on the straight line between two tiles.
int walls_between(int x1, int y1, int x2, int y2) {
	int steps = int(fmax(abs(x2 - x1), abs(y2 - y1)));
	int walls = 0;
	for (int i = 1; i < steps; i++) {
		int x = int(round(x1 + double(x2 - x1) * i / steps, 0));
		int y = int(round(y1 + double(y2 - y1) * i / steps, 0));
		if (is_wall(x, y)) walls++;
	}
	return walls;
}

bool can_hear(int x, int y, noise@ n) {
	double distance = sqrt(double((n.x - x) * (n.x - x) + (n.y - y) * (n.y - y)));
	return distance + walls_between(x, y, n.x, n.y) * 6 <= n.loudness; // A wall counts as much as 6 steps.
}

void main() {
	// The guard stands at 2, 3 in the western room.
	noise@[] noises = {noise(4, 1, 4), noise(8, 3, 4), noise(8, 3, 8), noise(8, 3, 25), noise(8, 1, 8)};
	string[] names = {"Sneaking nearby", "Sneaking behind the wall", "Walking behind the wall", "A shot behind the wall", "Walking in the south, behind the wall"};
	for (uint i = 0; i < noises.length(); i++) println(names[i] + ": " + (can_hear(2, 3, noises[i]) ? "heard" : "not heard"));
}
```

The loudness is a distance: how far away something can be heard if nothing is in between. That makes the numbers easy to choose. Sneaking has 4, walking 8, a shot 25. Each wall swallows 6 steps. The straight line decides, even if there is a way around: the last noise comes from only 6 steps away and there is a passage in the south, but the line to it runs through the wall. If you want the sound to take the way through the passage, use the length of a path found by the pathfinder as the distance.

It is good to remember *where* a noise came from, not who made it. The enemy goes to the place of the noise, and the player may have left long ago. The same goes for the stone. It needs no code of its own, since it is just another noise at another place.

The player should be able to estimate how loud they are. That is easy in an audio game, because they hear their own steps. Let sneaking sound quiet, and let gravel crunch.

## Sight

A look has a range and a direction, and walls end it:

```NVGT
#pragma console

string[] rows = {
	"############",
	"#..........#",
	"#.....#....#",
	"#..........#",
	"############"
};
bool is_wall(int x, int y) { return rows[rows.length() - 1 - y].substr(x, 1) == "#"; }

bool clear_line(int x1, int y1, int x2, int y2) {
	int steps = int(fmax(abs(x2 - x1), abs(y2 - y1)));
	for (int i = 1; i < steps; i++) {
		int x = int(round(x1 + double(x2 - x1) * i / steps, 0));
		int y = int(round(y1 + double(y2 - y1) * i / steps, 0));
		if (is_wall(x, y)) return false;
	}
	return true;
}

class guard {
	int x, y;
	double facing = 0; // Degrees: 0 is north, 90 is east.
	double range = 8, field = 120;
	double suspicion = 0; // At 1, the guard is certain.
	bool can_see(int tx, int ty) {
		double dx = tx - x, dy = ty - y;
		double distance = sqrt(dx * dx + dy * dy);
		if (distance > range) return false;
		if (distance > 1) { // Somebody right beside the guard is noticed in any direction.
			double angle = atan2(dx, dy) * 180 / 3.14159265;
			double difference = abs(angle - facing) % 360;
			if (difference > 180) difference = 360 - difference;
			if (difference > field / 2) return false;
		}
		return clear_line(x, y, tx, ty);
	}
	// The nearer the player, the faster they are recognized.
	void update(double seconds, int tx, int ty) {
		if (can_see(tx, ty)) {
			double distance = sqrt(double((tx - x) * (tx - x) + (ty - y) * (ty - y)));
			suspicion = fmin(1, suspicion + seconds * (distance <= 2 ? 4.0 : 2.0 / distance));
		} else suspicion = fmax(0, suspicion - seconds * 0.25);
	}
}

void main() {
	guard g;
	g.x = 4;
	g.y = 2;
	g.facing = 90; // To the east, towards the pillar at 6, 2.
	println("In front: " + g.can_see(7, 3));
	println("Behind the pillar: " + g.can_see(8, 2));
	println("Right behind the guard: " + g.can_see(3, 2) + ", three steps behind: " + g.can_see(1, 2));
	double time = 0;
	while (g.suspicion < 1) {
		g.update(0.1, 8, 3);
		time += 0.1;
	}
	println("At 4 steps, the player is recognized after " + round(time, 1) + " seconds");
}
```

`can_see()` asks three questions, from the cheapest to the most expensive. Is the player near enough? Are they within the field of view? Is the line free? The angle deserves attention. The difference between 350 and 10 degrees is 20 and not 340, which is what the line with 360 takes care of.

And then there is `suspicion`. If the guard raised the alarm in the moment in which they see the player, there would be no time to react. Therefore it grows, faster at a short distance than at a long one, and falls slowly when the player disappears.

This is where games for the ear have to be especially careful, because **the player can't see that they are being seen**. In a game with graphics, the player looks at the guard and knows where the guard is looking. You must replace that. Some possibilities:

* The guard hums or mumbles, and the sound is muffled if they look in the other direction.
* When suspicion begins to grow, there is a sound that rises with it. If the player steps back at that moment, it falls again.
* The guard says what they think: "Is somebody there?" and later "Must have been the wind." This sounds like a joke, but it is the best display of a state that has ever been invented.

## A Memory: State Machines

Now the guard can hear and see. What do they do with it? If you write all of this as a chain of `if` statements, it will soon be impossible to follow. Better to say that the guard is always in exactly one state, such as patrolling or chasing, and to write down what leads from one to the other. The include `state_machine.nvgt` is made for that.

```NVGT
#pragma console
#include "state_machine.nvgt"

const int NO_PLACE = -1000;

class guard {
	int x = 0, home = 0;
	int heard_at = NO_PLACE; // Where the guard has heard something.
	int last_seen = NO_PLACE;
	bool sees_player = false;
	int64 now = 0, search_until = 0;
	state_machine brain;
	guard() {
		brain.add_state("patrol", state_callback(patrol));
		brain.add_state("investigate", state_callback(investigate));
		brain.add_state("chase", state_callback(chase));
		brain.add_state("search", null, state_callback(start_search));
		brain.add_state("return", state_callback(go_home));
		brain.add_transition("", "chase", state_condition(is_player_visible)); // From everywhere. The first one that is true wins.
		brain.add_transition("chase", "search", state_condition(lost_player));
		brain.add_transition("patrol", "investigate", state_condition(heard_something));
		brain.add_transition("search", "investigate", state_condition(heard_something));
		brain.add_transition("return", "investigate", state_condition(heard_something));
		brain.add_transition("investigate", "search", state_condition(is_at_noise));
		brain.add_transition("search", "return", state_condition(is_search_over));
		brain.add_transition("return", "patrol", state_condition(is_home));
		brain.change("patrol");
	}
	void go_to(int target) {
		if (target > x) x++;
		else if (target < x) x--;
	}
	// What the guard does.
	void patrol(state_machine@ m) { go_to(now / 4000 % 2 == 0 ? home + 3 : home); }
	void investigate(state_machine@ m) { go_to(heard_at); }
	void chase(state_machine@ m) { go_to(last_seen); }
	void start_search(state_machine@ m) {
		heard_at = NO_PLACE;
		search_until = now + 3000;
	}
	void go_home(state_machine@ m) { go_to(home); }
	// When the guard changes their mind.
	bool is_player_visible(state_machine@ m) { return sees_player; }
	bool lost_player(state_machine@ m) { return !sees_player and x == last_seen; }
	bool heard_something(state_machine@ m) { return heard_at != NO_PLACE; }
	bool is_at_noise(state_machine@ m) { return x == heard_at; }
	bool is_search_over(state_machine@ m) { return now >= search_until; }
	bool is_home(state_machine@ m) { return x == home; }
}

void main() {
	guard g;
	string last;
	for (g.now = 0; g.now <= 26000; g.now += 500) { // Two decisions per second.
		if (g.now == 5000) g.heard_at = 10; // A stone falls.
		g.sees_player = g.now >= 11000 and g.now < 13000; // The player shows themselves for two seconds.
		if (g.sees_player) g.last_seen = 14;
		g.brain.update();
		if (g.brain.current != last) println(g.now + ": " + g.brain.current + " at " + g.x);
		last = g.brain.current;
	}
}
```

Read the output as a story. The guard patrols. At 5 seconds a stone falls, and they go there and look around. In the middle of the search, the player shows themselves, and the guard runs after them. When the player disappears, they search the last known place for three seconds, give up and go home.

Look at the constructor. It is a list of everything that can happen:

* The first transition has an empty string as its origin, so it applies to all states. Whatever the guard is doing, if they see the player, the chase begins. Because it was added first, it is also checked first.
* `heard_something` leads from three states to the same goal. While chasing, the guard doesn't care about noises, as there is no transition for that.
* `start_search` is called once when the state begins. It is the right place for a line such as "Where did they go?"

The chase leads to `last_seen` rather than to the player. This small difference is what makes hiding possible.

The state machine uses real time for its property `elapsed`. For a simulation that runs faster, the guard compares its own variable `now`.

## A Plan: Behavior Trees

State machines become confusing when there are many states, since each can lead to every other one. A behavior tree asks differently: what is the most important thing I can do right now? The include `behavior_tree.nvgt` provides the parts.

```NVGT
#pragma console
#include "behavior_tree.nvgt"

class goblin {
	int x = 10, health = 10, potions = 1;
	int player_x = 0;
	string log;
	behavior_tree@ brain;
	goblin() {
		@brain = behavior_tree(behavior_selector(true) // Reactive: begins with the most important question each time.
			.add(behavior_sequence()
				.condition(behavior_condition_callback(is_wounded))
				.add(behavior_selector()
					.action(behavior_action_callback(drink))
					.action(behavior_action_callback(flee))))
			.add(behavior_sequence()
				.condition(behavior_condition_callback(is_near))
				.action(behavior_action_callback(attack)))
			.action(behavior_action_callback(approach)));
	}
	bool is_wounded(dictionary@ data) { return health <= 3; }
	bool is_near(dictionary@ data) { return abs(x - player_x) <= 1; }
	behavior_status drink(dictionary@ data) {
		if (potions == 0) return BEHAVIOR_FAILURE; // So the selector tries the next possibility.
		potions--;
		health += 6;
		log = "drinks a potion, health " + health;
		return BEHAVIOR_SUCCESS;
	}
	behavior_status flee(dictionary@ data) {
		x++;
		log = "flees to " + x;
		return x - player_x >= 6 ? BEHAVIOR_SUCCESS : BEHAVIOR_RUNNING;
	}
	behavior_status attack(dictionary@ data) {
		log = "attacks";
		return BEHAVIOR_SUCCESS;
	}
	behavior_status approach(dictionary@ data) {
		x--;
		log = "approaches, now at " + x;
		return is_near(data) ? BEHAVIOR_SUCCESS : BEHAVIOR_RUNNING;
	}
}

void main() {
	goblin g;
	g.x = 4;
	for (int turn = 1; turn <= 11; turn++) {
		g.brain.update();
		println(turn + ": the goblin " + g.log);
		if (abs(g.x - g.player_x) <= 1) g.health -= 4; // The player strikes back.
	}
}
```

The tree reads like a list of priorities:

1. If I'm wounded, then drink a potion, or if I have none, flee.
2. If the player is near, attack.
3. Otherwise, approach.

A *sequence* carries out its parts one after the other and stops at the first failure, which makes it an "if... then". A *selector* tries its parts until one succeeds, which makes it an "or else". Both can contain each other, and nothing more is needed for astonishing behavior.

The outermost selector is reactive, which is what `true` stands for. In every update it begins again with the most important question. Without that, a goblin on the way to the player would keep walking even with an arrow in its back.

Which one should you choose? If the player should recognize the states, as with the guard, take a state machine. If the enemy has many abilities and chooses between them, take a tree. They can be mixed: a state "fight" can contain a tree.

## Choosing by Marks

In a turn-based game, an opponent has all the time in the world and several good possibilities. Give each a mark, and choose the best.

```NVGT
#pragma console

class fighter {
	string name;
	int health, maximum, mana = 6;
	fighter(const string&in name, int maximum) {
		this.name = name;
		this.maximum = maximum;
		health = maximum;
	}
}

// Every possible action gets a mark. The best one is chosen.
string choose(fighter@ me, fighter@ enemy, random_pcg@ rng, double carelessness) {
	string[] actions = {"attack", "fireball", "heal"};
	double[] marks(3);
	marks[0] = enemy.health <= 4 ? 100 : 40; // An attack does 4 damage. If that is enough, nothing is better.
	marks[1] = me.mana < 3 ? 0 : (enemy.health <= 9 ? 95 : 55); // A fireball does 9.
	double wounded = 1 - double(me.health) / me.maximum;
	marks[2] = me.mana < 2 ? 0 : 90 * wounded * wounded; // Barely worth it for a scratch, urgent when close to death.
	uint best = 0;
	for (uint i = 0; i < marks.length(); i++) {
		if (marks[i] > 0) marks[i] += rng.nextf() * carelessness;
		if (marks[i] > marks[best]) best = i;
	}
	return actions[best];
}

void main() {
	random_pcg rng(4);
	fighter witch("Witch", 30), hero("Hero", 30);
	int[][] situations = {{30, 30, 6}, {30, 8, 6}, {5, 25, 6}, {5, 3, 6}, {5, 25, 0}}; // Health of the witch, health of the hero, mana.
	for (uint i = 0; i < situations.length(); i++) {
		witch.health = situations[i][0];
		hero.health = situations[i][1];
		witch.mana = situations[i][2];
		int best = 0;
		string clever = choose(witch, hero, rng, 0);
		for (int j = 0; j < 1000; j++) {
			if (choose(witch, hero, rng, 60) == clever) best++;
		}
		println("Witch " + witch.health + ", hero " + hero.health + ", mana " + witch.mana + ": " + clever + ". When careless, in " + round(best / 10.0, 0) + " percent of the cases");
	}
}
```

The marks contain the knowledge about the game: a wounded enemy is worth finishing, healing becomes more urgent the closer death is. New abilities get a mark and compete with the others, without any change to the existing ones.

The second number is the interesting one. `carelessness` adds chance to the marks. With 0, the witch always plays as well as she can. With 60, she still never misses the fireball that wins, but heals herself in time in only about half of the cases. That is a *believable* mistake, as people make them. An enemy that throws a die to decide whether to do something senseless looks broken instead.

## Finding the Way

So far, our creatures have walked straight ahead. In a map with walls, use the `pathfinder`. The Pathfinder Tutorial explains the class itself. Here it is about using it sparingly, because searching a way is by far the most expensive thing that an enemy does.

```NVGT
#pragma console

string[] rows = {
	"############",
	"#.....#....#",
	"#.....#....#",
	"#..........#",
	"############"
};
bool is_wall(int x, int y) { return rows[rows.length() - 1 - y].substr(x, 1) == "#"; }
int difficulty(int x, int y, int z, any@ data) { return z != 0 or is_wall(x, y) ? 10 : 0; }

class hunter {
	int x, y;
	int searches = 0; // Only to show how rarely the pathfinder is needed.
	private vector[]@ path;
	private uint position = 0;
	private int goal_x = -1, goal_y = -1;
	pathfinder@ finder;
	hunter(int x, int y, pathfinder@ finder) {
		this.x = x;
		this.y = y;
		@this.finder = finder;
	}
	// Makes one step towards the target. Returns false if there is no way.
	bool step_towards(int tx, int ty) {
		if (x == tx and y == ty) return true;
		int moved = int(fmax(abs(tx - goal_x), abs(ty - goal_y)));
		int left = @path == null ? 0 : int(path.length() - position);
		// A new search is only necessary at the end of the path, or if the target has moved far compared to the rest of the way.
		if (left == 0 or moved * 3 > left) {
			@path = finder.find(x, y, 0, tx, ty, 0);
			searches++;
			position = 0;
			goal_x = tx;
			goal_y = ty;
			if (path.length() == 0) return false;
		}
		vector next = path[position];
		if (is_wall(int(next.x), int(next.y))) { // The map has changed.
			@path = null;
			return false;
		}
		x = int(next.x);
		y = int(next.y);
		position++;
		return true;
	}
}

void main() {
	pathfinder finder;
	finder.allow_diagonals = false;
	finder.set_callback_function(difficulty);
	hunter wolf(2, 3, finder);
	int player_x = 8, player_y = 3, steps = 0;
	while (wolf.x != player_x or wolf.y != player_y) {
		if (steps % 3 == 0 and player_x < 10) player_x++; // The player walks away slowly.
		if (!wolf.step_towards(player_x, player_y)) break;
		steps++;
	}
	println("Caught at " + wolf.x + ", " + wolf.y + " after " + steps + " steps and " + wolf.searches + " searches");
}
```

The player moved twice during the chase, but only two searches were necessary. The wolf follows the way that it knows, and only searches again if the player has moved by more than a third of the remaining distance. When the wolf is far away, a few steps don't matter. When it is close, it looks more often, but then the ways are short and quickly found.

Some more ways to save time:

* If the line between the enemy and the player is free, there is no need for a search. Simply walk. The function `clear_line()` from above answers that.
* Share one `pathfinder` among all enemies of the same kind. What it has learned about the map then helps everybody. Call `reset()` when the map changes.
* If ten enemies need a new way, let one search in each frame rather than all in the same one.
* If there is no way, don't try again in the next frame, but after a second or two. A search without a result is the longest of all, since everything has to be examined.

The wall check before each step may look superfluous, but a door can close while somebody is on the way.

## Groups

Three wolves that attack at the same time are not three times as interesting as one. They are a noise. A group becomes exciting when its members take turns.

```NVGT
#pragma console

class attack_tokens {
	int maximum;
	private string[] holders;
	attack_tokens(int maximum) { this.maximum = maximum; }
	bool request(const string&in who) {
		if (holders.find(who) >= 0) return true;
		if (int(holders.length()) >= maximum) return false;
		holders.insert_last(who);
		return true;
	}
	void release(const string&in who) {
		int i = holders.find(who);
		if (i >= 0) holders.remove_at(i);
	}
}

class wolf {
	string name;
	int slot; // Which place around the player this wolf takes.
	int64 done_at = 0, rest_until = 0;
	bool attacking = false;
	wolf(const string&in name, int slot) {
		this.name = name;
		this.slot = slot;
	}
	string update(int64 now, attack_tokens@ tokens) {
		if (attacking) {
			if (now < done_at) return "";
			attacking = false;
			rest_until = now + 2500; // So that the others get their turn.
			tokens.release(name);
			return name + " bites";
		}
		if (now < rest_until or !tokens.request(name)) return ""; // Circles and growls meanwhile.
		attacking = true;
		done_at = now + 700;
		return name + " snarls";
	}
	// The place at which the wolf waits, evenly distributed around the player.
	vector waiting_place(const vector&in player, int count) const {
		double angle = 2 * 3.14159265 * slot / count;
		return vector(player.x + 4 * sin(angle), player.y + 4 * cos(angle), player.z);
	}
}

void main() {
	attack_tokens tokens(1); // Only one wolf attacks at a time.
	wolf@[] pack = {wolf("Gray", 0), wolf("Black", 1), wolf("White", 2)};
	for (uint i = 0; i < pack.length(); i++) {
		vector p = pack[i].waiting_place(vector(0, 0, 0), pack.length());
		println(pack[i].name + " waits at " + round(p.x, 1) + ", " + round(p.y, 1));
	}
	for (int64 now = 0; now <= 4000; now += 100) {
		for (uint i = 0; i < pack.length(); i++) {
			string event = pack[i].update(now, tokens);
			if (!event.empty()) println(now + ": " + event);
		}
	}
}
```

The `attack_tokens` are like a talking stick: only who holds it may attack. Here there is one, so the player hears one snarl after the other, and can respond to each. With two, the fight becomes hard. The token count is an excellent setting for the difficulty.

The others aren't idle in the meantime. `waiting_place()` spreads them around the player. That sounds threatening, and it is also practical, since three wolves in the same place can't be told apart. If you know about stereo, remember that the front and the back are difficult to distinguish with headphones. So better give the wolves different voices, too: one low, one hoarse, one high.

In this order the wolves always attack in the same sequence. For variation, change the resting time with a random number.

Some more tricks for groups:

* **Speak to each other.** When a guard discovers the player, they call out, and all within hearing range set their `heard_at` to that place. The noise function from above is all it takes. The player also hears the call, and knows that they should be gone.
* **Keep a distance.** Before a step, check whether another enemy already stands there. Otherwise all of them will end up on the same tile.
* **Take roles.** One attacks from the front, another one goes around. With the pathfinder, that is simple: send the second one to a tile behind the player.

## Difficulty

The easiest way to make a game harder is more health for the enemies. It is also the dullest, because the same fight merely takes longer. Better screws to turn are:

* the time of warning before an attack,
* the pause after it,
* the number of enemies that may attack at once,
* how well the enemy hears and sees,
* how many mistakes it makes.

Put these numbers into one place, such as a class with settings, and don't scatter them through the code.

Some games adapt to the player without a word:

```NVGT
#pragma console

class adaptive_difficulty {
	double level = 1; // 0.7 is easy, 1.3 is hard.
	void fight_won(double health_left) { // From 0 to 1.
		if (health_left > 0.6) change(0.05);
		else if (health_left < 0.2) change(-0.03); // That was close.
	}
	void player_died() { change(-0.1); }
	private void change(double amount) { level = fmax(0.7, fmin(1.3, level + amount)); }
	int damage(int normal) const { return int(round(normal * level, 0)); }
	int windup(int normal) const { return int(round(normal / level, 0)); }
}

void main() {
	adaptive_difficulty d;
	for (int i = 0; i < 4; i++) d.fight_won(0.9);
	println("After four easy victories: damage " + d.damage(20) + ", warning " + d.windup(600));
	for (int i = 0; i < 6; i++) d.player_died();
	println("After six defeats: damage " + d.damage(20) + ", warning " + d.windup(600));
}
```

The limits of 0.7 and 1.3 are important. Without them, the game would become ridiculous for one player and impossible for another. The difficulty falls faster than it rises, because somebody who is frustrated leaves, while somebody who is bored for a moment stays.

Players who notice such a system feel cheated, so keep the changes small, and don't use it if there is a high score table. An honest choice at the beginning, which can be changed later, is never wrong.

## Fairness for Players Who Only Hear

Most of this page can be found in books about any kind of game. The following rules can't, because those authors have a screen.

* **Whatever can hurt the player must make a sound before it does.** Not at the same time. This applies to enemies, traps, pits and closing doors.
* **Silence is never a surprise attack.** An enemy that stands still should breathe, growl or rattle. If silence is supposed to be a danger, give a hint about it beforehand.
* **One sound, one meaning.** If the growl announces an attack once, it must always announce an attack.
* **Warnings are louder than everything else.** Lower the music and the ambience when something threatens. A warning that was lost beneath an explosion was not a warning.
* **Don't attack while the game speaks.** A player who listens to a message can't listen to the enemy at the same time. Let the enemies wait until the important sentence is over, or keep the message short.
* **At most three or four at once.** More moving sounds can't be separated. Others may exist, but they should wait further away and be quieter.
* **Beware of front and back.** Many people can't tell them apart with headphones. Lower the pitch slightly for everything behind the player, or let the player turn quickly.
* **Don't rely on pan for the last step.** Whether an enemy is within reach should be audible, for instance through a different breath or a tone. It is the most frequent question in any fight.
* **Explain a defeat.** "The wolf bit you from behind" helps. "Game over" doesn't.

## Bosses

A boss is a lesson that is being tested. It should ask for what the player has learned on the way, in a new combination.

```NVGT
#pragma console

class boss_move {
	string name, warning;
	int windup, recovery, damage;
	boss_move(const string&in name, const string&in warning, int windup, int recovery, int damage) {
		this.name = name;
		this.warning = warning;
		this.windup = windup;
		this.recovery = recovery;
		this.damage = damage;
	}
}

class boss {
	int health = 100, maximum = 100;
	uint phase = 0;
	int[] limits = {60, 25}; // Percent at which the next phase begins.
	boss_move@[][] patterns;
	private uint position = 0;
	private int64 next_time = 0;
	private bool winding_up = false;
	boss() {
		boss_move sweep("sweep", "a deep breath", 900, 1200, 10);
		boss_move stomp("stomp", "a creaking floor", 700, 1000, 15);
		boss_move roar("roar", "a rising growl", 1200, 2500, 25);
		patterns = {{sweep, sweep, stomp}, {stomp, sweep, roar}, {roar, stomp, stomp, sweep}};
	}
	// Returns true if this hit has started a new phase.
	bool hurt(int damage, int64 now) {
		health -= damage;
		if (health < 0) health = 0;
		if (health == 0 or phase >= limits.length() or health * 100 / maximum > limits[phase]) return false;
		phase++;
		position = 0;
		winding_up = false;
		next_time = now + 3000; // A scream, a line of dialogue, and time to breathe.
		return true;
	}
	string update(int64 now) {
		if (health == 0 or now < next_time) return "";
		boss_move@ m = patterns[phase][position];
		if (!winding_up) {
			winding_up = true;
			next_time = now + m.windup;
			return "You hear " + m.warning;
		}
		winding_up = false;
		next_time = now + m.recovery;
		position = (position + 1) % patterns[phase].length();
		return "The boss does a " + m.name;
	}
}

void main() {
	boss b;
	for (int64 now = 0; now < 22000 and b.health > 0; now += 100) {
		string event = b.update(now);
		if (!event.empty()) println(now + ": " + event);
		if (now > 0 and now % 4000 == 0 and b.hurt(21, now)) println(now + ": phase " + (b.phase + 1) + " begins, health " + b.health);
	}
}
```

The boss has three moves, each with its own warning, and a fixed sequence for each phase. That it is fixed is intentional. The player listens, recognizes the pattern, and feels clever. With pure chance, there would be nothing to learn.

With 60 and 25 percent of the health, new phases begin. The present move is interrupted, and for three seconds nothing happens. Use them for a scream or a sentence. This is the reward for the player, and a warning that something will be different.

In the program, 21 points of damage are done every four seconds, so that you can see all the phases. Note the order in the output: the boss was just taking a deep breath when the second phase began, and the sweep never comes.

Some advice:

* The strongest move gets the longest warning and the longest pause afterwards. The roar has both.
* Nobody should have to hear a long introduction again after each defeat. Make it possible to skip it, and put the save point right before the door.
* If a fight takes longer than two or three minutes, it must change. Otherwise it is work.

## Letting the Computer Play

Is the third level too difficult? You can't tell. You know every sound and have played it a hundred times. Your testers can tell, but they can't try all the numbers. For a first estimate, let the computer play. Because none of the rules on this page wait or make a sound, 18,000 fights take only a moment.

```NVGT
#pragma console

class settings {
	string name;
	int windup, recovery, damage;
	settings(const string&in name, int windup, int recovery, int damage) {
		this.name = name;
		this.windup = windup;
		this.recovery = recovery;
		this.damage = damage;
	}
}

// Plays one fight without sounds and without waiting. Returns true if the player wins.
bool fight(settings@ s, int reaction, random_pcg@ rng, int64&out duration) {
	int player = 100, enemy = 100;
	int64 now = 0;
	while (true) {
		now += s.windup;
		// People don't always react equally fast, and sometimes they aren't paying attention.
		int time = reaction + rng.range(-120, 180);
		if (rng.range(1, 100) <= 5) time += 500;
		bool dodged = time <= s.windup;
		if (!dodged) player -= s.damage;
		if (player <= 0) break;
		if (dodged) enemy -= rng.range(8, 14); // Whoever dodges can strike back.
		now += s.recovery;
		if (enemy <= 0) break;
	}
	duration = now;
	return player > 0;
}

void main() {
	settings@[] levels = {settings("Easy", 900, 1400, 12), settings("Normal", 650, 1100, 18), settings("Hard", 500, 900, 25)};
	int[] reactions = {350, 500, 700};
	string[] players = {"quick", "average", "slow"};
	for (uint l = 0; l < levels.length(); l++) {
		string line = levels[l].name + ":";
		for (uint p = 0; p < reactions.length(); p++) {
			random_pcg rng(1); // Everybody has the same luck.
			int wins = 0;
			int64 total = 0;
			for (int i = 0; i < 2000; i++) {
				int64 duration;
				if (fight(levels[l], reactions[p], rng, duration)) wins++;
				total += duration;
			}
			line += " " + players[p] + " " + round(wins / 20.0, 0) + " percent in " + round(total / 2000000.0, 0) + " s.";
		}
		println(line);
	}
}
```

Each player is described by a reaction time that varies, and by a chance of five percent of not paying attention. The output is:

```
Easy: quick 100 percent in 23 s. average 100 percent in 23 s. slow 100 percent in 23 s.
Normal: quick 100 percent in 18 s. average 99 percent in 20 s. slow 0 percent in 12 s.
Hard: quick 91 percent in 15 s. average 1 percent in 8 s. slow 0 percent in 5 s.
```

That is worth more than a long discussion. "Normal" isn't a bit harder than "Easy" for slow players, but impossible. The reason is the warning time of 650 milliseconds, which is a cliff: whoever is a little slower than that has no chance, however often they try. With 800 instead, the slow player wins 74 percent of the fights, and nothing changes for the others. Halving the damage, by contrast, only raises the result from 0 to 2 percent, because the slow player rarely gets to strike back.

The simulated player is a simplification. Real ones learn, panic and use tricks. So this doesn't replace testers, but it finds the gross errors before they do.

Two more things can be checked in this way. First, let the enemies of a level fight for 100,000 rounds and look for impossible states, such as a health below zero, a guard inside of a wall, or a fight that never ends. Second, print the seed of every simulation that goes wrong. With the same seed, it goes wrong again, and you can look for the cause in peace.

## A Complete Game: The Corridor

Finally, everything together. You are at the western end of a corridor and want to reach the eastern one. A guard walks up and down. You can run, which is loud, or sneak, which is slow. In four niches you can't be seen.

First the rules, along with three simulated players. This program needs no window:

```NVGT
#pragma console

enum guard_mode { GUARD_PATROL, GUARD_INVESTIGATE, GUARD_CHASE }

class stealth_game {
	int length = 40;
	int player = 0, guard = 25, facing = -1;
	int[] niches = {8, 16, 24, 32}; // Places in which the guard doesn't see you.
	guard_mode mode = GUARD_PATROL;
	int goal = 0; // Where the guard is going.
	int64 now = 0;
	private int64 player_ready = 0, guard_ready = 0, wait_until = 0;
	private string[] events;

	bool in_niche { get const { return niches.find(player) >= 0; } }
	bool won { get const { return player >= length; } }
	bool lost { get const { return mode == GUARD_CHASE and abs(guard - player) <= 1; } }

	// direction is -1, 0 or 1. Returns what has happened, so that somebody else can turn it into sound.
	string[]@ update(int milliseconds, int direction, bool sneaking) {
		events.resize(0);
		now += milliseconds;
		if (direction != 0 and now >= player_ready and player + direction >= 0) {
			player += direction;
			player_ready = now + (sneaking ? 600 : 250);
			events.insert_last(in_niche ? "niche" : "step");
			hear(sneaking ? 2 : 9);
		}
		look();
		if (now >= guard_ready) move_guard();
		return events;
	}
	private void hear(int loudness) {
		if (mode == GUARD_CHASE or abs(guard - player) > loudness) return;
		if (mode != GUARD_INVESTIGATE) events.insert_last("suspicious");
		mode = GUARD_INVESTIGATE;
		goal = player; // Where the noise was, not where the player will be.
		wait_until = 0;
	}
	private void look() {
		int distance = (player - guard) * facing; // Negative if the player is behind the guard.
		bool visible = distance >= 0 and distance <= 6 and !in_niche;
		if (visible) {
			if (mode != GUARD_CHASE) {
				events.insert_last("alarm");
				guard_ready = now + 700; // The fright gives the player time to run.
			}
			mode = GUARD_CHASE;
			goal = player;
		}
	}
	private void move_guard() {
		guard_ready = now + (mode == GUARD_CHASE ? 280 : 500); // Even the chasing guard is a bit slower than you.
		if (guard == goal) {
			if (wait_until == 0) wait_until = now + (mode == GUARD_PATROL ? 1000 : 2500);
			if (now < wait_until) return;
			wait_until = 0;
			if (mode != GUARD_PATROL) events.insert_last("calm");
			mode = GUARD_PATROL;
			goal = guard > length / 2 ? 5 : length - 5; // To the other end.
			return;
		}
		facing = goal > guard ? 1 : -1;
		guard += facing;
		events.insert_last("guard step");
	}
}

void main() {
	string[] styles = {"runs all the time", "sneaks all the time", "waits in niches"};
	for (uint style = 0; style < styles.length(); style++) {
		stealth_game g;
		string log;
		while (!g.won and !g.lost and g.now < 180000) {
			int direction = 1;
			bool sneaking = style == 1;
			if (style == 2) {
				int distance = abs(g.guard - g.player);
				bool going_away = (g.guard - g.player) * g.facing > 0;
				bool way_is_free = going_away and (g.facing < 0 ? distance > 2 : distance > 10 and g.guard < 32);
				if (g.in_niche and !way_is_free) direction = 0;
				sneaking = distance <= 10;
			}
			string[]@ events = g.update(10, direction, sneaking);
			for (uint i = 0; i < events.length(); i++) {
				if (events[i] == "alarm" or events[i] == "suspicious" or events[i] == "calm") log += " " + events[i];
			}
		}
		println("Somebody who " + styles[style] + (g.won ? " wins" : g.lost ? " is caught" : " gets nowhere") + " after " + g.now / 1000 + " seconds, at " + g.player + ":" + log);
	}
}
```

The output:

```
Somebody who runs all the time is caught after 3 seconds, at 16: suspicious alarm
Somebody who sneaks all the time is caught after 6 seconds, at 11: alarm
Somebody who waits in niches wins after 44 seconds, at 40:
```

This tells you that the game does what it should. Those who only run are caught, those who only sneak as well, and those who listen, wait in the niches and go once the guard has passed reach the goal. If the first one had won, the guard would be useless. If the third one had lost, the game would be unfair.

The third player contains the solution of the game, by the way. If it is difficult to write such a player, your human players will have the same difficulty.

Now the same class with keys and sounds:

```NVGT
#include "speech.nvgt"

enum guard_mode { GUARD_PATROL, GUARD_INVESTIGATE, GUARD_CHASE }

class stealth_game {
	int length = 40;
	int player = 0, guard = 25, facing = -1;
	int[] niches = {8, 16, 24, 32}; // Places in which the guard doesn't see you.
	guard_mode mode = GUARD_PATROL;
	int goal = 0; // Where the guard is going.
	int64 now = 0;
	private int64 player_ready = 0, guard_ready = 0, wait_until = 0;
	private string[] events;

	bool in_niche { get const { return niches.find(player) >= 0; } }
	bool won { get const { return player >= length; } }
	bool lost { get const { return mode == GUARD_CHASE and abs(guard - player) <= 1; } }

	// direction is -1, 0 or 1. Returns what has happened, so that somebody else can turn it into sound.
	string[]@ update(int milliseconds, int direction, bool sneaking) {
		events.resize(0);
		now += milliseconds;
		if (direction != 0 and now >= player_ready and player + direction >= 0) {
			player += direction;
			player_ready = now + (sneaking ? 600 : 250);
			events.insert_last(in_niche ? "niche" : "step");
			hear(sneaking ? 2 : 9);
		}
		look();
		if (now >= guard_ready) move_guard();
		return events;
	}
	private void hear(int loudness) {
		if (mode == GUARD_CHASE or abs(guard - player) > loudness) return;
		if (mode != GUARD_INVESTIGATE) events.insert_last("suspicious");
		mode = GUARD_INVESTIGATE;
		goal = player; // Where the noise was, not where the player will be.
		wait_until = 0;
	}
	private void look() {
		int distance = (player - guard) * facing; // Negative if the player is behind the guard.
		bool visible = distance >= 0 and distance <= 6 and !in_niche;
		if (visible) {
			if (mode != GUARD_CHASE) {
				events.insert_last("alarm");
				guard_ready = now + 700; // The fright gives the player time to run.
			}
			mode = GUARD_CHASE;
			goal = player;
		}
	}
	private void move_guard() {
		guard_ready = now + (mode == GUARD_CHASE ? 280 : 500); // Even the chasing guard is a bit slower than you.
		if (guard == goal) {
			if (wait_until == 0) wait_until = now + (mode == GUARD_PATROL ? 1000 : 2500);
			if (now < wait_until) return;
			wait_until = 0;
			if (mode != GUARD_PATROL) events.insert_last("calm");
			mode = GUARD_PATROL;
			goal = guard > length / 2 ? 5 : length - 5; // To the other end.
			return;
		}
		facing = goal > guard ? 1 : -1;
		guard += facing;
		events.insert_last("guard step");
	}
}

sound@[] playing; // Keeps the sounds alive while they play.
// The pan is from -100 on the left to 100 on the right.
void play_tone(double frequency, int length, double volume = -15, double pan = 0, int waveform = 4) {
	for (int i = int(playing.length()) - 1; i >= 0; i--) {
		if (!playing[i].playing) playing.remove_at(i);
	}
	tone_synth synth;
	synth.waveform_type = waveform;
	synth.volume = volume;
	synth.pan = pan;
	synth.set_edge_fades(3, length / 2);
	synth.freq_ms(frequency, length);
	sound@ s = synth.write_wave_sound();
	if (@s == null) return;
	s.play();
	playing.insert_last(s);
}

void main() {
	stealth_game game;
	show_window("The Corridor");
	speak("Reach the eastern end. Left and right walk, shift sneaks. You are safe in the niches, where your steps sound higher. Press escape to leave.");
	timer clock;
	while (!game.won and !game.lost) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		int direction = 0;
		if (key_down(KEY_RIGHT)) direction = 1;
		else if (key_down(KEY_LEFT)) direction = -1;
		bool sneaking = key_down(KEY_LSHIFT) or key_down(KEY_RSHIFT);
		string[]@ events = game.update(int(clock.elapsed), direction, sneaking);
		clock.restart();
		double distance = game.guard - game.player;
		double pan = fmax(-100, fmin(100, distance * 10));
		double volume = -8 - abs(distance) * 1.2;
		for (uint i = 0; i < events.length(); i++) {
			if (events[i] == "step") play_tone(300, 40, sneaking ? -30 : -18);
			else if (events[i] == "niche") play_tone(600, 60, sneaking ? -26 : -18);
			else if (events[i] == "guard step") play_tone(game.mode == GUARD_CHASE ? 160 : 110, 80, volume, pan);
			else if (events[i] == "suspicious") play_tone(440, 250, volume, pan, 3);
			else if (events[i] == "alarm") play_tone(880, 500, -8, pan, 2);
			else if (events[i] == "calm") play_tone(220, 400, volume, pan, 3);
		}
	}
	speak(game.won ? "You made it!" : "Caught!");
	wait(2000);
}
```

The class `stealth_game` was not changed by a single character. The main loop only translates: keys into a direction, and events into sounds. The steps of the guard come from their direction and get louder as they approach. When the guard becomes suspicious, a tone is heard, at the alarm a different one, and when they calm down, a third.

`update()` receives the time that has really passed since the last call. This way, the game runs equally fast on every computer.

There is plenty to improve. Give the guard a voice instead of tones. Let the player throw a stone. Add a second guard, who hears the call of the first. And build a level with several corridors, using what you find in Building Game Worlds.

## When the Enemy Seems Stupid

A few symptoms and their usual causes:

* **It trembles back and forth.** Two rules contradict each other at a limit, for example "flee below 5 steps" and "approach above 5 steps". Use two different limits, such as 4 and 7.
* **It runs against a wall.** It walks straight to the goal although it needs the pathfinder, or the path is outdated.
* **All of them move in step.** They were created at the same moment with the same times. Give each a slightly different speed and a random first pause.
* **It cheats.** Somewhere the real position of the player is used instead of the last known one.
* **It does nothing.** Print the state and the reason at each change. For enemies in a running game, a hidden key that speaks the state of the nearest one is worth its weight in gold.
* **It is too good.** Computers don't make mistakes and react within a millisecond. Give it a reaction time as well, 200 to 500 milliseconds between noticing and acting.

## Exercises

1. Give the zombie from the beginning the windup of the monster, and let the player step back in the simulation.
2. Let the player throw a stone in the corridor: the guard should investigate the place where it lands, up to 10 steps away.
3. Extend the goblin's tree so that it calls for help once before it flees.
4. Write a fourth wolf that never attacks, but howls to give the others a shorter resting time as long as it lives.
5. Find a warning time for "Normal" with which the slow player wins between 40 and 60 percent of the fights.
6. Add a simulated player to the corridor that acts at random. Play 1000 games with different seeds, and print how many are won.

The weapons, waves and quests that go with your enemies are in the Game Mechanics Cookbook.

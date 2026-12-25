# Pathfinder Tutorial

This tutorial shows how to make characters find their own way through your game world, using the `pathfinder` class. You should already be comfortable with functions, arrays and loops.

## Introduction

Part of the challenge of many games is navigation. The player hears something in the distance, turns towards it, walks into a wall, backs up and tries another corridor. Sooner or later you will want other characters to show the same kind of intelligence. A guard should chase the player around corners instead of running against the wall between them. A villager should walk from their house to the market without wading through the lake.

Moving in a straight line towards the target doesn't do that. The character has to know in advance which way leads around the obstacles, and which of several ways is the best one. The `pathfinder` object works this out. You give it a starting point and a destination, and it returns the list of steps to take.

It uses an algorithm called A\* (pronounced "A star"). You don't need to know how it works to use it.

## Understanding Coordinates

The pathfinder sees the world as a grid of tiles. Each tile has three whole numbers as its coordinates: x, y and z. What they mean is up to you. In this tutorial x increases towards the east, y increases towards the north and z increases upwards. In a sidescroller, y might be the height instead.

Neighboring tiles are one unit apart, and a path always moves from one tile to a neighbor. If the positions in your game have fractions, round them before you pass them to the pathfinder.

Most examples in this tutorial are flat, meaning that they only use tiles with a z of 0. That still has to be said explicitly, as you'll see in a moment.

## The Callback Function

The pathfinder knows nothing about your map. It doesn't know where the walls are, how big the world is or that lava is hot. Whenever it needs to know about a tile, it asks you, by calling a function that you have written for this purpose. A function that you write for somebody else to call is known as a callback.

Think of asking a friend to pack your suitcase. You hand over your phone number, because your friend will have questions: which shoes, how many shirts? You don't call that number yourself. It is there so that you can be reached when something needs to be decided. Passing a callback to an object is just like leaving your number.

The pathfinder only ever has one question: how difficult is it to step on this tile? The callback receives the coordinates of the tile and returns a number:

* 0 means that the tile is easy to cross, like a plain floor.
* 1 to 9 mean that the tile can be crossed, but that it is increasingly unpleasant. You could use 2 for shallow water, 6 for deep water and 9 for fire.
* 10 or more means that the tile can't be entered at all, like a wall.

The simplest type of callback looks like this:

```NVGT
int my_callback(int x, int y, int z, any@ data) {
	if (z != 0) return 10; // This world is flat.
	if (x < 0 or x > 19 or y < 0 or y > 14) return 10; // Outside of the map.
	return 0;
}
```

The last parameter is for passing extra information and is covered later. It must be there even if you don't use it.

There are two rules that every callback needs to follow.

**Close off your world.** Notice how the function above returns 10 for everything outside of the map. If you forget this, the pathfinder happily walks around your walls on the outside. Worse, if the destination can't be reached, it keeps looking further and further away, and your game freezes while it searches an area of more than a million tiles in each direction.

**Don't forget z.** Even if your game is flat, the pathfinder tries tiles above and below. If the callback ignores z, the path is allowed to climb over a wall and down on the other side. Your game then ignores the z of each step, and it looks as if the character has walked right through the wall. That is what the first line of the function prevents.

Also, keep the function short. It is called for hundreds or thousands of tiles during a single search, so it is not the place for loading files or playing sounds.

## Finding a Path

To find a path, create a pathfinder, tell it about your callback and call its `find()` method with the coordinates of the start and the destination. Here is a complete program. Its map is made of strings so that you can easily change it: a `#` is a wall and a dot is a floor. Each string is one row from west to east, and the first string is the row with a y of 0, which is the southern end of the map.

```NVGT
string[] map = {
	"..........",
	".########.",
	"..........",
	"########.#",
	".........."
};

int my_callback(int x, int y, int z, any@ data) {
	if (z != 0) return 10;
	if (y < 0 or y >= int(map.length())) return 10;
	if (x < 0 or x >= int(map[y].length())) return 10;
	if (map[y].substr(x, 1) == "#") return 10;
	return 0;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(my_callback);
	vector[]@ path = pf.find(4, 0, 0, 0, 4, 0); // From x 4, y 0, z 0 to x 0, y 4, z 0.
	if (path.length() == 0) {
		alert("Result", "There is no way to get there.");
		return;
	}
	string steps = "";
	for (uint i = 0; i < path.length(); i++) {
		steps += int(path[i].x) + ", " + int(path[i].y) + "\n";
	}
	alert("The path has " + path.length() + " steps", steps);
}
```

The path goes east around the first wall, through the gap in the second one and then west to the destination, in 18 steps.

The result of `find()` is an array of vectors. Each vector is the position after one step, so the array begins with the first tile next to the start, and its last element is the destination. The starting point itself is not included.

If there is no path, the array is empty. Always check for that. The array is also empty if the start and the destination are the same tile, because there is nothing to walk. Note that with the type of callback used here, the start must be a tile that can be crossed too. If a character stands on a tile for which your callback returns 10, no path is found.

## From Positions to Directions

Often you want to know the direction of a step rather than its coordinates, for example to tell the player which way to go. Compare each position with the one before it:

```NVGT
string describe_step(const vector&in from, const vector&in to) {
	string result = "";
	if (to.y > from.y) result = "north";
	else if (to.y < from.y) result = "south";
	if (to.x > from.x) result += "east";
	else if (to.x < from.x) result += "west";
	return result;
}

void main() {
	// Normally this array would come from the pathfinder.
	vector start(4, 0, 0);
	vector[] path = {vector(5, 0, 0), vector(5, 1, 0), vector(6, 2, 0)};
	string directions = "";
	vector previous = start;
	for (uint i = 0; i < path.length(); i++) {
		if (i > 0) directions += ", ";
		directions += describe_step(previous, path[i]);
		previous = path[i];
	}
	alert("Directions", directions); // east, north, northeast
}
```

## Difficult Terrain

So far a tile is either free or blocked. The numbers in between are what make characters look smart. The pathfinder adds up the cost of every step and returns the path with the lowest total. A step onto a tile costs its difficulty plus 1. The extra 1 is there because even a step on a clean floor takes effort, and without it a detour across the entire map would be free.

This means that you can think of a difficulty as the number of additional steps a character is willing to walk in order to avoid the tile. Take a puddle with a difficulty of 2. Crossing it costs 3, so the character walks around it if that takes two extra steps at the most, but not if it takes ten.

In the following program, `w` is shallow water with a difficulty of 2 and `f` is fire with a difficulty of 9. The direct way leads through either one, but there is a way around both.

```NVGT
string[] map = {
	"...f...",
	"...w...",
	"...#...",
	"...#...",
	"......."
};

int terrain_callback(int x, int y, int z, any@ data) {
	if (z != 0 or y < 0 or y >= int(map.length()) or x < 0 or x >= int(map[y].length())) return 10;
	string tile = map[y].substr(x, 1);
	if (tile == "#") return 10;
	if (tile == "f") return 9;
	if (tile == "w") return 2;
	return 0;
}

void show_path(pathfinder@ pf, int start_x, int start_y, int end_x, int end_y) {
	vector[]@ path = pf.find(start_x, start_y, 0, end_x, end_y, 0);
	bool wet = false, burned = false;
	for (uint i = 0; i < path.length(); i++) {
		string tile = map[int(path[i].y)].substr(int(path[i].x), 1);
		if (tile == "w") wet = true;
		if (tile == "f") burned = true;
	}
	string result = path.length() + " steps with a cost of " + pf.total_cost;
	if (wet) result += ", through the water";
	if (burned) result += ", through the fire";
	alert("Path", result);
}

void main() {
	pathfinder pf;
	pf.set_callback_function(terrain_callback);
	show_path(pf, 0, 0, 6, 0); // 8 steps with a cost of 10, through the water
	show_path(pf, 0, 3, 6, 3); // 8 steps with a cost of 8
}
```

In the first case, walking straight ahead would be only 6 steps, but the fire makes that cost 15. The two extra steps through the water are worth it. In the second case, the way around the northern end of the wall takes 8 steps and is dry, so nobody gets wet.

The `total_cost` property holds the cost of the last path that was found. You can use it to compare several destinations. A monster could look for a path to each player and choose the one that costs the least.

## Diagonal Movement

By default a path only goes north, south, east and west, and up and down. If the characters in your game can also walk diagonally, set the `allow_diagonals` property to true before you call `find()`:

```NVGT
int open_field(int x, int y, int z, any@ data) {
	if (z != 0 or x < 0 or x > 9 or y < 0 or y > 9) return 10;
	return 0;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(open_field);
	vector[]@ path = pf.find(0, 0, 0, 9, 9, 0);
	alert("Without diagonals", path.length() + " steps"); // 18 steps
	pf.allow_diagonals = true;
	pf.reset(); // Forget what was remembered from the first search.
	@path = pf.find(0, 0, 0, 9, 9, 0);
	alert("With diagonals", path.length() + " steps"); // 9 steps
}
```

A diagonal step is longer than a straight one, so its cost is multiplied by about 1.414, the square root of 2.

The pathfinder doesn't check the corners. If there is a wall to the north and another one to the east, a path can still slip through between them to the northeast. If that isn't possible in your game, leave diagonals off, or forbid such steps with an advanced callback, as shown further down.

## Caching and Changing Maps

You may have noticed the call to `reset()` in the last example. By default, the pathfinder remembers the answers of your callback as well as the paths it has found. If you search again, it doesn't need to ask about the same tiles, which saves a lot of time.

The flip side is that it doesn't notice when something changes. If a door opens or a bridge collapses, call `reset()` so that the pathfinder forgets everything and asks again.

```NVGT
bool door_open = false;

// A corridor from x 0 to x 9 with a door at x 5.
int corridor(int x, int y, int z, any@ data) {
	if (z != 0 or y != 0 or x < 0 or x > 9) return 10;
	if (x == 5 and !door_open) return 10;
	return 0;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(corridor);
	alert("Door closed", pf.find(0, 0, 0, 9, 0, 0).length() + " steps"); // 0 steps
	door_open = true;
	alert("Door open", pf.find(0, 0, 0, 9, 0, 0).length() + " steps"); // Still 0 steps!
	pf.reset();
	alert("After the reset", pf.find(0, 0, 0, 9, 0, 0).length() + " steps"); // 9 steps
}
```

If your map changes all the time, you can set the `automatic_reset` property to true. The pathfinder then resets itself before each search.

The constructor has two arguments that are related to this, as in `pathfinder pf(4096, true);`. The first one is the number of tiles that memory is reserved for at a time. It is not a limit on the size of the map, so the default of 1024 is fine unless you search very large areas. The second one decides whether anything is remembered at all. You need to set it to false for the advanced callback described below.

## Passing Data to the Callback

Not every character moves in the same way. A duck doesn't mind the lake, and a ghost doesn't mind walls. You don't need a separate callback for each of them. The last argument of `find()` is passed on to your callback, so you can use it to tell the function who is asking.

The argument is of type `any`, an object that can hold a value of any type. You store something in it before the search and retrieve it within the callback:

```NVGT
class creature {
	string name;
	bool can_swim;
	creature(const string&in name, bool can_swim) {
		this.name = name;
		this.can_swim = can_swim;
	}
}

// A lake covers x 3 to x 6, except for a strip of land at y 9.
int lake_callback(int x, int y, int z, any@ data) {
	if (z != 0 or x < 0 or x > 9 or y < 0 or y > 9) return 10;
	bool water = x >= 3 and x <= 6 and y != 9;
	if (!water) return 0;
	creature@ who;
	if (@data != null) data.retrieve(@who);
	if (@who != null and who.can_swim) return 1;
	return 10;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(lake_callback);
	creature duck("duck", true);
	creature cat("cat", false);
	any duck_data(@duck);
	any cat_data(@cat);
	vector[]@ path = pf.find(0, 0, 0, 9, 0, 0, duck_data);
	alert(duck.name, path.length() + " steps"); // 9 steps
	pf.reset(); // The answers for the duck are wrong for the cat.
	@path = pf.find(0, 0, 0, 9, 0, 0, cat_data);
	alert(cat.name, path.length() + " steps"); // 27 steps
}
```

Pay attention to the reset. The pathfinder doesn't know that your answers depend on the data, so it would reuse those it got for the duck. Instead of resetting between searches, you can also create one pathfinder object for each kind of creature. That way every kind has its own memory, and nothing is asked twice.

## Advanced Callback with Parent State

Sometimes the difficulty depends on where you come from. A brick falls down easily but doesn't go up on its own, and a one-way door only opens from one side. There is a second type of callback for this. It additionally receives the coordinates of the parent, which is the tile that the step would start from.

With this type of callback, the pathfinder must be created with caching turned off. An exception is thrown otherwise.

```NVGT
// A corridor with a one-way door at x 5, which can only be passed from west to east.
int one_way(int x, int y, int z, int parent_x, int parent_y, int parent_z, any@ data) {
	if (z != 0 or y != 0 or x < 0 or x > 9) return 10;
	if (x == 5 and parent_x > x) return 10;
	return 0;
}

void main() {
	pathfinder pf(1024, false);
	pf.set_callback_function(one_way);
	alert("West to east", pf.find(0, 0, 0, 9, 0, 0).length() + " steps"); // 9 steps
	alert("East to west", pf.find(9, 0, 0, 0, 0, 0).length() + " steps"); // 0 steps
}
```

The callback is asked about every single step, because a tile can have a different answer for each direction. In an open area, this means several times as many calls as with the simple callback. Use this type only if you need the parent.

### No Cutting of Corners

With the parent you can also recognize diagonal steps, because both x and y differ from it. This callback allows them only if the two tiles beside the step are free:

```NVGT
string[] map = {
	"...",
	".#.",
	"..#"
};

bool is_wall(int x, int y) {
	if (y < 0 or y >= int(map.length()) or x < 0 or x >= int(map[y].length())) return true;
	return map[y].substr(x, 1) == "#";
}

int careful_callback(int x, int y, int z, int parent_x, int parent_y, int parent_z, any@ data) {
	if (z != 0 or is_wall(x, y)) return 10;
	if (x != parent_x and y != parent_y and (is_wall(x, parent_y) or is_wall(parent_x, y))) return 10;
	return 0;
}

void main() {
	pathfinder pf(1024, false);
	pf.allow_diagonals = true;
	pf.set_callback_function(careful_callback);
	alert("Around the walls", pf.find(1, 2, 0, 2, 1, 0).length() + " steps"); // 6 steps instead of 1
}
```

### Side Scrollers

In a side scroller, y is the height, and gravity decides which steps are possible. A character can fall down, but only climbs up where there is a ladder, and can't walk sideways while in the air. All of this depends on the direction, so it is another case for the parent:

```NVGT
// Written from the top down, so the last string has a y of 0. H is a ladder.
string[] level = {
	"..........",
	".....H....",
	"#####H###.",
	".....H#...",
	"##########"
};

string tile_at(int x, int y) {
	int row = int(level.length()) - 1 - y;
	if (row < 0 or row >= int(level.length()) or x < 0 or x >= int(level[row].length())) return "#";
	return level[row].substr(x, 1);
}

int walker_callback(int x, int y, int z, int parent_x, int parent_y, int parent_z, any@ data) {
	if (z != 0 or tile_at(x, y) == "#") return 10;
	if (y > parent_y) { // Up, which is only possible on a ladder.
		bool climbing = tile_at(x, y) == "H" or tile_at(parent_x, parent_y) == "H";
		return climbing ? 1 : 10;
	}
	if (y == parent_y) { // To the side, which needs something to stand on.
		bool standing = tile_at(parent_x, parent_y - 1) != "." or tile_at(parent_x, parent_y) == "H";
		if (!standing) return 10;
	}
	return 0; // Down, by the ladder or by falling.
}

void main() {
	pathfinder pf(1024, false);
	pf.set_callback_function(walker_callback);
	alert("There", pf.find(0, 1, 0, 9, 1, 0).length() + " steps"); // 13 steps: up the ladder, along the floor and down through the gap
	alert("And back", pf.find(9, 1, 0, 0, 1, 0).length() + " steps"); // 0 steps, nobody can jump up through the gap
}
```

If your characters can jump, add that as a rule too, for example by allowing a step up when the tile below the parent is solid. Remember that the pathfinder only thinks in single steps. It has no memory of how many tiles the character has already risen, so a jump of three tiles can't be limited in this way.

## Desperation Factor

An enemy who is losing the fight might decide that a run through the fire isn't that bad after all. The `desperation_factor` property is made for such cases. It is a number from 0 to 10 that is subtracted from the difficulty of every tile that can be crossed. With a factor of 5, a tile with a difficulty of 7 counts as 2, and anything up to 5 is as good as a plain floor. Tiles that return 10 or more stay blocked, no matter how desperate the character is.

```NVGT
// A wall of fire at x 5, with a gap far away at y 9.
int fire_callback(int x, int y, int z, any@ data) {
	if (z != 0 or x < 0 or x > 9 or y < 0 or y > 9) return 10;
	if (x == 5 and y != 9) return 9;
	return 0;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(fire_callback);
	vector[]@ path = pf.find(0, 5, 0, 9, 5, 0);
	alert("Calm", path.length() + " steps"); // 17 steps, all the way around
	pf.desperation_factor = 5;
	@path = pf.find(0, 5, 0, 9, 5, 0);
	alert("Desperate", path.length() + " steps"); // 9 steps, straight through the fire
}
```

You don't have to call `reset()` after changing this property.

## Limiting the Search

If the destination can't be reached, the pathfinder has to look at every tile that is connected to the start before it can give up. In a small maze that is no problem. In a large open world it can cause a noticeable delay. There are several ways to avoid that.

The first is to not search at all when it is pointless. A guard who can't hear the player from 100 tiles away has no reason to look for a path.

The second is to have the callback return 10 for tiles that are too far away from the character. Because this depends on the position of the character, call `reset()` whenever you search from a new position:

```NVGT
int origin_x = 50, origin_y = 50;
const int RANGE = 10;

int limited_callback(int x, int y, int z, any@ data) {
	if (z != 0) return 10;
	if (abs(x - origin_x) > RANGE or abs(y - origin_y) > RANGE) return 10;
	return 0;
}

void main() {
	pathfinder pf;
	pf.set_callback_function(limited_callback);
	alert("Near", pf.find(origin_x, origin_y, 0, 58, 45, 0).length() + " steps"); // 13 steps
	alert("Far", pf.find(origin_x, origin_y, 0, 90, 50, 0).length() + " steps"); // 0 steps
}
```

The third is the `search_range` property. If it is greater than 0 and the destination is further away than that, `find()` returns an empty path at once. The distance is measured on each axis separately. The search never leaves this range either, so choose a value that leaves enough room for the detours you want to allow.

Finally, the callback can stop the search by calling the `cancel()` method of the pathfinder. The path is then empty. This lets you set an upper limit for the amount of work, no matter what the map looks like:

```NVGT
pathfinder pf;
int tiles_checked = 0;

int endless_field(int x, int y, int z, any@ data) {
	tiles_checked++;
	if (tiles_checked > 5000) pf.cancel();
	if (z != 0) return 10;
	return 0; // This world has no borders.
}

void main() {
	pf.set_callback_function(endless_field);
	vector[]@ path = pf.find(0, 0, 0, 800, 800, 0);
	alert("Result", path.length() + " steps after checking " + tiles_checked + " tiles");
}
```

## 3D Pathfinding

Nothing special is needed for worlds with more than one floor. Just let the callback return less than 10 for tiles with a z other than 0. The important part is to decide where characters can change floors, as the pathfinder would otherwise move straight up through the ceiling.

```NVGT
// Two floors of 10 by 10 tiles, connected by a staircase at x 9, y 9.
int building(int x, int y, int z, any@ data) {
	if (x < 0 or x > 9 or y < 0 or y > 9) return 10;
	bool stairs = x == 9 and y == 9;
	if (z == 0 or z == 2) return 0; // The ground floor and the upper floor.
	if (z == 1 and stairs) return 1; // Halfway up the stairs.
	return 10; // The ceiling between the floors.
}

void main() {
	pathfinder pf;
	pf.set_callback_function(building);
	vector[]@ path = pf.find(0, 0, 0, 0, 0, 2);
	alert("From the ground floor to the floor above", path.length() + " steps"); // 38 steps
}
```

## Practical Example: Enemy Chase AI

It is time to put this to use in a small game. You move with the arrow keys and an enemy comes after you, walking around the walls. Press space to hear where the enemy is, and try to reach the exit in the northwest before you are caught.

```NVGT
string[] map = {
	"....................",
	".######.#####.#####.",
	".#....#.....#.#...#.",
	".#.##.#####.#.#.#.#.",
	"...##.......#...#...",
	".#.##.#####.#####.#.",
	".#....#.....#.....#.",
	".####.#.#####.###.#.",
	"......#...........#.",
	"...................."
};

int player_x = 19, player_y = 0;
int enemy_x = 9, enemy_y = 0;
const int EXIT_X = 0, EXIT_Y = 9;

pathfinder enemy_pathfinder;
vector[]@ enemy_path;
uint path_position = 0;
timer enemy_timer;

bool is_wall(int x, int y) {
	if (y < 0 or y >= int(map.length()) or x < 0 or x >= int(map[y].length())) return true;
	return map[y].substr(x, 1) == "#";
}

int terrain_callback(int x, int y, int z, any@ data) {
	if (z != 0 or is_wall(x, y)) return 10;
	return 0;
}

// Look for a new path. This is needed whenever the player has moved, because the old path leads to where the player was before.
void update_enemy_path() {
	@enemy_path = enemy_pathfinder.find(enemy_x, enemy_y, 0, player_x, player_y, 0);
	path_position = 0;
}

void move_enemy() {
	if (@enemy_path == null or path_position >= enemy_path.length()) return; // Nowhere to go.
	enemy_x = int(enemy_path[path_position].x);
	enemy_y = int(enemy_path[path_position].y);
	path_position++;
}

void move_player(int x, int y) {
	if (is_wall(x, y)) {
		screen_reader_speak("wall", true);
		return;
	}
	player_x = x;
	player_y = y;
	screen_reader_speak(x + ", " + y, true);
	update_enemy_path();
}

void report_enemy() {
	string where = "";
	if (enemy_y > player_y) where = (enemy_y - player_y) + " north ";
	else if (enemy_y < player_y) where = (player_y - enemy_y) + " south ";
	if (enemy_x > player_x) where += (enemy_x - player_x) + " east";
	else if (enemy_x < player_x) where += (player_x - enemy_x) + " west";
	screen_reader_speak("Enemy " + where, true);
}

void main() {
	enemy_pathfinder.set_callback_function(terrain_callback);
	show_window("Chase");
	alert("Chase", "Move with the arrow keys and press space to locate the enemy. The exit is at " + EXIT_X + ", " + EXIT_Y + ".");
	update_enemy_path();
	enemy_timer.restart();
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_LEFT)) move_player(player_x - 1, player_y);
		if (key_pressed(KEY_RIGHT)) move_player(player_x + 1, player_y);
		if (key_pressed(KEY_UP)) move_player(player_x, player_y + 1);
		if (key_pressed(KEY_DOWN)) move_player(player_x, player_y - 1);
		if (key_pressed(KEY_SPACE)) report_enemy();
		if (player_x == EXIT_X and player_y == EXIT_Y) {
			alert("Chase", "You escaped!");
			break;
		}
		if (enemy_timer.tick(400)) move_enemy();
		if (enemy_x == player_x and enemy_y == player_y) {
			alert("Chase", "The enemy caught you!");
			break;
		}
	}
}
```

Three details are worth a closer look.

The path is only calculated when the player moves, not in every iteration of the loop. In between, the enemy simply follows the path it already has. A search is fast, but there is no point in repeating it hundreds of times per second when nothing has changed.

The enemy moves on a timer. The pathfinder only tells you where to go. How quickly that happens is a matter of your game.

The function `is_wall` is used for both the player and the enemy. If you keep the rules of your world in one place, you can't end up with an enemy who passes through walls that stop the player.

With many enemies, the searches can add up. Don't let all of them search at the same moment. Give each enemy a timer, and let it look for a new path every half a second or so if the player has moved. The enemies become slightly less attentive, which most players consider a feature.

## Legacy BGT Compatibility

If you are porting a game from BGT, you can keep your callback. NVGT also accepts the type that BGT used, which is always flat and receives a string of user data:

```NVGT
int bgt_style_callback(int x, int y, int parent_x, int parent_y, string user_data) {
	if (x < 0 or x > 9 or y < 0 or y > 4) return 10;
	return 0;
}

void main() {
	pathfinder holmes(1024, false); // Caching must be turned off for this type of callback.
	holmes.set_callback_function(bgt_style_callback);
	vector[] path = holmes.find(0, 0, 9, 4, "");
	alert("Result", path.length() + " steps"); // 13 steps
}
```

These are the differences to look out for:

* The pathfinder must be created with caching turned off, as shown above.
* The methods `create_map()` and `destroy_map()` don't exist, and neither does the `active` property. Remove them from your code. Because the pathfinder isn't told the size of the map, the callback must return 10 for coordinates outside of it. In BGT it never received such coordinates. If your callback uses them as an index into an array without checking, an exception occurs, and the tile is treated as blocked.
* The version of `find()` without z coordinates only works together with this type of callback. With another type it returns null.
* If the direction matters to your callback, read the section on the advanced callback.

The values from 0 to 10 have the same meaning as they had in BGT. For new projects, use the callback with three coordinates.

## Exercises

1. Extend the program from the section on finding a path so that it speaks directions rather than coordinates.
2. Add deep water with a difficulty of 6 to the terrain example. Draw a map in which the shortest way leads through deep water, and find out how long a detour has to be before the pathfinder prefers the water.
3. Write a ghost for the chase game. It can pass through walls, but only slowly, so it prefers the corridors.
4. Add a door to the chase game that opens when the player presses enter next to it. What do you need to call so that the enemy notices?
5. Let the enemy become more desperate the closer the player gets to the exit. Which kinds of terrain do you need for that to make a difference?

## Summary

* The callback tells the pathfinder about your world: 0 to 9 for tiles that can be crossed, 10 for those that can't.
* Return 10 for everything outside of the map, and for every z but 0 if your world is flat.
* An empty path means that there is no way, or that you are already there.
* Each step costs the difficulty of the tile plus 1, and the path with the lowest total wins.
* Call `reset()` when the map or the data for the callback has changed.
* Search when something has changed, not in every iteration of your game loop.

All methods and properties are described in the reference for the `pathfinder` class. If you store your world in a `coordinate_map`, which is covered in the same part of the reference, the callback can look up the tile there.

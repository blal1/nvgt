# Text Adventure and Interactive Fiction Project: Half Past Five

In a text adventure, the player types what they want to do, and the program answers with text. Hardly any other kind of game is as accessible, since all it consists of is language. This tutorial builds a complete one: a small town with seven rooms, a parser that understands sentences such as "put the large cogwheel into the clock", an inventory, puzzles that depend on each other, hints, undo, and saved games.

You should know classes, arrays and dictionaries. The page Strings, Arrays and Dictionaries in Practice shows a much smaller text adventure and is a good preparation.

The finished program is also in the folder `extra/samples` of the NVGT source repository, as `text_adventure.nvgt`. If you want to solve the puzzles yourself, play it before you read on, because this page gives everything away.

## 1. The Story

For a month, the clock on the market square has stood still, and with it the whole town. The clockmaker is ill, and you, her apprentice, have promised to have it running before sunrise.

Before writing code, write down what the player has to do, starting from the end:

* The pendulum may only be pushed when the clock has the right wheel, is wound up and shows the right time.
* The wheel is in a crate in the cellar. The crate is nailed down, which needs a crowbar. The cellar is dark, which needs a lantern with oil, and matches.
* There are two wheels, and only one is right. A notebook tells which.
* Winding needs a crank. The player finds it in the yard, where it's also needed for the well.
* The crowbar is in the tower. The tower is locked, and the key is in the well.
* The right time can be heard in the bell loft.

Working backward like this shows whether the story can be solved at all, and whether there is a circle. If the crowbar were in the locked cellar whose key is in the crate, nobody would ever finish.

Good puzzles make sense after the fact. Each of these can be solved by somebody who reads carefully and thinks about what the things are for, and the notebook gives the most important clues. Also, no mistake is final. If the player uses the wrong wheel, the clock throws it out, and they can try again.

## 2. Rooms and Things

```NVGT
class room {
	string id;
	string name;
	string description;
	dictionary exits; // From a direction to the ID of a room.
	bool visited = false;

	room(string id, string name, string description) {
		this.id = id;
		this.name = name;
		this.description = description;
	}
}

class thing {
	string id;
	string name; // Without an article: "brass key".
	string[] words; // Everything a player might call it, adjectives included.
	string description;
	string place; // The ID of a room, "player" or "nowhere".
	bool takeable;

	thing(string id, string name, string words, string place, bool takeable, string description) {
		this.id = id;
		this.name = name;
		this.words = words.split(" ");
		this.place = place;
		this.takeable = takeable;
		this.description = description;
	}

	string with_article() {
		if (name.ends_with("s")) {
			return "some " + name;
		}
		return ("aeiou".find(name[0]) >= 0 ? "an " : "a ") + name;
	}
}
```

`exits` leads from a direction to the ID of another room. The IDs are short names used only by the program, such as "yard". The player sees `name`.

A thing has a `place`, which is the ID of a room, "player" if it is carried, or "nowhere" if it doesn't exist yet. Many programs have a separate list for the inventory and one for each room, and then a thing must be removed from one and added to another. If one of the two steps is forgotten, it is in both or in none. With a single `place`, that can't happen.

`words` contains everything the player might call the thing, including adjectives. More words are better here. Nothing is more annoying than a game that describes a lamp and doesn't know the word "lamp".

The world is built in `create_world`, which you find in the complete program. It is mostly text. For a larger story, you would put it into a file, see Data Files and Databases.

## 3. Understanding a Command

Nobody expects a program to understand all of English. A text adventure needs only the pattern of commands: a verb, perhaps a thing, perhaps a preposition and a second thing.

```NVGT
// What the player typed, taken apart: "put the cogwheel into the clock" becomes
// the verb "put", the object "cogwheel", the preposition "in" and the second object "clock".
class command {
	string verb;
	string object;
	string preposition;
	string second;
}
```

The parser gets to this in four steps:

```NVGT
command@ parse_command(string line) {
	command result;
	line = clean_line(line) + " ";
	for (uint i = 0; i < phrase_table.length(); i += 2) {
		if (line.starts_with(phrase_table[i])) {
			line = phrase_table[i + 1] + line.substr(phrase_table[i].length());
			break;
		}
	}
	string[] words;
	string[]@ pieces = line.split(" ");
	for (uint i = 0; i < pieces.length(); i++) {
		if (pieces[i] != "" and filler_words.find(pieces[i]) < 0) {
			words.insert_last(pieces[i]);
		}
	}
	if (words.length() == 0) {
		return result;
	}
	// A direction alone is enough: "n" means "go north".
	if (words.length() == 1 and find_direction(words[0]) != "") {
		result.verb = "go";
		result.object = find_direction(words[0]);
		return result;
	}
	result.verb = find_verb(words[0]);
	for (uint i = 1; i < words.length(); i++) {
		if (words[i] == "open" or (words[i] == "up" and result.verb == "take")) {
			continue; // As in "pry the lid open" and "pick the lantern up".
		}
		if (preposition_words.find(words[i]) >= 0 and result.preposition == "") {
			result.preposition = words[i] == "into" ? "in" : words[i] == "onto" ? "on" : words[i] == "using" ? "with" : words[i];
		} else if (result.preposition == "") {
			result.object += (result.object == "" ? "" : " ") + words[i];
		} else {
			result.second += (result.second == "" ? "" : " ") + words[i];
		}
	}
	return result;
}
```

1. `clean_line` makes all letters small and removes punctuation and extra spaces. The colon stays because of times.
2. Some verbs consist of two words, like "pick up" or "blow out". The table `phrase_table` replaces them at the beginning of the line with a single one.
3. Words such as "the" and "my" are left out. They don't change the meaning.
4. The first word is the verb. The first preposition separates the two things.

A direction alone is a command, too, because walking is what players type most often. "n" is enough.

The verbs are in a table:

```NVGT
// Each line contains a verb and the other ways to say it.
const string[] verb_table = {
	"go walk run climb enter",
	"look l",
	"examine x read inspect search describe",
	"take get grab carry pick",
	"drop leave",
	"inventory i inv",
	"open pry force unlock",
	"light ignite",
	"extinguish unlight",
	"fill refill",
	"put insert place pour attach mount",
	"turn crank rotate",
	"wind",
	"set adjust",
	"push swing start press",
	"pull",
	"ring",
	"listen hear",
	"wait z",
	"help",
	"hint",
	"score",
	"undo",
	"again g"
};
```

Each line contains one verb the program knows, followed by other ways to say it. The rest of the program only deals with the first word of a line. When you watch people play, write down each word that wasn't understood, and add it here.

"pry the crate open with the crowbar" shows a small difficulty: "open" isn't part of the name of the crate. The first test of the solution failed at exactly this point. Now the parser skips "open" after the verb, and "up" after "pick".

## 4. Which Thing Is Meant?

```NVGT
// Finds the thing that is meant by some words. If there isn't exactly one, returns null and explains it in answer.
private thing@ find_thing(string words, string&out answer) {
	if (words == "") {
		answer = "You need to say what.";
		return null;
	}
	if (words == "it" or words == "them") {
		words = last_thing;
	}
	string[]@ wanted = words.split(" ");
	thing@[] found;
	for (uint i = 0; i < things.length(); i++) {
		bool fits = is_present(things[i]);
		for (uint j = 0; j < wanted.length() and fits; j++) {
			fits = things[i].words.find(wanted[j]) >= 0;
		}
		if (fits) {
			found.insert_last(things[i]);
		}
	}
	if (found.length() == 0) {
		answer = is_dark() ? "It is too dark to see anything." : "You can't see any " + words + " here.";
		return null;
	}
	if (found.length() > 1) {
		string[] names;
		for (uint i = 0; i < found.length(); i++) {
			names.insert_last("the " + found[i].name);
		}
		answer = "Which one do you mean, " + join_names(names).replace(" and ", " or ") + "?";
		return null;
	}
	last_thing = found[0].name;
	return found[0];
}
```

A thing fits if each word of the player is among its words. So "cogwheel" fits both wheels, and "large cogwheel" only one.

There are three possible results, and each needs a good answer:

* **None:** The thing isn't here, or doesn't exist. The answer uses the player's own words, so a typing mistake can be heard.
* **One:** It is remembered as `last_thing`, so the player can call it "it" in the next command.
* **Several:** The program asks which one is meant.

Only things that the player can perceive are considered. The program must not say "the crate is closed" if the player is standing in the dark and has never seen a crate.

```NVGT
bool is_present(thing@ t) {
	if (t.place == here and is_dark()) {
		return t.id == "lantern" or t.id == "matches"; // These can be found by touch. Otherwise the game could become impossible to win.
	}
	return t.place == "player" or t.place == here;
}
```

This function contains an exception for the lantern and the matches. Think of a player who drops the burning lantern in the cellar, and puts it out. Without the exception, they could never find it again, and the game would be lost without them knowing it. So these two can be found in the dark. Look for such traps in your own game, whenever something can be used up, dropped or closed.

### Asking back

```NVGT
// Carries out one line of the player and returns the answer.
string perform(string line) {
	if (won) {
		return "The story is over.";
	}
	command@ c = parse_command(line);
	// The answer to "Which one do you mean?" is not a command, but completes the last one.
	if (@question != null and c.verb == "") {
		string more = clean_line(line).replace("the ", "").replace(" one", "");
		if (question.second != "") {
			question.second = more + " " + question.second;
		} else {
			question.object = more + " " + question.object;
		}
		@c = question;
	}
	@question = null;
	if (c.verb == "again") {
		if (last_line == "") {
			return "There is nothing to repeat.";
		}
		return perform(last_line);
	}
	if (c.verb == "undo") {
		if (history.length() == 0) {
			return "There is nothing to take back.";
		}
		string state = history[history.length() - 1];
		history.remove_last();
		set_state(deserialize(state));
		return "Taken back. " + describe_room(false);
	}
	if (c.verb == "") {
		return clean_line(line) == "" ? "Please type a command, or HELP." : "I don't know how to do that. Type HELP for a list of verbs.";
	}
	last_line = line;
	string before = get_state().serialize();
	string answer = carry_out(c);
	if (get_state().serialize() != before) { // Looking around doesn't have to be taken back.
		history.insert_last(before);
		if (history.length() > 50) {
			history.remove_at(0);
		}
	}
	moves++;
	if (answer.starts_with("Which one")) {
		@question = c;
	}
	return answer;
}
```

`perform` is the only entrance to the world: a line of text goes in, and an answer comes out. If the answer is a question, the command is kept in `question`. The next line, for example "the small one", has no verb and completes it. If the player types a new command instead, the question is forgotten.

## 5. Verbs

`carry_out` chooses the function for a verb. This is one of them:

```NVGT
private string turn(thing@ t, thing@ tool) {
	if (t.id == "crank") { // It means whatever the crank fits here.
		if (@tool != null) {
			@t = tool;
		} else if (here == "yard" or here == "clock") {
			@t = get_thing(here == "yard" ? "well" : "mechanism");
		} else {
			return "There is nothing here to turn with it.";
		}
	}
	if (t.id == "well") {
		if (bucket_up) {
			return "The bucket is already up.";
		}
		if (!is_present(get_thing("crank"))) {
			return "The drum has only a square spindle. You can't turn it by hand.";
		}
		bucket_up = true;
		get_thing("key").place = "yard";
		cues.insert_last("wind");
		return "You fit the crank on the spindle and turn. After a long time the bucket comes up. Something glitters in the water: a brass key!";
	}
	if (t.id == "mechanism") {
		if (clock_wound) {
			return "It is wound up as far as it goes.";
		}
		if (!is_present(get_thing("crank"))) {
			return "There is only a square spindle. You need something to turn it with.";
		}
		clock_wound = true;
		cues.insert_last("wind");
		return "You fit the crank on the spindle and turn, until the weights hang right below the ceiling.";
	}
	if (t.id == "pendulum") {
		return push(t);
	}
	if (t.id == "tower") {
		return open(t, tool);
	}
	return "Nothing happens.";
}
```

It handles "turn crank", "wind clock", "turn well with crank" and "put crank in clock", because people express the same idea in many ways. In these functions, most lines aren't about success. They are about everything that is missing or has already been done.

Texts about failure are part of the game. "You can't do that" says nothing. "There is only a square spindle. You need something to turn it with." describes the same failure and is a clue at the same time.

Functions like this change simple variables, such as `clock_wound` and `tower_open`. The descriptions depend on them, in `describe_thing`. It is important that the text changes when the world does. If you still heard that the weights are at the bottom after you have wound the clock, the player would doubt what they did.

## 6. Hints and Progress

```NVGT
string next_hint() {
	if (!bucket_up) {
		return "The notebook in the shop tells where the key is. The yard has what you need to get it.";
	}
	if (!tower_open) {
		return "You need the brass key from the yard to open the tower door in the square.";
	}
	if (!crate_open) {
		if (!lantern_lit) {
			return "The cellar is too dark. The lantern in the shop needs oil, which is in the yard, and matches.";
		}
		return "The crate in the cellar is nailed down. Have you looked around at the foot of the tower?";
	}
	if (wheel_in_clock != "large") {
		return "One of the two cogwheels belongs into the clock. Examine them, and compare with the notebook.";
	}
	if (!clock_wound) {
		return "The clock has to be wound. You have used something that turns a square spindle before.";
	}
	if (clock_time != 330) {
		return "Set the clock to the right time. The bell loft is a good place to listen.";
	}
	return "Everything is ready. Push the pendulum.";
}

int count_solved() {
	bool[] solved = {lantern_lit, bucket_up, tower_open, crate_open, wheel_in_clock == "large", clock_wound, clock_time == 330, won};
	int count = 0;
	for (uint i = 0; i < solved.length(); i++) {
		count += solved[i] ? 1 : 0;
	}
	return count;
}
```

Neither function keeps a list of its own. They look at the world and find out what is still missing. So a hint always fits, even if the player does things in an unusual order or loads a saved game.

The hints name the next problem but rarely the whole solution. If you want, give a second, clearer hint when the player asks twice in a row.

## 7. The State: Undo and Saved Games

Everything that can change goes into one dictionary:

```NVGT
dictionary@ get_state() {
	dictionary d = {{"here", here}, {"moves", moves}, {"won", won}, {"lantern_full", lantern_full}, {"lantern_lit", lantern_lit},
		{"bucket_up", bucket_up}, {"tower_open", tower_open}, {"crate_open", crate_open}, {"wheel_in_clock", wheel_in_clock},
		{"clock_wound", clock_wound}, {"clock_time", clock_time}};
	for (uint i = 0; i < things.length(); i++) {
		d.set("place " + things[i].id, things[i].place);
	}
	string[]@ ids = rooms.get_keys();
	for (uint i = 0; i < ids.length(); i++) {
		d.set("visited " + ids[i], get_room(ids[i]).visited);
	}
	return d;
}
```

`set_state` does the opposite. With this pair, two features cost only a few lines:

* **Undo:** Before each command, the state is turned into a string. If the command has changed something, this string is added to `history`, which keeps the last fifty. "undo" takes back the last one. Looking around changes nothing, so it doesn't take up a place in the list.
* **Saved games:** The include `save_game.nvgt` receives the same dictionary and takes care of the file.

```NVGT
// The commands that deal with files. Returns an empty string if the line is something else.
string perform_file_command(adventure@ story, string line) {
	line = clean_line(line);
	if (line == "save" or line.starts_with("save ")) {
		string slot = line == "save" ? "quick" : line.substr(5);
		if (save_story(story, slot)) {
			return "Saved as " + slot + ".";
		}
		return storage.error == SAVE_GAME_BAD_SLOT ? "Please use only letters, digits and spaces in the name." : "The game could not be saved.";
	}
	if (line == "restore" or line.starts_with("restore ") or line == "load" or line.starts_with("load ")) {
		int space = line.find(" ");
		string slot = space < 0 ? choose_slot("Which game do you want to go on with?") : line.substr(space + 1);
		if (slot == "") {
			return "Nothing has been loaded.";
		}
		dictionary@ state = storage.load(slot);
		if (@state == null) {
			return storage.error == SAVE_GAME_NOT_FOUND ? "There is no saved game called " + slot + "." : "That saved game is damaged.";
		}
		story.set_state(state);
		return "Loaded. " + story.describe_room();
	}
	return "";
}
```

The dictionary contains only what can change, not the descriptions. If you correct a text in a new version, players with an old saved game see the correction.

A forgotten variable is the usual mistake here: the tower is open, you save, load, and it is locked again. That is why the test loads the state into a new world after each command of the solution and compares both.

The commands for files are not in the class `adventure`. The world shouldn't know about files, and a game that is being tested shouldn't write any.

## 8. The Interface

```NVGT
// Plays until the story ends or the player quits.
void play(adventure@ story, string beginning) {
	audio_form f;
	f.create_window("Half Past Five", false, false);
	int command_field = f.create_input_box("What do you do?");
	int story_field = f.create_input_box("The story so far", "", "", 0, true, true);
	int enter_button = f.create_button("Do it", true);
	int quit_button = f.create_button("Save and quit", false, true);
	f.focus_silently(command_field);
	string transcript = beginning;
	f.set_text(story_field, transcript);
	speak(beginning, false);
	while (true) {
		wait(5);
		f.monitor();
		string line = f.get_text(command_field);
		bool enter = f.is_pressed(enter_button);
		if (f.is_pressed(quit_button) or (enter and clean_line(line) == "quit")) {
			speak(save_story(story, "last") ? "Your progress has been saved." : "Your progress could not be saved.");
			return;
		}
		if (!enter) {
			continue;
		}
		string answer = perform_file_command(story, line);
		if (answer == "") {
			answer = story.perform(line);
		}
		f.set_text(command_field, "");
		f.focus_silently(command_field);
		// The whole story can be read again in the second field. Its cursor waits at the latest command.
		int lines = transcript.split("\n").length();
		transcript += "\n> " + line + "\n" + answer;
		f.set_text(story_field, transcript);
		f.set_line(story_field, lines + 1);
		play_cues(story);
		if (story.won) {
			storage.remove("last");
			show_message(answer);
			return;
		}
		speak(answer);
	}
}
```

The interface is a form with two fields. In the first, the player types a command, and enter carries it out, since "Do it" is the primary button. The answer is spoken at once.

The second field contains the whole story so far. This is more important than it may seem. Speech is gone as soon as it has been heard, but in a text adventure, one word in a description can be the clue. With tab, the player gets to the text and can read it line by line, letter by letter, or on a braille display. The cursor waits at the latest command.

Sounds only support the text here. The world writes the names of sounds into `cues`, and `play_cues` plays them. The most useful one is the bell, which the player can really count, and the text says the same for those who can't hear it.

Leaving the game with escape saves the story as "last", so there is no question and nothing is lost.

## 9. The Complete Program

Save this as `text_adventure.nvgt`. No other files are needed.

```NVGT
// Half Past Five, a text adventure that understands typed commands. It needs no sound files.
// The manual explains this program step by step in the page Text Adventure and Interactive Fiction Project.
// To test it without a window: nvgt text_adventure.nvgt -- test
#include "form.nvgt"
#include "menu.nvgt" // Also provides speak().
#include "save_game.nvgt"

// The world. Nothing in this part speaks, plays sounds or reads keys: text goes in, and text comes out.

class room {
	string id;
	string name;
	string description;
	dictionary exits; // From a direction to the ID of a room.
	bool visited = false;

	room(string id, string name, string description) {
		this.id = id;
		this.name = name;
		this.description = description;
	}
}

class thing {
	string id;
	string name; // Without an article: "brass key".
	string[] words; // Everything a player might call it, adjectives included.
	string description;
	string place; // The ID of a room, "player" or "nowhere".
	bool takeable;

	thing(string id, string name, string words, string place, bool takeable, string description) {
		this.id = id;
		this.name = name;
		this.words = words.split(" ");
		this.place = place;
		this.takeable = takeable;
		this.description = description;
	}

	string with_article() {
		if (name.ends_with("s")) {
			return "some " + name;
		}
		return ("aeiou".find(name[0]) >= 0 ? "an " : "a ") + name;
	}
}

// What the player typed, taken apart: "put the cogwheel into the clock" becomes
// the verb "put", the object "cogwheel", the preposition "in" and the second object "clock".
class command {
	string verb;
	string object;
	string preposition;
	string second;
}

const string[] direction_names = {"north", "south", "east", "west", "up", "down"};

// Each line contains a verb and the other ways to say it.
const string[] verb_table = {
	"go walk run climb enter",
	"look l",
	"examine x read inspect search describe",
	"take get grab carry pick",
	"drop leave",
	"inventory i inv",
	"open pry force unlock",
	"light ignite",
	"extinguish unlight",
	"fill refill",
	"put insert place pour attach mount",
	"turn crank rotate",
	"wind",
	"set adjust",
	"push swing start press",
	"pull",
	"ring",
	"listen hear",
	"wait z",
	"help",
	"hint",
	"score",
	"undo",
	"again g"
};

// Pairs of what is typed and what is meant.
const string[] phrase_table = {
	"pick up ", "take ",
	"put down ", "drop ",
	"look at ", "examine ",
	"look in ", "examine ",
	"listen to ", "listen ",
	"turn on ", "light ",
	"turn off ", "extinguish ",
	"blow out ", "extinguish ",
	"put out ", "extinguish ",
	"go to ", "go "
};

const string[] filler_words = {"the", "a", "an", "some", "my", "please", "then"};
const string[] preposition_words = {"with", "in", "into", "on", "onto", "to", "at", "using", "from"};

// Returns the full name of a direction, or an empty string.
string find_direction(string word) {
	for (uint i = 0; i < direction_names.length(); i++) {
		if (word == direction_names[i] or word == direction_names[i][0]) {
			return direction_names[i];
		}
	}
	return "";
}

// Returns the main form of a verb, or an empty string.
string find_verb(string word) {
	for (uint i = 0; i < verb_table.length(); i++) {
		string[]@ forms = verb_table[i].split(" ");
		if (forms.find(word) >= 0) {
			return forms[0];
		}
	}
	return "";
}

// Small letters, no punctuation, single spaces. The colon stays, because of times such as 5:30.
string clean_line(string line) {
	line = line.lower();
	string result;
	for (uint i = 0; i < line.length(); i++) {
		string c = line[i];
		if (",.;!?\"\t".find(c) >= 0) {
			c = " ";
		}
		if (c != " " or !result.ends_with(" ")) {
			result += c;
		}
	}
	return result.trim_whitespace();
}

command@ parse_command(string line) {
	command result;
	line = clean_line(line) + " ";
	for (uint i = 0; i < phrase_table.length(); i += 2) {
		if (line.starts_with(phrase_table[i])) {
			line = phrase_table[i + 1] + line.substr(phrase_table[i].length());
			break;
		}
	}
	string[] words;
	string[]@ pieces = line.split(" ");
	for (uint i = 0; i < pieces.length(); i++) {
		if (pieces[i] != "" and filler_words.find(pieces[i]) < 0) {
			words.insert_last(pieces[i]);
		}
	}
	if (words.length() == 0) {
		return result;
	}
	// A direction alone is enough: "n" means "go north".
	if (words.length() == 1 and find_direction(words[0]) != "") {
		result.verb = "go";
		result.object = find_direction(words[0]);
		return result;
	}
	result.verb = find_verb(words[0]);
	for (uint i = 1; i < words.length(); i++) {
		if (words[i] == "open" or (words[i] == "up" and result.verb == "take")) {
			continue; // As in "pry the lid open" and "pick the lantern up".
		}
		if (preposition_words.find(words[i]) >= 0 and result.preposition == "") {
			result.preposition = words[i] == "into" ? "in" : words[i] == "onto" ? "on" : words[i] == "using" ? "with" : words[i];
		} else if (result.preposition == "") {
			result.object += (result.object == "" ? "" : " ") + words[i];
		} else {
			result.second += (result.second == "" ? "" : " ") + words[i];
		}
	}
	return result;
}

// Understands "5:30", "530", "half past five" and "five thirty". Returns minutes since midnight, or -1.
int parse_time(string text) {
	const string[] numbers = {"twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"};
	bool half = text.starts_with("half past ");
	if (half) {
		text = text.substr(10);
	}
	for (uint i = 0; i < numbers.length(); i++) {
		if (text == numbers[i] or text == numbers[i] + " o'clock") {
			return i * 60 + (half ? 30 : 0);
		}
		if (text == numbers[i] + " thirty") {
			return i * 60 + 30;
		}
	}
	text = text.replace(":", "").replace(" ", "");
	if (!text.is_digits() or text.length() > 4) {
		return -1;
	}
	int number = parse_int(text);
	int hours = text.length() <= 2 ? number : number / 100;
	int minutes = text.length() <= 2 ? 0 : number % 100;
	if (hours > 23 or minutes > 59) {
		return -1;
	}
	return (hours % 12) * 60 + minutes + (half ? 30 : 0);
}

class adventure {
	dictionary rooms; // From an ID to a room.
	thing@[] things;
	string here = "square"; // The room the player is in.
	int moves = 0;
	bool won = false;
	string[] cues; // Sounds the interface should play. It empties this list.

	// Everything about the story that can change, apart from the places of things.
	bool lantern_full = false;
	bool lantern_lit = false;
	bool bucket_up = false;
	bool tower_open = false;
	bool crate_open = false;
	string wheel_in_clock = ""; // The ID of a cogwheel.
	bool clock_wound = false;
	int clock_time = -1; // Minutes since midnight.

	private string last_thing; // What "it" means.
	private string last_line; // For "again".
	private command@ question; // The command that is waiting for an answer to "Which one?"
	private string[] history; // Earlier states, for "undo".

	adventure() {
		create_world();
	}

	// Building the world.

	private void add_room(string id, string name, string description, string[]@ exits) {
		room r(id, name, description);
		for (uint i = 0; i + 1 < exits.length(); i += 2) {
			r.exits.set(exits[i], exits[i + 1]);
		}
		rooms.set(id, @r);
	}

	private void create_world() {
		add_room("square", "Market Square", "It is still dark, and nobody is about. The clock tower stands to the north. The clockmaker's shop is to the east.",
			{"north", "hall", "east", "shop"});
		add_room("shop", "Clockmaker's Shop", "A hundred clocks used to tick in here. Since old Marlena fell ill, they have run down one by one. A door leads north into the yard, and stairs go down to the cellar. The square is to the west.",
			{"west", "square", "north", "yard", "down", "cellar"});
		add_room("cellar", "Cellar", "A low vault that smells of iron and apples. The stairs lead up to the shop.",
			{"up", "shop"});
		add_room("yard", "Yard", "A small yard between high walls. In the middle is a well. The shop is to the south.",
			{"south", "shop"});
		add_room("hall", "Foot of the Tower", "A bare room with walls as thick as a man is tall. A ladder goes up into the dark, and the square is to the south.",
			{"south", "square", "up", "clock"});
		add_room("clock", "Clock Room", "The clock fills the room like a sleeping animal. Its pendulum hangs still. One ladder leads down, another up to the bells.",
			{"down", "hall", "up", "loft"});
		add_room("loft", "Bell Loft", "Cold air blows through the louvers. You can hear the river far below. A ladder leads down to the clock.",
			{"down", "clock"});

		things = {
			thing("matches", "matches", "matches match box", "shop", true, "A box of matches, nearly full."),
			thing("lantern", "lantern", "lantern lamp light", "shop", true, "A storm lantern with a glass chimney."),
			thing("notebook", "notebook", "notebook book notes note", "shop", true,
				"Marlena's handwriting: \"The tower clock. If she stops, the great wheel is worn. The new one is in the crate in my cellar. Forty teeth, not one fewer, or she runs wild. "
				+ "The key to the tower is where nobody looks: down the well. Wind her with the crank, set the hands, and push the pendulum. For the right time, go up to the bells and listen.\""),
			thing("clocks", "silent clocks", "clocks silent hundred", "shop", false, "Each shows a different time, and all of them are wrong."),
			thing("oil", "oil can", "oil can", "yard", true, "A can of lamp oil. There is enough left for one lantern."),
			thing("well", "well", "well bucket rope shaft", "yard", false, ""),
			thing("crank", "crank", "crank handle", "yard", true, "An iron crank with a square socket. It fits the well, and perhaps other things."),
			thing("key", "brass key", "key brass", "nowhere", true, "A heavy brass key, still wet."),
			thing("tower", "tower door", "door tower lock", "square", false, ""),
			thing("crowbar", "crowbar", "crowbar bar iron", "hall", true, "A crowbar as long as your arm."),
			thing("crate", "crate", "crate lid box wooden", "cellar", false, ""),
			thing("large", "large cogwheel", "cogwheel wheel cog gear large big", "nowhere", true, "You count the teeth: forty."),
			thing("small", "small cogwheel", "cogwheel wheel cog gear small little", "nowhere", true, "You count the teeth: thirty-two."),
			thing("mechanism", "tower clock", "clock mechanism hands spindle winding drum", "clock", false, ""),
			thing("pendulum", "pendulum", "pendulum", "clock", false, "A bronze disc on a rod, taller than you are."),
			thing("bells", "bells", "bells bell", "loft", false, "Three bells. Nobody has heard them for a month.")
		};
	}

	room@ get_room(string id) {
		room@ result;
		rooms.get(id, @result);
		return result;
	}

	thing@ get_thing(string id) {
		for (uint i = 0; i < things.length(); i++) {
			if (things[i].id == id) {
				return things[i];
			}
		}
		return null;
	}

	bool has(string id) {
		return get_thing(id).place == "player";
	}

	bool is_dark() {
		string lantern_place = get_thing("lantern").place;
		return here == "cellar" and !(lantern_lit and (lantern_place == "player" or lantern_place == here));
	}

	bool is_present(thing@ t) {
		if (t.place == here and is_dark()) {
			return t.id == "lantern" or t.id == "matches"; // These can be found by touch. Otherwise the game could become impossible to win.
		}
		return t.place == "player" or t.place == here;
	}

	// Some descriptions depend on what has happened.
	string describe_thing(thing@ t) {
		if (t.id == "lantern") {
			return t.description + (lantern_lit ? " It is burning." : lantern_full ? " It is full of oil, but not lit." : " It is empty.");
		}
		if (t.id == "well") {
			return bucket_up ? "The bucket stands on the edge of the well." : "The rope goes down into the dark. It is wound around a drum with a square spindle, on which a crank fits.";
		}
		if (t.id == "tower") {
			return tower_open ? "The door is open." : "Heavy oak with a brass lock. It is locked.";
		}
		if (t.id == "crate") {
			return crate_open ? "An open crate, full of straw." : "A wooden crate. The lid is nailed down.";
		}
		if (t.id == "mechanism") {
			string text = wheel_in_clock == "" ? "Between two axles there is a gap where a cogwheel belongs. " : "The " + get_thing(wheel_in_clock).name + " sits in its place. ";
			text += clock_wound ? "The clock is wound up. " : "The weights are at the bottom, and there is a square spindle for a crank. ";
			return text + (clock_time < 0 ? "The hands point to nothing in particular." : "The hands show " + format_clock(clock_time) + ".");
		}
		return t.description;
	}

	string format_clock(int time) {
		int hours = time / 60;
		int minutes = time % 60;
		return (hours == 0 ? 12 : hours) + ":" + (minutes < 10 ? "0" : "") + minutes;
	}

	string describe_room(bool complete = true) {
		if (is_dark()) {
			return "It is pitch dark. You can only make out the stairs that lead up.";
		}
		room@ r = get_room(here);
		string text = r.name + ". ";
		if (complete or !r.visited) {
			text += r.description;
		}
		r.visited = true;
		string[] names;
		for (uint i = 0; i < things.length(); i++) {
			if (things[i].place == here and things[i].takeable) {
				names.insert_last(things[i].with_article());
			}
		}
		if (here == "cellar") {
			names.insert_last(crate_open ? "an open crate" : "a crate");
		}
		if (names.length() > 0) {
			text += " You see " + join_names(names) + " here.";
		}
		return text.trim_whitespace();
	}

	string join_names(string[]@ names) {
		string text;
		for (uint i = 0; i < names.length(); i++) {
			if (i > 0) {
				text += i == names.length() - 1 ? " and " : ", ";
			}
			text += names[i];
		}
		return text;
	}

	// Understanding the player.

	// Finds the thing that is meant by some words. If there isn't exactly one, returns null and explains it in answer.
	private thing@ find_thing(string words, string&out answer) {
		if (words == "") {
			answer = "You need to say what.";
			return null;
		}
		if (words == "it" or words == "them") {
			words = last_thing;
		}
		string[]@ wanted = words.split(" ");
		thing@[] found;
		for (uint i = 0; i < things.length(); i++) {
			bool fits = is_present(things[i]);
			for (uint j = 0; j < wanted.length() and fits; j++) {
				fits = things[i].words.find(wanted[j]) >= 0;
			}
			if (fits) {
				found.insert_last(things[i]);
			}
		}
		if (found.length() == 0) {
			answer = is_dark() ? "It is too dark to see anything." : "You can't see any " + words + " here.";
			return null;
		}
		if (found.length() > 1) {
			string[] names;
			for (uint i = 0; i < found.length(); i++) {
				names.insert_last("the " + found[i].name);
			}
			answer = "Which one do you mean, " + join_names(names).replace(" and ", " or ") + "?";
			return null;
		}
		last_thing = found[0].name;
		return found[0];
	}

	// Carries out one line of the player and returns the answer.
	string perform(string line) {
		if (won) {
			return "The story is over.";
		}
		command@ c = parse_command(line);
		// The answer to "Which one do you mean?" is not a command, but completes the last one.
		if (@question != null and c.verb == "") {
			string more = clean_line(line).replace("the ", "").replace(" one", "");
			if (question.second != "") {
				question.second = more + " " + question.second;
			} else {
				question.object = more + " " + question.object;
			}
			@c = question;
		}
		@question = null;
		if (c.verb == "again") {
			if (last_line == "") {
				return "There is nothing to repeat.";
			}
			return perform(last_line);
		}
		if (c.verb == "undo") {
			if (history.length() == 0) {
				return "There is nothing to take back.";
			}
			string state = history[history.length() - 1];
			history.remove_last();
			set_state(deserialize(state));
			return "Taken back. " + describe_room(false);
		}
		if (c.verb == "") {
			return clean_line(line) == "" ? "Please type a command, or HELP." : "I don't know how to do that. Type HELP for a list of verbs.";
		}
		last_line = line;
		string before = get_state().serialize();
		string answer = carry_out(c);
		if (get_state().serialize() != before) { // Looking around doesn't have to be taken back.
			history.insert_last(before);
			if (history.length() > 50) {
				history.remove_at(0);
			}
		}
		moves++;
		if (answer.starts_with("Which one")) {
			@question = c;
		}
		return answer;
	}

	private string carry_out(command@ c) {
		if (c.verb == "go") {
			return go(c.object != "" ? c.object : c.second);
		} else if (c.verb == "look") {
			return describe_room();
		} else if (c.verb == "inventory") {
			return list_inventory();
		} else if (c.verb == "wait") {
			return "Time passes. It doesn't get lighter yet.";
		} else if (c.verb == "help") {
			return "Type short commands such as GO NORTH or N, LOOK, EXAMINE WELL, TAKE LANTERN, DROP IT, INVENTORY, OPEN CRATE WITH CROWBAR, FILL, LIGHT, TURN, PUT something IN something, WIND, SET something TO a time, PUSH, LISTEN. "
				+ "AGAIN repeats a command, UNDO takes one back, and HINT helps you on. SAVE, RESTORE and QUIT do what they say.";
		} else if (c.verb == "hint") {
			return next_hint();
		} else if (c.verb == "score") {
			return "You have solved " + count_solved() + " of 8 problems with " + moves + " commands.";
		} else if (c.verb == "listen") {
			return listen();
		} else if (c.verb == "take" and (c.object == "all" or c.object == "everything")) {
			return take_all();
		} else if (c.verb == "light" and c.object == "" and has("lantern")) {
			c.object = "lantern";
		} else if (c.verb == "fill" and c.object == "" and has("lantern")) {
			c.object = "lantern";
		} else if (c.verb == "wind" and c.object == "" and here == "clock") {
			c.object = "clock";
		}
		// All other verbs need a thing.
		string problem;
		thing@ t = find_thing(c.object, problem);
		if (@t == null) {
			return c.object == "" ? "What do you want to " + c.verb + "?" : problem;
		}
		thing@ tool;
		if (c.second != "" and c.verb != "set") {
			@tool = find_thing(c.second, problem);
			if (@tool == null) {
				return problem;
			}
		}
		if (c.verb == "examine") {
			return describe_thing(t);
		} else if (c.verb == "take") {
			return take(t);
		} else if (c.verb == "drop") {
			return drop(t);
		} else if (c.verb == "open") {
			return open(t, tool);
		} else if (c.verb == "fill") {
			return fill(t);
		} else if (c.verb == "light") {
			return light(t);
		} else if (c.verb == "extinguish") {
			return extinguish(t);
		} else if (c.verb == "put") {
			return put(t, tool);
		} else if (c.verb == "turn" or c.verb == "wind" or c.verb == "pull") {
			return turn(t, tool);
		} else if (c.verb == "set") {
			return set_clock(t, c.second);
		} else if (c.verb == "push") {
			return push(t);
		} else if (c.verb == "ring") {
			return t.id == "bells" ? "Without the clock, that would only wake the town at the wrong time." : "It makes no sound.";
		}
		return "Nothing happens.";
	}

	// The verbs.

	private string go(string direction) {
		string way = find_direction(direction);
		if (way == "") {
			return "Which way? You can go north, south, east, west, up or down.";
		}
		string target;
		if (!get_room(here).exits.get(way, target)) {
			return "You can't go that way.";
		}
		if (target == "hall" and here == "square" and !tower_open) {
			return "The tower door is locked.";
		}
		here = target;
		cues.insert_last("step");
		return describe_room(false);
	}

	private string list_inventory() {
		string[] names;
		for (uint i = 0; i < things.length(); i++) {
			if (things[i].place == "player") {
				names.insert_last(things[i].with_article() + (things[i].id == "lantern" and lantern_lit ? ", burning" : ""));
			}
		}
		return names.length() == 0 ? "You carry nothing." : "You carry " + join_names(names) + ".";
	}

	private string take(thing@ t) {
		if (t.place == "player") {
			return "You already have it.";
		}
		if (!t.takeable) {
			return "You can't take the " + t.name + " with you.";
		}
		t.place = "player";
		cues.insert_last("take");
		return "You take the " + t.name + ".";
	}

	private string take_all() {
		string[] names;
		for (uint i = 0; i < things.length(); i++) {
			if (things[i].takeable and things[i].place == here and is_present(things[i])) {
				things[i].place = "player";
				names.insert_last("the " + things[i].name);
			}
		}
		if (names.length() == 0) {
			return "There is nothing here to take.";
		}
		cues.insert_last("take");
		return "You take " + join_names(names) + ".";
	}

	private string drop(thing@ t) {
		if (t.place != "player") {
			return "You don't have it.";
		}
		t.place = here;
		return "You put down the " + t.name + ".";
	}

	private string open(thing@ t, thing@ tool) {
		if (t.id == "tower") {
			if (tower_open) {
				return "It is already open.";
			}
			if (!has("key")) {
				return "It is locked, and you have no key.";
			}
			tower_open = true;
			cues.insert_last("open");
			return "The brass key turns with a click. The tower door swings open.";
		}
		if (t.id == "crate") {
			if (crate_open) {
				return "It is already open.";
			}
			if (!has("crowbar") or (@tool != null and tool.id != "crowbar")) {
				return "The lid is nailed down. You need something to pry it off with.";
			}
			crate_open = true;
			get_thing("large").place = "cellar";
			get_thing("small").place = "cellar";
			cues.insert_last("open");
			return "The nails give way with a screech. In the straw you find two cogwheels, a large one and a small one.";
		}
		return "You can't open that.";
	}

	private string fill(thing@ t) {
		if (t.id != "lantern") {
			return "There is no point in filling that.";
		}
		if (lantern_full) {
			return "It is already full.";
		}
		if (!is_present(get_thing("oil"))) {
			return "You have nothing to fill it with.";
		}
		lantern_full = true;
		return "You pour the oil into the lantern.";
	}

	private string light(thing@ t) {
		if (t.id == "matches") {
			return "The match flares up and dies in the draft.";
		}
		if (t.id != "lantern") {
			return "Better not.";
		}
		if (lantern_lit) {
			return "It is already burning.";
		}
		if (!has("matches")) {
			return "You have nothing to light it with.";
		}
		if (!lantern_full) {
			return "The wick glows for a moment and goes out. The lantern is empty.";
		}
		bool was_dark = is_dark();
		lantern_lit = true;
		cues.insert_last("light");
		return "The lantern burns with a steady flame." + (was_dark and !is_dark() ? " " + describe_room() : "");
	}

	private string extinguish(thing@ t) {
		if (t.id != "lantern" or !lantern_lit) {
			return "It isn't burning.";
		}
		lantern_lit = false;
		return "You turn down the wick, and the flame goes out.";
	}

	private string put(thing@ t, thing@ target) {
		if (@target == null) {
			return "Where do you want to put it?";
		}
		if (t.id == "oil" and target.id == "lantern") {
			return fill(target);
		}
		if (t.id == "crank" and (target.id == "well" or target.id == "mechanism")) {
			return turn(target, t);
		}
		if (t.id == "key" and target.id == "tower") {
			return open(target, t);
		}
		if (target.id == "mechanism" and (t.id == "large" or t.id == "small")) {
			if (t.place != "player") {
				return "You don't have it.";
			}
			if (wheel_in_clock != "") {
				return "There is already a wheel in the gap.";
			}
			wheel_in_clock = t.id;
			t.place = "nowhere";
			cues.insert_last("open");
			return "The " + t.name + " slides onto its axle and catches.";
		}
		return "That doesn't fit.";
	}

	private string turn(thing@ t, thing@ tool) {
		if (t.id == "crank") { // It means whatever the crank fits here.
			if (@tool != null) {
				@t = tool;
			} else if (here == "yard" or here == "clock") {
				@t = get_thing(here == "yard" ? "well" : "mechanism");
			} else {
				return "There is nothing here to turn with it.";
			}
		}
		if (t.id == "well") {
			if (bucket_up) {
				return "The bucket is already up.";
			}
			if (!is_present(get_thing("crank"))) {
				return "The drum has only a square spindle. You can't turn it by hand.";
			}
			bucket_up = true;
			get_thing("key").place = "yard";
			cues.insert_last("wind");
			return "You fit the crank on the spindle and turn. After a long time the bucket comes up. Something glitters in the water: a brass key!";
		}
		if (t.id == "mechanism") {
			if (clock_wound) {
				return "It is wound up as far as it goes.";
			}
			if (!is_present(get_thing("crank"))) {
				return "There is only a square spindle. You need something to turn it with.";
			}
			clock_wound = true;
			cues.insert_last("wind");
			return "You fit the crank on the spindle and turn, until the weights hang right below the ceiling.";
		}
		if (t.id == "pendulum") {
			return push(t);
		}
		if (t.id == "tower") {
			return open(t, tool);
		}
		return "Nothing happens.";
	}

	private string set_clock(thing@ t, string words) {
		if (t.id != "mechanism") {
			return "You can't set that.";
		}
		int time = parse_time(words);
		if (time < 0) {
			return "Set it to what time? For example: SET CLOCK TO 9:15.";
		}
		clock_time = time;
		return "You turn the hands to " + format_clock(time) + ".";
	}

	private string push(thing@ t) {
		if (t.id == "mechanism") {
			@t = get_thing("pendulum");
		}
		if (t.id != "pendulum") {
			return "It doesn't move.";
		}
		if (wheel_in_clock == "") {
			return "The pendulum swings twice and stops. The wheels on both sides of the gap don't even move.";
		}
		if (!clock_wound) {
			return "The pendulum swings, but nothing drives it. After a while it stops.";
		}
		if (wheel_in_clock == "small") {
			wheel_in_clock = "";
			get_thing("small").place = "clock";
			clock_wound = false;
			clock_time = -1;
			return "The clock runs wild! The hands race around, until the weights crash to the floor and the small cogwheel jumps out at your feet.";
		}
		if (clock_time != 5 * 60 + 30) {
			return "The clock ticks. But " + (clock_time < 0 ? "the hands show no time at all" : "is " + format_clock(clock_time) + " the right time") + "? You stop the pendulum again. The town will rely on this clock.";
		}
		won = true;
		cues.insert_last("won");
		return "The pendulum swings. Tick. Tock. With a deep breath, the great clock comes to life. Above you, the bells begin to ring, and in the square the first window lights up. "
			+ "Marlena will have heard it, too. You have won, with " + (moves + 1) + " commands.";
	}

	private string listen() {
		if (here == "loft") {
			cues.insert_last("bells");
			return "Across the river, the bell of Saint Anne's strikes: five deep strokes, and then a light one for the half hour.";
		}
		if (here == "shop") {
			return "Not a single clock is ticking.";
		}
		return "It is very quiet. Too quiet, for a town with a tower clock.";
	}

	// Progress. Both functions look at the state, so nothing has to be counted along the way.

	int count_solved() {
		bool[] solved = {lantern_lit, bucket_up, tower_open, crate_open, wheel_in_clock == "large", clock_wound, clock_time == 330, won};
		int count = 0;
		for (uint i = 0; i < solved.length(); i++) {
			count += solved[i] ? 1 : 0;
		}
		return count;
	}

	string next_hint() {
		if (!bucket_up) {
			return "The notebook in the shop tells where the key is. The yard has what you need to get it.";
		}
		if (!tower_open) {
			return "You need the brass key from the yard to open the tower door in the square.";
		}
		if (!crate_open) {
			if (!lantern_lit) {
				return "The cellar is too dark. The lantern in the shop needs oil, which is in the yard, and matches.";
			}
			return "The crate in the cellar is nailed down. Have you looked around at the foot of the tower?";
		}
		if (wheel_in_clock != "large") {
			return "One of the two cogwheels belongs into the clock. Examine them, and compare with the notebook.";
		}
		if (!clock_wound) {
			return "The clock has to be wound. You have used something that turns a square spindle before.";
		}
		if (clock_time != 330) {
			return "Set the clock to the right time. The bell loft is a good place to listen.";
		}
		return "Everything is ready. Push the pendulum.";
	}

	// The state, as a dictionary that can be saved. The texts are part of the program, so they aren't included.

	dictionary@ get_state() {
		dictionary d = {{"here", here}, {"moves", moves}, {"won", won}, {"lantern_full", lantern_full}, {"lantern_lit", lantern_lit},
			{"bucket_up", bucket_up}, {"tower_open", tower_open}, {"crate_open", crate_open}, {"wheel_in_clock", wheel_in_clock},
			{"clock_wound", clock_wound}, {"clock_time", clock_time}};
		for (uint i = 0; i < things.length(); i++) {
			d.set("place " + things[i].id, things[i].place);
		}
		string[]@ ids = rooms.get_keys();
		for (uint i = 0; i < ids.length(); i++) {
			d.set("visited " + ids[i], get_room(ids[i]).visited);
		}
		return d;
	}

	void set_state(dictionary@ d) {
		d.get("here", here);
		d.get("moves", moves);
		d.get("won", won);
		d.get("lantern_full", lantern_full);
		d.get("lantern_lit", lantern_lit);
		d.get("bucket_up", bucket_up);
		d.get("tower_open", tower_open);
		d.get("crate_open", crate_open);
		d.get("wheel_in_clock", wheel_in_clock);
		d.get("clock_wound", clock_wound);
		d.get("clock_time", clock_time);
		for (uint i = 0; i < things.length(); i++) {
			d.get("place " + things[i].id, things[i].place);
		}
		string[]@ ids = rooms.get_keys();
		for (uint i = 0; i < ids.length(); i++) {
			d.get("visited " + ids[i], get_room(ids[i]).visited);
		}
	}
}

const string introduction = "For a month, the tower clock has stood still, and with it the town. Bakers oversleep, ferries leave without passengers. "
	+ "Marlena the clockmaker is ill, and you are her apprentice, since Tuesday. You have promised to have the clock running before sunrise.";

// The interface. Everything from here on needs a window.

save_game@ storage;
dictionary sounds; // From a cue to a sound.

void add_sound(string cue, double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.set_edge_fades(3, length * 3 / 4);
	for (uint i = 0; i < frequencies.length(); i++) {
		synth.freq_ms(frequencies[i], length);
		synth.rest_ms(length);
	}
	sounds.set(cue, synth.write_wave_sound());
}

void create_sounds() {
	add_sound("step", {90, 80, 95}, 180, 4, -14);
	add_sound("take", {500, 700}, 70, 4, -14);
	add_sound("open", {140, 120, 180, 90}, 90, 1, -16);
	add_sound("light", {900, 1200, 1500}, 60, 3, -16);
	add_sound("wind", {200, 220, 200, 220, 200, 220, 200, 220}, 110, 2, -20);
	add_sound("bells", {392, 392, 392, 392, 392, 784}, 1100, 3, -12);
	add_sound("won", {523, 392, 440, 294, 294, 440, 523, 392}, 600, 3, -8);
}

void play_cues(adventure@ story) {
	for (uint i = 0; i < story.cues.length(); i++) {
		sound@ s;
		if (sounds.get(story.cues[i], @s) and @s != null) {
			s.stop();
			s.play();
		}
	}
	story.cues.resize(0);
}

// Asks for one of the saved games. Returns an empty string for escape.
string choose_slot(string prompt) {
	string[]@ names = storage.list();
	if (names.length() == 0) {
		return "";
	}
	menu m;
	m.intro_text = prompt;
	m.wrap = true;
	for (uint i = 0; i < names.length(); i++) {
		save_game_slot@ slot = storage.get_slot(names[i]);
		string text = names[i];
		if (@slot != null) {
			string room_name;
			slot.info.get("room", room_name);
			text += ", " + room_name;
		}
		m.add_item(text, names[i]);
	}
	m.run();
	return m.selected_item_id;
}

bool save_story(adventure@ story, string slot) {
	dictionary info = {{"room", story.get_room(story.here).name}};
	return storage.save(slot, story.get_state(), info);
}

// The commands that deal with files. Returns an empty string if the line is something else.
string perform_file_command(adventure@ story, string line) {
	line = clean_line(line);
	if (line == "save" or line.starts_with("save ")) {
		string slot = line == "save" ? "quick" : line.substr(5);
		if (save_story(story, slot)) {
			return "Saved as " + slot + ".";
		}
		return storage.error == SAVE_GAME_BAD_SLOT ? "Please use only letters, digits and spaces in the name." : "The game could not be saved.";
	}
	if (line == "restore" or line.starts_with("restore ") or line == "load" or line.starts_with("load ")) {
		int space = line.find(" ");
		string slot = space < 0 ? choose_slot("Which game do you want to go on with?") : line.substr(space + 1);
		if (slot == "") {
			return "Nothing has been loaded.";
		}
		dictionary@ state = storage.load(slot);
		if (@state == null) {
			return storage.error == SAVE_GAME_NOT_FOUND ? "There is no saved game called " + slot + "." : "That saved game is damaged.";
		}
		story.set_state(state);
		return "Loaded. " + story.describe_room();
	}
	return "";
}

// Plays until the story ends or the player quits.
void play(adventure@ story, string beginning) {
	audio_form f;
	f.create_window("Half Past Five", false, false);
	int command_field = f.create_input_box("What do you do?");
	int story_field = f.create_input_box("The story so far", "", "", 0, true, true);
	int enter_button = f.create_button("Do it", true);
	int quit_button = f.create_button("Save and quit", false, true);
	f.focus_silently(command_field);
	string transcript = beginning;
	f.set_text(story_field, transcript);
	speak(beginning, false);
	while (true) {
		wait(5);
		f.monitor();
		string line = f.get_text(command_field);
		bool enter = f.is_pressed(enter_button);
		if (f.is_pressed(quit_button) or (enter and clean_line(line) == "quit")) {
			speak(save_story(story, "last") ? "Your progress has been saved." : "Your progress could not be saved.");
			return;
		}
		if (!enter) {
			continue;
		}
		string answer = perform_file_command(story, line);
		if (answer == "") {
			answer = story.perform(line);
		}
		f.set_text(command_field, "");
		f.focus_silently(command_field);
		// The whole story can be read again in the second field. Its cursor waits at the latest command.
		int lines = transcript.split("\n").length();
		transcript += "\n> " + line + "\n" + answer;
		f.set_text(story_field, transcript);
		f.set_line(story_field, lines + 1);
		play_cues(story);
		if (story.won) {
			storage.remove("last");
			show_message(answer);
			return;
		}
		speak(answer);
	}
}

// Shows a text until the player presses enter.
void show_message(string text) {
	menu m;
	m.intro_text = text;
	m.focus_first_item = true;
	m.add_item("Continue");
	m.run();
}

void main() {
	if (ARGS.length() > 1 and ARGS[1] == "test") {
		run_tests();
		return;
	}
	show_window("Half Past Five");
	create_sounds();
	@storage = save_game(DIRECTORY_PREFERENCES("NVGT Tutorials", "Half Past Five"));
	while (true) {
		menu m;
		m.intro_text = "Half Past Five. Main menu.";
		m.intro_interrupt = false;
		m.wrap = true;
		if (storage.exists("last")) {
			m.add_item("Continue", "last");
		}
		m.add_item("New story", "new");
		if (storage.list().length() > 0) {
			m.add_item("Load a saved game", "load");
		}
		m.add_item("Instructions", "help");
		m.add_item("Exit", "exit");
		m.run();
		string choice = m.selected_item_id;
		if (choice == "new") {
			adventure story;
			play(story, introduction + "\n" + story.describe_room());
		} else if (choice == "last" or choice == "load") {
			string slot = choice == "last" ? "last" : choose_slot("Which game do you want to go on with?");
			dictionary@ state = slot == "" ? null : storage.load(slot);
			if (@state != null) {
				adventure story;
				story.set_state(state);
				play(story, story.describe_room());
			} else if (slot != "") {
				show_message("This saved game can't be loaded.");
			}
		} else if (choice == "help") {
			show_message("In this game you type what you want to do, such as GO EAST, TAKE LANTERN or OPEN DOOR WITH KEY, and press enter. The answer is read to you. "
				+ "Press tab to get to the story so far, where you can read everything again. Escape saves your progress and leads back here. HELP lists the verbs, and HINT helps when you are stuck.");
		} else {
			break;
		}
	}
}

// Tests. They play the story from beginning to end, without a window.

int failures = 0;

void check(bool passed, string what) {
	if (!passed) {
		failures++;
		println("FAILED: " + what);
	}
}

// Types a command and checks that the answer contains some text.
void expect(adventure@ story, string line, string part) {
	string answer = story.perform(line);
	check(answer.find(part) >= 0, "after \"" + line + "\" came \"" + answer + "\" and not \"" + part + "\"");
}

const string[] solution = {"e", "read notebook", "take all", "n", "take the oil can", "pour oil into lantern", "light lamp", "turn the crank", "get key", "take crank", "s", "w",
	"unlock door with brass key", "north", "take crowbar", "s", "e", "down", "pry the crate open with the crowbar", "take large cogwheel", "u", "w", "n", "up",
	"put cogwheel in clock", "wind clock with crank", "u", "listen", "d", "set the clock to half past five", "push pendulum"};

void run_tests() {
	// Understanding commands.
	command@ c = parse_command("  Put the LARGE cogwheel into the clock! ");
	check(c.verb == "put" and c.object == "large cogwheel" and c.preposition == "in" and c.second == "clock", "a long command is taken apart");
	@c = parse_command("pick up the lamp");
	check(c.verb == "take" and c.object == "lamp", "phrases are replaced");
	@c = parse_command("N");
	check(c.verb == "go" and c.object == "north", "a direction alone is a command");
	check(parse_command("dance").verb == "" and parse_command("").verb == "", "unknown verbs are noticed");
	check(parse_time("5:30") == 330 and parse_time("half past five") == 330 and parse_time("17:30") == 330 and parse_time("five thirty") == 330, "times are understood");
	check(parse_time("9") == 540 and parse_time("12:05") == 5 and parse_time("25:00") == -1 and parse_time("noon") == -1, "more times");

	// The whole story. In addition, the state is saved and loaded after each command.
	adventure story;
	for (uint i = 0; i < solution.length(); i++) {
		check(!story.won, "the story isn't over too early");
		string answer = story.perform(solution[i]);
		println("> " + solution[i] + "\n" + answer);
		string state = story.get_state().serialize();
		adventure copy;
		copy.set_state(deserialize(state));
		check(copy.describe_room() == story.describe_room() and copy.next_hint() == story.next_hint(), "the state is complete after " + solution[i]);
		story = copy;
	}
	check(story.won and story.count_solved() == 8, "the solution leads to the end");

	// Things players do when they don't know the solution.
	adventure other;
	expect(other, "n", "locked");
	expect(other, "open door", "no key");
	expect(other, "take tower", "can't take");
	expect(other, "e", "Clockmaker");
	expect(other, "d", "pitch dark");
	expect(other, "examine crate", "too dark");
	expect(other, "undo", "Clockmaker");
	expect(other, "take lantern", "take the lantern");
	expect(other, "light it", "nothing to light");
	expect(other, "take matches", "take the matches");
	expect(other, "light lantern", "empty");
	expect(other, "again", "empty");
	expect(other, "take sword", "can't see any sword");
	expect(other, "take", "What do you want to take");
	expect(other, "sing", "HELP");

	// The question about two similar things, and the wrong wheel.
	other.here = "cellar";
	other.lantern_lit = true;
	other.get_thing("crowbar").place = "player";
	expect(other, "open crate with matches", "need something");
	expect(other, "open crate", "two cogwheels");
	expect(other, "take cogwheel", "Which one do you mean, the large cogwheel or the small cogwheel?");
	expect(other, "the small one", "take the small cogwheel");
	expect(other, "examine it", "thirty-two");
	other.here = "clock";
	other.get_thing("crank").place = "player";
	expect(other, "push pendulum", "swings twice");
	expect(other, "insert cogwheel into clock", "catches");
	expect(other, "push pendulum", "nothing drives it");
	expect(other, "turn crank", "weights");
	expect(other, "push pendulum", "runs wild");
	expect(other, "put small wheel in clock", "You don't have it");
	other.get_thing("large").place = "player";
	expect(other, "put large wheel in clock", "catches");
	expect(other, "wind", "weights");
	expect(other, "set clock to 4:15", "4:15");
	expect(other, "start clock", "is 4:15 the right time?");

	// Things dropped in the dark are not lost.
	other = adventure();
	other.here = "cellar";
	other.get_thing("lantern").place = "player";
	expect(other, "drop lantern", "put down");
	expect(other, "pick the lamp up", "take the lantern");

	// Nonsense: random words must never cause an error, and never lose a thing.
	random_pcg rng(99);
	string[] vocabulary = {"it", "with", "in", "to", "all", "5:30", "?", "", "the", "north", "n", "up"};
	for (uint i = 0; i < verb_table.length(); i++) {
		vocabulary.extend(verb_table[i].split(" "));
	}
	for (uint i = 0; i < other.things.length(); i++) {
		vocabulary.extend(other.things[i].words);
	}
	int solved = 0;
	for (int i = 0; i < 3000; i++) {
		if (other.won) {
			solved++;
			other = adventure();
		}
		string line;
		int words = rng.range(0, 5);
		for (int j = 0; j < words; j++) {
			line += vocabulary.random(rng) + " ";
		}
		check(other.perform(line) != "", "there is always an answer");
		check(@other.get_room(other.here) != null, "the player is always somewhere");
		for (uint j = 0; j < other.things.length(); j++) {
			thing@ t = other.things[j];
			bool hidden = t.id == "key" ? !other.bucket_up : (t.id == "large" or t.id == "small") and (!other.crate_open or other.wheel_in_clock == t.id);
			check((t.place == "nowhere") == hidden, "nothing gets lost: " + t.name);
		}
	}
	println("3000 random commands, story solved by chance " + solved + " times, " + other.count_solved() + " problems solved in the last one.");

	println(failures == 0 ? "All tests passed." : failures + " checks failed.");
}
```

## 10. Testing a Story

```
nvgt text_adventure.nvgt -- test
```

The test plays the story from beginning to end with the list `solution`. It prints the whole conversation, so you can proofread it at the same time. Whenever you change something, this shows at once whether the story can still be solved. It begins like this:

```
> e
Clockmaker's Shop. A hundred clocks used to tick in here. Since old Marlena fell ill, they have run down one by one. A door leads north into the yard, and stairs go down to the cellar. The square is to the west. You see some matches, a lantern and a notebook here.
```

Then come things that players do when they don't know the solution: going into the dark cellar, lighting an empty lantern, using the wrong wheel. `expect` compares a part of the answer.

At the end, 3000 lines of random words are typed. Hardly any makes sense, such as "ring the crank with in". There must still always be an answer, and nothing may get lost. Such a test finds mistakes that nobody would look for, since nobody would type such a thing on purpose. But players do it by accident.

What no test can tell you is which words people use and where they get stuck. Give the game to somebody, sit beside them, and say nothing. It is hard, but one hour of it helps more than a week of thinking.

## 11. Ideas for Extension

1. **More answers:** Think of ten things a curious player might try, such as ringing the bells or climbing into the well, and write an answer for each. This is what makes a small world feel large.
2. **A person:** Let somebody be in the square, and add "ask baker about clock". Dialogue Trees in the Game Mechanics Cookbook shows another way to talk to people.
3. **Time:** The sun rises after 100 commands. Is that exciting or only annoying? If you do it, tell the player early.
4. **Lists of commands:** "take lamp and go north" could be split at "and" and "then", and carried out one after the other.
5. **A command history:** Let the up arrow bring back the last commands in the input field.
6. **A world in a file:** Write the rooms and things as JSON or TOML. The verbs remain in the program. After that, you can write a second story without touching the first.
7. **Another language:** The tables of verbs and words are a good start for a translation. But word order and articles differ, so expect to change the parser as well.

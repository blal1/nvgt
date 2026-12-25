# Card Game Project: Last Boat Home

This tutorial builds a complete card game against the computer. It needs no sound files: the sounds are generated when the program starts, and the cards are spoken by the screen reader. You should know classes, handles and arrays, and it helps if you have written a small game before, such as Memory Train.

A card game is mostly rules. There is little sound and no movement, but many situations that must be handled correctly: an empty stock, a turn that is lost, a round in which nobody can go on. So the main topic of this page is how to write rules that can be trusted, and how to test them by letting the computer play thousands of rounds alone.

The finished program is also in the folder `extra/samples` of the NVGT source repository, as `card_game.nvgt`.

## 1. The Game

A storm is coming, and there is one free place on the last boat. You play cards for it.

The 44 cards have four suits: shells, gulls, anchors and lamps. Each suit has the numbers 1 to 9 and a storm. In addition, there are four pilots without a suit.

* Both players get seven cards. One card is turned over and begins the pile.
* In your turn, you play a card that has the same suit or the same number as the card on top of the pile.
* If you can't or don't want to, draw a card. If the new card fits, you may play it. Otherwise, the turn is over.
* After a storm, the opponent draws two cards and loses a turn.
* A pilot fits on everything, and you choose the suit to go on with.
* The first player without cards wins the round and gets points for the cards left in the other hand: the number of each card, 15 for a storm and 25 for a pilot.
* The first with 100 points wins the match.

The keys:

* Left and right arrows: look through your cards. Home and end: first and last card
* Tab: jump to the next card that can be played
* Enter: play the card
* D: draw a card, or pass after drawing
* T: the top of the pile. C: number of cards. S: score
* F1: help. Escape: leave the match

### What does the player need to know?

Sighted players see their hand and the pile all the time. Here, the player hears one thing at a time, so think about when each fact is needed:

* **Can I play this card?** That is the question behind each press of an arrow key, so each card is read with the word "playable" if it fits. The name comes first, because an experienced player often recognizes the card from its first word and moves on.
* **Is there anything to play at all?** Tab answers this with one key. Without it, the player would have to go through 15 cards.
* **What has the computer done?** This is said automatically, since it changes what the player can do.
* **How many cards does the computer have?** On request, except for the last card, which is announced.

The hand is always sorted by suit and number. The player can then find a card by its place, and a new card doesn't end up somewhere unexpected.

## 2. The Cards

```NVGT
class card {
	int suit; // An index in suit_names, or -1 for a pilot.
	int rank;

	card(int suit, int rank) {
		this.suit = suit;
		this.rank = rank;
	}

	string name() {
		if (rank == pilot) {
			return "pilot";
		}
		return (rank == storm ? "storm" : "" + rank) + " of " + suit_names[suit];
	}

	// What the card costs a player who still holds it at the end of a round.
	int points() {
		if (rank == pilot) {
			return 25;
		}
		return rank == storm ? 15 : rank;
	}

	// Puts a hand in order: by suit, then by rank, with the pilots at the end.
	int position() {
		return rank == pilot ? 1000 : suit * 100 + rank;
	}
}
```

A card has a suit and a rank. Storms and pilots are ranks beyond 9. This is simpler than a separate class for each kind of card, because most rules only compare numbers.

`position` gives each card a place in the sorted hand. The hundreds are the suit and the rest is the rank, so one comparison of two numbers is enough to sort by both.

The constants have names, such as `storm` and `pilot`. If the program were full of tens and elevens, you would soon forget what they mean, and you couldn't add a rank without searching for all of them.

## 3. The Table

The class `card_table` contains one round of the game with all of its rules. It has a strict limit: it doesn't speak, plays no sound and reads no key. This is what makes it possible to test it, to use it for the computer opponent, and perhaps later for a server in an online game.

```NVGT
// Something that happened at the table. The interface turns these into words and sounds.
enum event_kind { CARD_PLAYED, CARDS_DRAWN, TURN_PASSED, STOCK_SHUFFLED, ROUND_FINISHED }

class table_event {
	event_kind kind;
	int player;
	card@ what; // The card that was played, or the one that was drawn.
	int amount; // How many cards were drawn.

	table_event(event_kind kind, int player, card@ what = null, int amount = 0) {
		this.kind = kind;
		this.player = player;
		@this.what = what;
		this.amount = amount;
	}
}
```

How does the interface find out what happened? Many beginners write `speak` right into the rules. But then the rules can't run without speech any more. Here, the table only writes down events: a card was played, cards were drawn, a turn ended. The interface reads the list, turns it into words and sounds, and empties it. In the tests, nobody reads the list at all.

### Playing a card

```NVGT
// Plays a card of the current player. For a pilot, new_suit is the suit to go on with.
// Returns false if this isn't allowed, and changes nothing.
bool play(int index, int new_suit = -1) {
	if (finished or index < 0 or index >= int(hands[current].length())) {
		return false;
	}
	card@ c = hands[current][index];
	if (!can_play(c) or (c.rank == pilot and (new_suit < 0 or new_suit > 3))) {
		return false;
	}
	hands[current].remove_at(index);
	played.insert_last(c);
	suit = c.rank == pilot ? new_suit : c.suit;
	passes = 0;
	events.insert_last(table_event(CARD_PLAYED, current, c));
	int opponent = 1 - current;
	if (c.rank == storm) {
		draw_cards(opponent, 2);
	}
	if (hands[current].length() == 0) {
		finish(current, hand_points(opponent));
	} else if (c.rank == storm) {
		has_drawn = false; // The opponent loses a turn.
	} else {
		next_turn();
	}
	return true;
}
```

The function first checks everything that could be wrong, and only then changes something. If it returns false, the table is as it was. An interface can therefore simply try a move and say "that doesn't fit" if it fails. It never has to repeat the rules.

The order of the lines in the middle matters. If the last card is a storm, the opponent draws two cards before the points are counted, so finishing with a storm pays off.

After a storm, `current` stays the same: losing a turn means, with two players, that the other one simply plays again. `has_drawn` is reset because a new turn begins.

### Drawing and passing

```NVGT
// The current player takes a card, once per turn. Returns null if that isn't possible.
card@ draw() {
	if (!can_draw()) {
		return null;
	}
	has_drawn = true;
	return draw_cards(current, 1);
}

// Ends a turn without playing. A player who can draw has to do that first.
bool pass() {
	if (finished or can_draw()) {
		return false;
	}
	// Everybody has seen that this player drew and still didn't follow the suit.
	if (has_drawn) {
		lacks[current][suit] = true;
	}
	events.insert_last(table_event(TURN_PASSED, current));
	passes++;
	if (passes >= 2 and stock.length() == 0 and played.length() == 1) {
		// Nobody can play and nothing is left to draw. The better hand wins.
		int difference = hand_points(computer) - hand_points(human);
		if (difference == 0) {
			finish(-1, 0);
		} else {
			finish(difference > 0 ? human : computer, abs(difference));
		}
	} else {
		next_turn();
	}
	return true;
}
```

`pass` refuses if the player could still draw. If the interface had a mistake that let players pass for free, the rules would stop it.

The remarkable part is the condition about `passes`. Suppose all other cards are in the hands of the players, so there is nothing to draw, and neither has a card that fits. Then the round would go on forever. This happens very rarely. You would perhaps play the game a hundred times without noticing it, and one of your players would get stuck. Two passes in a row in this situation end the round, and the better hand wins.

### The stock

```NVGT
// Moves a card from the stock to its place in a hand.
private card@ take_card(int player) {
	if (stock.length() == 0) {
		if (played.length() < 2) {
			return null;
		}
		card@ keep = top;
		played.remove_last();
		stock = played;
		played.resize(0);
		played.insert_last(keep);
		stock.shuffle(dice);
		events.insert_last(table_event(STOCK_SHUFFLED, player));
	}
	card@ c = stock[stock.length() - 1];
	stock.remove_last();
	uint place = 0;
	while (place < hands[player].length() and hands[player][place].position() < c.position()) {
		place++;
	}
	hands[player].insert_at(place, c);
	return c;
}
```

If the stock is empty, the pile is turned over: everything except its top card is shuffled and becomes the new stock. The array `stock` receives a copy of the array `played`. The cards themselves aren't copied, since both arrays contain handles.

`shuffle` gets the random generator of the table as its argument. The tests use this: with the same seed, each run gets the same cards.

## 4. A Match

```NVGT
// A match goes over several rounds.
class card_match {
	int[] scores(2);
	int target;
	int starter = human;

	card_match(int target) {
		this.target = target;
	}

	void add_round(card_table@ t) {
		if (t.winner >= 0) {
			scores[t.winner] += t.points;
		}
		starter = 1 - starter;
	}

	// Returns -1 while the match is going on.
	int winner() {
		for (int player = 0; player < 2; player++) {
			if (scores[player] >= target) {
				return player;
			}
		}
		return -1;
	}
}
```

A match adds up the points of several rounds. The player who begins changes each time, because the one who begins has a small advantage.

## 5. The Computer Opponent

### Playing fair

The computer must not look into the player's hand. You could just promise not to do it, but it is easy to break such a promise by accident, for example when you use a function that needs the whole table. So the function that decides doesn't get the table. It gets an object with only the things a player at a real table would know:

```NVGT
// What one player is allowed to know. The computer decides with nothing but this.
class table_view {
	card@[] hand;
	card@ top;
	int suit;
	int opponent_cards;
	bool can_draw;
	bool[] opponent_lacks(4); // Suits the opponent couldn't follow, as far as anyone could see.
}
```

`opponent_lacks` is something an attentive person would notice as well: if you draw a card and then pass although gulls were asked for, you probably have no gulls. The table sets these marks in `pass` and removes them in `draw_cards`, since a new card may have any suit. They are only a guess. Nobody has to play a card that fits, so a human can hold one back and mislead the computer.

### Deciding

```NVGT
decision@ decide(table_view@ v, bool clever, random_pcg@ dice) {
	decision result;
	int best_value = -1000;
	for (uint i = 0; i < v.hand.length(); i++) {
		card@ c = v.hand[i];
		if (c.rank != pilot and c.suit != v.suit and c.rank != v.top.rank) {
			continue;
		}
		int value = clever ? rate_card(v, c) : dice.range(0, 100);
		if (value > best_value) {
			best_value = value;
			result.index = i;
		}
	}
	if (result.index >= 0 and v.hand[result.index].rank == pilot) {
		result.suit = clever ? best_suit(v) : dice.range(0, 3);
	}
	return result;
}
```

The idea is simple and works for many games: go through all possible moves, give each a number, and take the one with the highest number. The skill is in the number. The beginner uses a random number, so it plays any card that fits. The experienced one uses this function:

```NVGT
// How much the computer would like to play this card.
int rate_card(table_view@ v, card@ c) {
	bool danger = v.opponent_cards <= 2;
	if (c.rank == pilot) {
		return danger or v.hand.length() <= 2 ? 40 : -10; // Better kept for later.
	}
	int value = c.rank == storm ? (danger ? 35 : 12) : c.rank;
	value += 3 * (count_suit(v, c.suit) - 1); // Go on with a suit we have.
	if (v.opponent_lacks[c.suit]) {
		value += 8;
	}
	return value;
}

// The suit in which the computer is strong and the opponent is weak.
int best_suit(table_view@ v) {
	int best = 0;
	int best_value = -1;
	for (int s = 0; s < 4; s++) {
		int value = count_suit(v, s) * 2 + (v.opponent_lacks[s] ? 3 : 0);
		if (value > best_value) {
			best = s;
			best_value = value;
		}
	}
	return best;
}
```

You can read it as advice from one player to another:

* Get rid of high cards first, because they cost the most points if you lose. That is why the rank itself is the starting value.
* Prefer suits of which you have several cards.
* Prefer a suit that the opponent doesn't seem to have.
* Keep pilots for later, but not too long: if either player is close to the end, use them. Storms become more valuable in this case, too.

The exact numbers were found by trying. With the simulation from the last chapter you can change one and see within seconds whether the computer wins more matches.

```NVGT
// Lets the computer do one thing: play a card, draw one, or pass.
void computer_step(card_table@ t, bool clever, random_pcg@ dice) {
	decision@ d = decide(t.view(t.current), clever, dice);
	if (d.index >= 0) {
		t.play(d.index, d.suit);
	} else if (@t.draw() == null) {
		t.pass();
	}
}
```

`computer_step` does only one thing at a time: play, draw or pass. The interface calls it every one and a half seconds, so the player can follow what is happening.

## 6. Statistics

```NVGT
class statistics {
	int matches = 0;
	int matches_won = 0;
	int rounds = 0;
	int rounds_won = 0;
	int best_round = 0; // The most points won in one round.
	int streak = 0; // Matches won in a row, up to now.
	int best_streak = 0;

	void add_round(card_table@ t) {
		rounds++;
		if (t.winner == human) {
			rounds_won++;
			if (t.points > best_round) {
				best_round = t.points;
			}
		}
	}

	void add_match(bool won) {
		matches++;
		streak = won ? streak + 1 : 0;
		if (won) {
			matches_won++;
		}
		if (streak > best_streak) {
			best_streak = streak;
		}
	}

	string describe() {
		if (rounds == 0) {
			return "You haven't finished a round yet.";
		}
		string text = "Rounds: " + rounds_won + " of " + rounds + " won. Best round: " + best_round + " points. ";
		text += "Matches: " + matches_won + " of " + matches + " won";
		if (matches > 0) {
			text += ", which is " + (matches_won * 100 / matches) + " percent";
		}
		return text + ". Matches won in a row: " + streak + ", at best " + best_streak + ".";
	}

	dictionary@ to_dictionary() {
		dictionary d = {{"matches", matches}, {"matches_won", matches_won}, {"rounds", rounds}, {"rounds_won", rounds_won},
			{"best_round", best_round}, {"streak", streak}, {"best_streak", best_streak}};
		return d;
	}

	void from_dictionary(dictionary@ d) {
		d.get("matches", matches);
		d.get("matches_won", matches_won);
		d.get("rounds", rounds);
		d.get("rounds_won", rounds_won);
		d.get("best_round", best_round);
		d.get("streak", streak);
		d.get("best_streak", best_streak);
	}
}
```

The class counts and describes itself, but doesn't touch a file. `to_dictionary` and `from_dictionary` turn it into the form that the include `save_game.nvgt` expects. In `main`, this is all it takes to load it:

```NVGT
	@storage = save_game(DIRECTORY_PREFERENCES("NVGT Tutorials", "Last Boat Home"));
	dictionary@ saved = storage.load("statistics");
	if (@saved != null) {
		stats.from_dictionary(saved);
	}
```

`load` returns null at the first start, when there is no file yet. The include adds a checksum and keeps a backup, so a damaged file doesn't lead to nonsense in the statistics. `DIRECTORY_PREFERENCES` gives a folder in which the game may write, which isn't certain for its own folder.

If a later version counts something new, `d.get` with the new name simply finds nothing in an old file, and the variable keeps its starting value. So old statistics remain usable.

Only finished rounds are counted, and saving happens after each of them. A player who switches off the computer in the middle of a match loses at most one round.

## 7. The Interface

### Events become words

```NVGT
// Plays the sounds of all new events, and returns a text about them.
string tell_events() {
	string text;
	for (uint i = 0; i < table.events.length(); i++) {
		table_event@ e = table.events[i];
		bool you = e.player == human;
		if (e.kind == CARD_PLAYED) {
			text += (you ? "You play " : "The computer plays ") + e.what.name() + ". ";
			if (e.what.rank == pilot) {
				text += "The suit is now " + suit_names[table.suit] + ". ";
			}
			play_again(e.what.rank == storm ? storm_sound : e.what.rank == pilot ? pilot_sound : play_sound);
		} else if (e.kind == CARDS_DRAWN and e.amount > 0) {
			// The computer's cards stay secret.
			if (you and e.amount == 1) {
				text += "You draw " + e.what.name() + ". ";
			} else {
				text += (you ? "You draw " : "The computer draws ") + count_cards(e.amount) + ". ";
			}
			play_again(draw_sound);
		} else if (e.kind == TURN_PASSED) {
			text += you ? "You pass. " : "The computer passes. ";
		} else if (e.kind == STOCK_SHUFFLED) {
			text += "The played cards are shuffled. ";
		}
	}
	table.events.resize(0);
	int left = table.hands[computer].length();
	if (left == 1 and !table.finished) {
		text += "The computer has one card left! ";
	}
	return text;
}
```

The function collects one text for all events instead of calling `speak` for each. Otherwise, the second message would interrupt the first. If the computer plays a storm, for example, there are two events, and the player hears "The computer plays storm of gulls. You draw 2 cards."

When you draw one card, you hear its name. When the computer draws, you only hear how many. Secrets like this are easily given away in an audio game, so check each text for what it reveals.

### The player's hand

```NVGT
void speak_card() {
	card@[]@ hand = table.hands[human];
	if (hand.length() == 0) {
		return;
	}
	cursor = clamp(cursor, 0, hand.length() - 1);
	string text = hand[cursor].name();
	if (table.can_play(hand[cursor])) {
		text += ", playable";
	}
	speak(text + ", " + (cursor + 1) + " of " + hand.length());
}

// Moves to the next card that can be played.
void find_playable() {
	card@[]@ hand = table.hands[human];
	for (uint i = 1; i <= hand.length(); i++) {
		int index = (cursor + i) % hand.length();
		if (table.can_play(hand[index])) {
			cursor = index;
			speak_card();
			return;
		}
	}
	play_again(refuse_sound);
	speak("Nothing in your hand can be played. " + (table.can_draw() ? "Press D to draw." : "Press D to pass."));
}
```

`cursor` can point beyond the end after a card has been played, so `speak_card` first brings it back into the valid range. The position, such as "3 of 8", comes at the end of the text, where it can be cut off by the next key press.

`find_playable` begins with the card after the current one and goes around once. The operator `%` leads from the last card back to the first.

### Playing and drawing

```NVGT
void play_selected() {
	card@[]@ hand = table.hands[human];
	cursor = clamp(cursor, 0, hand.length() - 1);
	card@ c = hand[cursor];
	int new_suit = -1;
	if (c.rank == pilot) {
		new_suit = choose_suit();
		if (new_suit < 0) {
			speak_card();
			return;
		}
	}
	if (!table.play(cursor, new_suit)) {
		play_again(refuse_sound);
		speak(c.name() + " doesn't fit. On the pile is " + describe_top() + ".");
		return;
	}
	after_player_action();
}

void draw_or_pass() {
	card@ c = table.draw();
	if (@c == null) {
		table.pass();
	} else {
		cursor = table.hands[human].find_by_ref(c);
		if (!table.can_play(c)) {
			// A drawn card that doesn't fit ends the turn, unless there was something to play before.
			bool other = false;
			for (uint i = 0; i < table.hands[human].length(); i++) {
				other = other or table.can_play(table.hands[human][i]);
			}
			if (!other) {
				table.pass();
			}
		}
	}
	after_player_action();
}
```

A pilot needs one more decision, for which a small menu opens. If the player presses escape in it, nothing has been played yet, and they can choose another card.

`draw_or_pass` saves the player a key: if the drawn card doesn't fit and nothing else does either, passing is the only thing left, and the program does it. But it doesn't do so if there was another card to play. The player may have forgotten it, or may want to keep it secret, and this decision isn't ours.

### Whose turn is it?

```NVGT
// Returns false if the player pressed escape.
bool play_one_round() {
	@table = card_table(dice, match_state.starter);
	table.events.resize(0);
	cursor = 0;
	play_again(deal_sound);
	speak("New round. On the pile is " + describe_top() + ". " + (table.current == human ? "You begin." : "The computer begins."), false);
	timer thinking;
	while (!table.finished) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return false;
		}
		read_keys();
		if (table.finished or table.current == human) {
			thinking.restart();
		} else if (thinking.elapsed >= 1500) {
			thinking.restart();
			computer_step(table, clever_computer, dice);
			string text = tell_events();
			if (!table.finished and table.current == human) {
				text += "Your turn.";
			}
			speak(text, false); // Let the previous message finish.
		}
	}
	return true;
}
```

There is only one loop, and it runs during the computer's turn as well. The player can look through the hand while the computer is thinking, which is the most natural time to do so. The timer `thinking` is restarted as long as the player is at turn, so the computer always waits for one and a half seconds before it acts.

`speak(text, false)` doesn't interrupt. If the player has just played a storm, they hear this message to its end before the next one begins.

## 8. The Complete Program

Save this as `card_game.nvgt`. No other files are needed.

```NVGT
// Last Boat Home, a card game against the computer. It needs no sound files.
// The manual explains this program step by step in the page Card Game Project.
// To test the rules without a window: nvgt card_game.nvgt -- test
#include "menu.nvgt" // Also provides speak().
#include "save_game.nvgt"

// The rules. Nothing in this part speaks, plays sounds or reads keys.

const string[] suit_names = {"shells", "gulls", "anchors", "lamps"};
const int storm = 10; // Ranks 1 to 9 are ordinary cards.
const int pilot = 11;
const int hand_size = 7;
const int human = 0; // The numbers of the two players.
const int computer = 1;

class card {
	int suit; // An index in suit_names, or -1 for a pilot.
	int rank;

	card(int suit, int rank) {
		this.suit = suit;
		this.rank = rank;
	}

	string name() {
		if (rank == pilot) {
			return "pilot";
		}
		return (rank == storm ? "storm" : "" + rank) + " of " + suit_names[suit];
	}

	// What the card costs a player who still holds it at the end of a round.
	int points() {
		if (rank == pilot) {
			return 25;
		}
		return rank == storm ? 15 : rank;
	}

	// Puts a hand in order: by suit, then by rank, with the pilots at the end.
	int position() {
		return rank == pilot ? 1000 : suit * 100 + rank;
	}
}

// Something that happened at the table. The interface turns these into words and sounds.
enum event_kind { CARD_PLAYED, CARDS_DRAWN, TURN_PASSED, STOCK_SHUFFLED, ROUND_FINISHED }

class table_event {
	event_kind kind;
	int player;
	card@ what; // The card that was played, or the one that was drawn.
	int amount; // How many cards were drawn.

	table_event(event_kind kind, int player, card@ what = null, int amount = 0) {
		this.kind = kind;
		this.player = player;
		@this.what = what;
		this.amount = amount;
	}
}

// What one player is allowed to know. The computer decides with nothing but this.
class table_view {
	card@[] hand;
	card@ top;
	int suit;
	int opponent_cards;
	bool can_draw;
	bool[] opponent_lacks(4); // Suits the opponent couldn't follow, as far as anyone could see.
}

// One round of the game.
class card_table {
	card@[][] hands(2);
	card@[] stock; // The cards to draw from. The last one is on top.
	card@[] played; // The pile of played cards. The last one is on top.
	int suit; // The suit that has to be followed.
	int current; // Whose turn it is.
	bool has_drawn; // Whether that player has already drawn a card in this turn.
	bool finished = false;
	int winner = -1; // -1 if nobody won.
	int points = 0; // What the winner gets.
	table_event@[] events; // The interface empties this list when it has read it.
	private int passes = 0; // How many turns in a row ended without a card.
	private bool[][] lacks(2);
	private random_pcg@ dice;

	card_table(random_pcg@ dice, int starter) {
		@this.dice = dice;
		current = starter;
		for (int s = 0; s < 4; s++) {
			for (int rank = 1; rank <= storm; rank++) {
				stock.insert_last(card(s, rank));
			}
			stock.insert_last(card(-1, pilot));
		}
		stock.shuffle(dice);
		for (int player = 0; player < 2; player++) {
			lacks[player].resize(4);
			for (int i = 0; i < hand_size; i++) {
				take_card(player);
			}
		}
		// The round begins with an ordinary card.
		int first = stock.length() - 1;
		while (stock[first].rank >= storm) {
			first--;
		}
		played.insert_last(stock[first]);
		stock.remove_at(first);
		suit = top.suit;
	}

	card@ top {
		get { return played[played.length() - 1]; }
	}

	bool can_play(card@ c) {
		return c.rank == pilot or c.suit == suit or c.rank == top.rank;
	}

	bool can_draw() {
		// If the stock is empty, all played cards except the top one can be shuffled.
		return !finished and !has_drawn and (stock.length() > 0 or played.length() > 1);
	}

	// Plays a card of the current player. For a pilot, new_suit is the suit to go on with.
	// Returns false if this isn't allowed, and changes nothing.
	bool play(int index, int new_suit = -1) {
		if (finished or index < 0 or index >= int(hands[current].length())) {
			return false;
		}
		card@ c = hands[current][index];
		if (!can_play(c) or (c.rank == pilot and (new_suit < 0 or new_suit > 3))) {
			return false;
		}
		hands[current].remove_at(index);
		played.insert_last(c);
		suit = c.rank == pilot ? new_suit : c.suit;
		passes = 0;
		events.insert_last(table_event(CARD_PLAYED, current, c));
		int opponent = 1 - current;
		if (c.rank == storm) {
			draw_cards(opponent, 2);
		}
		if (hands[current].length() == 0) {
			finish(current, hand_points(opponent));
		} else if (c.rank == storm) {
			has_drawn = false; // The opponent loses a turn.
		} else {
			next_turn();
		}
		return true;
	}

	// The current player takes a card, once per turn. Returns null if that isn't possible.
	card@ draw() {
		if (!can_draw()) {
			return null;
		}
		has_drawn = true;
		return draw_cards(current, 1);
	}

	// Ends a turn without playing. A player who can draw has to do that first.
	bool pass() {
		if (finished or can_draw()) {
			return false;
		}
		// Everybody has seen that this player drew and still didn't follow the suit.
		if (has_drawn) {
			lacks[current][suit] = true;
		}
		events.insert_last(table_event(TURN_PASSED, current));
		passes++;
		if (passes >= 2 and stock.length() == 0 and played.length() == 1) {
			// Nobody can play and nothing is left to draw. The better hand wins.
			int difference = hand_points(computer) - hand_points(human);
			if (difference == 0) {
				finish(-1, 0);
			} else {
				finish(difference > 0 ? human : computer, abs(difference));
			}
		} else {
			next_turn();
		}
		return true;
	}

	int hand_points(int player) {
		int sum = 0;
		for (uint i = 0; i < hands[player].length(); i++) {
			sum += hands[player][i].points();
		}
		return sum;
	}

	table_view@ view(int player) {
		table_view v;
		v.hand = hands[player];
		@v.top = top;
		v.suit = suit;
		v.opponent_cards = hands[1 - player].length();
		v.can_draw = can_draw();
		v.opponent_lacks = lacks[1 - player];
		return v;
	}

	private void next_turn() {
		current = 1 - current;
		has_drawn = false;
	}

	private void finish(int winner, int points) {
		finished = true;
		this.winner = winner;
		this.points = points;
		events.insert_last(table_event(ROUND_FINISHED, winner, null, points));
	}

	// Draws up to the given number of cards and returns the last one.
	private card@ draw_cards(int player, int amount) {
		card@ last;
		int drawn = 0;
		while (drawn < amount) {
			card@ c = take_card(player);
			if (@c == null) {
				break;
			}
			@last = c;
			drawn++;
		}
		for (int s = 0; s < 4; s++) {
			lacks[player][s] = false; // The new card could be of any suit.
		}
		events.insert_last(table_event(CARDS_DRAWN, player, last, drawn));
		return last;
	}

	// Moves a card from the stock to its place in a hand.
	private card@ take_card(int player) {
		if (stock.length() == 0) {
			if (played.length() < 2) {
				return null;
			}
			card@ keep = top;
			played.remove_last();
			stock = played;
			played.resize(0);
			played.insert_last(keep);
			stock.shuffle(dice);
			events.insert_last(table_event(STOCK_SHUFFLED, player));
		}
		card@ c = stock[stock.length() - 1];
		stock.remove_last();
		uint place = 0;
		while (place < hands[player].length() and hands[player][place].position() < c.position()) {
			place++;
		}
		hands[player].insert_at(place, c);
		return c;
	}
}

// A match goes over several rounds.
class card_match {
	int[] scores(2);
	int target;
	int starter = human;

	card_match(int target) {
		this.target = target;
	}

	void add_round(card_table@ t) {
		if (t.winner >= 0) {
			scores[t.winner] += t.points;
		}
		starter = 1 - starter;
	}

	// Returns -1 while the match is going on.
	int winner() {
		for (int player = 0; player < 2; player++) {
			if (scores[player] >= target) {
				return player;
			}
		}
		return -1;
	}
}

// The computer opponent.

class decision {
	int index = -1; // The card to play, or -1 to draw or pass.
	int suit = -1; // The new suit if the card is a pilot.
}

int count_suit(table_view@ v, int suit) {
	int count = 0;
	for (uint i = 0; i < v.hand.length(); i++) {
		if (v.hand[i].suit == suit) {
			count++;
		}
	}
	return count;
}

// The suit in which the computer is strong and the opponent is weak.
int best_suit(table_view@ v) {
	int best = 0;
	int best_value = -1;
	for (int s = 0; s < 4; s++) {
		int value = count_suit(v, s) * 2 + (v.opponent_lacks[s] ? 3 : 0);
		if (value > best_value) {
			best = s;
			best_value = value;
		}
	}
	return best;
}

// How much the computer would like to play this card.
int rate_card(table_view@ v, card@ c) {
	bool danger = v.opponent_cards <= 2;
	if (c.rank == pilot) {
		return danger or v.hand.length() <= 2 ? 40 : -10; // Better kept for later.
	}
	int value = c.rank == storm ? (danger ? 35 : 12) : c.rank;
	value += 3 * (count_suit(v, c.suit) - 1); // Go on with a suit we have.
	if (v.opponent_lacks[c.suit]) {
		value += 8;
	}
	return value;
}

decision@ decide(table_view@ v, bool clever, random_pcg@ dice) {
	decision result;
	int best_value = -1000;
	for (uint i = 0; i < v.hand.length(); i++) {
		card@ c = v.hand[i];
		if (c.rank != pilot and c.suit != v.suit and c.rank != v.top.rank) {
			continue;
		}
		int value = clever ? rate_card(v, c) : dice.range(0, 100);
		if (value > best_value) {
			best_value = value;
			result.index = i;
		}
	}
	if (result.index >= 0 and v.hand[result.index].rank == pilot) {
		result.suit = clever ? best_suit(v) : dice.range(0, 3);
	}
	return result;
}

// Lets the computer do one thing: play a card, draw one, or pass.
void computer_step(card_table@ t, bool clever, random_pcg@ dice) {
	decision@ d = decide(t.view(t.current), clever, dice);
	if (d.index >= 0) {
		t.play(d.index, d.suit);
	} else if (@t.draw() == null) {
		t.pass();
	}
}

// Statistics.

class statistics {
	int matches = 0;
	int matches_won = 0;
	int rounds = 0;
	int rounds_won = 0;
	int best_round = 0; // The most points won in one round.
	int streak = 0; // Matches won in a row, up to now.
	int best_streak = 0;

	void add_round(card_table@ t) {
		rounds++;
		if (t.winner == human) {
			rounds_won++;
			if (t.points > best_round) {
				best_round = t.points;
			}
		}
	}

	void add_match(bool won) {
		matches++;
		streak = won ? streak + 1 : 0;
		if (won) {
			matches_won++;
		}
		if (streak > best_streak) {
			best_streak = streak;
		}
	}

	string describe() {
		if (rounds == 0) {
			return "You haven't finished a round yet.";
		}
		string text = "Rounds: " + rounds_won + " of " + rounds + " won. Best round: " + best_round + " points. ";
		text += "Matches: " + matches_won + " of " + matches + " won";
		if (matches > 0) {
			text += ", which is " + (matches_won * 100 / matches) + " percent";
		}
		return text + ". Matches won in a row: " + streak + ", at best " + best_streak + ".";
	}

	dictionary@ to_dictionary() {
		dictionary d = {{"matches", matches}, {"matches_won", matches_won}, {"rounds", rounds}, {"rounds_won", rounds_won},
			{"best_round", best_round}, {"streak", streak}, {"best_streak", best_streak}};
		return d;
	}

	void from_dictionary(dictionary@ d) {
		d.get("matches", matches);
		d.get("matches_won", matches_won);
		d.get("rounds", rounds);
		d.get("rounds_won", rounds_won);
		d.get("best_round", best_round);
		d.get("streak", streak);
		d.get("best_streak", best_streak);
	}
}

// The interface. Everything from here on needs a window.

card_table@ table;
card_match@ match_state;
statistics stats;
save_game@ storage;
random_pcg dice;
bool clever_computer = true;
int cursor = 0; // The card the player is looking at.
sound@ deal_sound, play_sound, draw_sound, storm_sound, pilot_sound, refuse_sound, won_sound, lost_sound;

// Writes short notes that follow each other, given as frequencies.
sound@ create_sound(double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.set_edge_fades(2, length / 2);
	for (uint i = 0; i < frequencies.length(); i++) {
		synth.freq_ms(frequencies[i], length);
		synth.rest_ms(length);
	}
	return synth.write_wave_sound();
}

void create_sounds() {
	@deal_sound = create_sound({500, 560, 500, 560, 500, 560}, 45, 4, -14);
	@play_sound = create_sound({330, 220}, 40, 4, -8);
	@draw_sound = create_sound({600, 750}, 35, 4, -12);
	@storm_sound = create_sound({180, 140, 200, 110, 90}, 90, 1, -12);
	@pilot_sound = create_sound({523, 784, 1047}, 80, 3, -8);
	@refuse_sound = create_sound({130, 110}, 80, 2, -16);
	@won_sound = create_sound({523, 659, 784, 1047}, 130, 4, -6);
	@lost_sound = create_sound({392, 330, 262, 196}, 180, 4, -6);
}

void play_again(sound@ s) {
	if (@s == null) {
		return; // The computer has no sound device, for example.
	}
	s.stop();
	s.play();
}

string count_cards(int amount) {
	return amount + (amount == 1 ? " card" : " cards");
}

string describe_top() {
	string text = table.top.name();
	if (table.top.rank == pilot) {
		text += ", continue with " + suit_names[table.suit];
	}
	return text;
}

// Plays the sounds of all new events, and returns a text about them.
string tell_events() {
	string text;
	for (uint i = 0; i < table.events.length(); i++) {
		table_event@ e = table.events[i];
		bool you = e.player == human;
		if (e.kind == CARD_PLAYED) {
			text += (you ? "You play " : "The computer plays ") + e.what.name() + ". ";
			if (e.what.rank == pilot) {
				text += "The suit is now " + suit_names[table.suit] + ". ";
			}
			play_again(e.what.rank == storm ? storm_sound : e.what.rank == pilot ? pilot_sound : play_sound);
		} else if (e.kind == CARDS_DRAWN and e.amount > 0) {
			// The computer's cards stay secret.
			if (you and e.amount == 1) {
				text += "You draw " + e.what.name() + ". ";
			} else {
				text += (you ? "You draw " : "The computer draws ") + count_cards(e.amount) + ". ";
			}
			play_again(draw_sound);
		} else if (e.kind == TURN_PASSED) {
			text += you ? "You pass. " : "The computer passes. ";
		} else if (e.kind == STOCK_SHUFFLED) {
			text += "The played cards are shuffled. ";
		}
	}
	table.events.resize(0);
	int left = table.hands[computer].length();
	if (left == 1 and !table.finished) {
		text += "The computer has one card left! ";
	}
	return text;
}

void speak_card() {
	card@[]@ hand = table.hands[human];
	if (hand.length() == 0) {
		return;
	}
	cursor = clamp(cursor, 0, hand.length() - 1);
	string text = hand[cursor].name();
	if (table.can_play(hand[cursor])) {
		text += ", playable";
	}
	speak(text + ", " + (cursor + 1) + " of " + hand.length());
}

// Moves to the next card that can be played.
void find_playable() {
	card@[]@ hand = table.hands[human];
	for (uint i = 1; i <= hand.length(); i++) {
		int index = (cursor + i) % hand.length();
		if (table.can_play(hand[index])) {
			cursor = index;
			speak_card();
			return;
		}
	}
	play_again(refuse_sound);
	speak("Nothing in your hand can be played. " + (table.can_draw() ? "Press D to draw." : "Press D to pass."));
}

// Asks for the suit after a pilot. Returns -1 if the player changes their mind.
int choose_suit() {
	menu m;
	m.intro_text = "Which suit?";
	m.wrap = true;
	for (uint i = 0; i < suit_names.length(); i++) {
		m.add_item(suit_names[i]);
	}
	return m.run();
}

void play_selected() {
	card@[]@ hand = table.hands[human];
	cursor = clamp(cursor, 0, hand.length() - 1);
	card@ c = hand[cursor];
	int new_suit = -1;
	if (c.rank == pilot) {
		new_suit = choose_suit();
		if (new_suit < 0) {
			speak_card();
			return;
		}
	}
	if (!table.play(cursor, new_suit)) {
		play_again(refuse_sound);
		speak(c.name() + " doesn't fit. On the pile is " + describe_top() + ".");
		return;
	}
	after_player_action();
}

void draw_or_pass() {
	card@ c = table.draw();
	if (@c == null) {
		table.pass();
	} else {
		cursor = table.hands[human].find_by_ref(c);
		if (!table.can_play(c)) {
			// A drawn card that doesn't fit ends the turn, unless there was something to play before.
			bool other = false;
			for (uint i = 0; i < table.hands[human].length(); i++) {
				other = other or table.can_play(table.hands[human][i]);
			}
			if (!other) {
				table.pass();
			}
		}
	}
	after_player_action();
}

void after_player_action() {
	string text = tell_events();
	if (!table.finished and table.current == human) {
		text += "It is still your turn.";
	}
	speak(text);
}

void read_keys() {
	int count = table.hands[human].length();
	if (key_repeating(KEY_LEFT)) {
		cursor = cursor > 0 ? cursor - 1 : count - 1;
		speak_card();
	}
	if (key_repeating(KEY_RIGHT)) {
		cursor = cursor < count - 1 ? cursor + 1 : 0;
		speak_card();
	}
	if (key_pressed(KEY_HOME)) {
		cursor = 0;
		speak_card();
	}
	if (key_pressed(KEY_END)) {
		cursor = count - 1;
		speak_card();
	}
	if (key_pressed(KEY_TAB)) {
		find_playable();
	}
	if (key_pressed(KEY_T)) {
		speak(describe_top());
	}
	if (key_pressed(KEY_C)) {
		speak("You have " + count_cards(count) + ", the computer has " + count_cards(table.hands[computer].length()) + ".");
	}
	if (key_pressed(KEY_S)) {
		speak("You " + match_state.scores[human] + ", computer " + match_state.scores[computer] + ". The match goes to " + match_state.target + ".");
	}
	if (key_pressed(KEY_F1)) {
		speak("Left and right arrows look through your cards, and tab jumps to the next one you can play. Enter plays a card. "
			+ "D draws a card, or passes if you have already drawn. T reads the top of the pile, C counts the cards, S tells the score. Escape ends the match.");
	}
	bool enter = key_pressed(KEY_RETURN) or key_pressed(KEY_NUMPAD_ENTER);
	bool draw = key_pressed(KEY_D);
	if (enter or draw) {
		if (table.current != human) {
			speak("Wait, the computer is thinking.");
		} else if (enter) {
			play_selected();
		} else {
			draw_or_pass();
		}
	}
}

// Returns false if the player pressed escape.
bool play_one_round() {
	@table = card_table(dice, match_state.starter);
	table.events.resize(0);
	cursor = 0;
	play_again(deal_sound);
	speak("New round. On the pile is " + describe_top() + ". " + (table.current == human ? "You begin." : "The computer begins."), false);
	timer thinking;
	while (!table.finished) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) {
			return false;
		}
		read_keys();
		if (table.finished or table.current == human) {
			thinking.restart();
		} else if (thinking.elapsed >= 1500) {
			thinking.restart();
			computer_step(table, clever_computer, dice);
			string text = tell_events();
			if (!table.finished and table.current == human) {
				text += "Your turn.";
			}
			speak(text, false); // Let the previous message finish.
		}
	}
	return true;
}

void play_match() {
	@match_state = card_match(100);
	while (match_state.winner() < 0) {
		if (!play_one_round()) {
			speak("You leave the table.");
			return; // A match that isn't finished doesn't count.
		}
		match_state.add_round(table);
		stats.add_round(table);
		string text = "The round is a draw. ";
		if (table.winner == human) {
			play_again(won_sound);
			text = "You win the round and get " + table.points + " points. ";
		} else if (table.winner == computer) {
			play_again(lost_sound);
			text = "The computer wins the round and gets " + table.points + " points. ";
		}
		text += "You have " + match_state.scores[human] + ", the computer has " + match_state.scores[computer] + ". ";
		if (match_state.winner() >= 0) {
			bool won = match_state.winner() == human;
			stats.add_match(won);
			text += won ? "You have won the match! You are on the last boat home." : "The computer has won the match, and the boat leaves without you.";
		}
		if (!storage.save("statistics", stats.to_dictionary())) {
			text += " The statistics could not be saved.";
		}
		show_message(text);
	}
}

// Shows a text until the player presses enter.
void show_message(string text) {
	menu m;
	m.intro_text = text;
	m.intro_interrupt = false;
	m.focus_first_item = true;
	m.add_item("Continue");
	m.run();
}

const string instructions = "You and the computer each hold seven cards. Whoever gets rid of theirs first wins the round. "
	+ "A card fits if it has the suit or the number of the card on the pile. The suits are shells, gulls, anchors and lamps. "
	+ "If nothing fits, draw a card. If that doesn't fit either, your turn is over. "
	+ "After a storm, your opponent draws two cards and loses a turn. A pilot fits on everything, and you choose the next suit. "
	+ "The winner of a round gets the points of the cards left in the other hand: the number of a card, 15 for a storm, 25 for a pilot. "
	+ "The first with 100 points wins the match. During the game, F1 reads out the keys.";

void main() {
	if (ARGS.length() > 1 and ARGS[1] == "test") {
		run_tests();
		return;
	}
	show_window("Last Boat Home");
	create_sounds();
	@storage = save_game(DIRECTORY_PREFERENCES("NVGT Tutorials", "Last Boat Home"));
	dictionary@ saved = storage.load("statistics");
	if (@saved != null) {
		stats.from_dictionary(saved);
	}
	speak("Welcome to Last Boat Home.");
	while (true) {
		menu m;
		m.intro_text = "Main menu";
		m.intro_interrupt = false;
		m.wrap = true;
		m.add_item("Play against the experienced computer", "clever");
		m.add_item("Play against the beginner", "simple");
		m.add_item("Statistics", "statistics");
		m.add_item("How to play", "help");
		m.add_item("Exit", "exit");
		m.run();
		string choice = m.selected_item_id;
		if (choice == "clever" or choice == "simple") {
			clever_computer = choice == "clever";
			play_match();
		} else if (choice == "statistics") {
			show_message(stats.describe());
		} else if (choice == "help") {
			show_message(instructions);
		} else {
			break;
		}
	}
}

// Tests. They play whole games without a window and without a sound.

int failures = 0;

void check(bool passed, string what) {
	if (!passed) {
		failures++;
		println("FAILED: " + what);
	}
}

int count_all_cards(card_table@ t) {
	return t.hands[0].length() + t.hands[1].length() + t.stock.length() + t.played.length();
}

void run_tests() {
	random_pcg rng(12345); // The same numbers in every run, so that a failure can be repeated.

	// A few rules, one by one.
	card_table t(rng, human);
	check(count_all_cards(t) == 44, "there are 44 cards");
	check(t.top.rank < storm, "the first card is an ordinary one");
	t.hands[human] = {card(0, 5), card(1, 7), card(2, storm), card(-1, pilot)};
	t.hands[computer] = {card(3, 2), card(3, 9)};
	t.played = {card(0, 7)};
	t.suit = 0;
	check(t.can_play(t.hands[human][0]), "the same suit fits");
	check(t.can_play(t.hands[human][1]), "the same number fits");
	check(!t.can_play(t.hands[human][2]), "a storm of another suit doesn't fit");
	check(!t.play(3), "a pilot needs a suit");
	check(t.play(3, 2) and t.suit == 2 and t.current == computer, "a pilot changes the suit");
	check(!t.pass(), "nobody can pass before drawing");
	t.current = human;
	check(t.play(2) and t.current == human, "after a storm it is the same player's turn");
	check(t.hands[computer].length() == 4, "after a storm the opponent has two more cards");

	// Nothing left to draw, and nobody can play: the better hand wins.
	card_table b(rng, human);
	b.stock.resize(0);
	b.played = {card(0, 7)};
	b.suit = 0;
	b.hands[human] = {card(1, 3)};
	b.hands[computer] = {card(2, 9), card(3, 2)};
	check(b.pass() and !b.finished and b.pass() and b.finished, "a blocked round ends after two passes");
	check(b.winner == human and b.points == 8, "the difference counts in a blocked round");
	check(!b.play(0) and @b.draw() == null, "nothing more happens after the end");

	// Whole matches: the experienced computer sits in the player's place, the beginner opposite.
	int[] wins(2);
	int rounds = 0, draws = 0, longest = 0;
	for (int i = 0; i < 500; i++) {
		card_match m(100);
		while (m.winner() < 0) {
			card_table game(rng, m.starter);
			int steps = 0;
			while (!game.finished and steps < 2000) {
				computer_step(game, game.current == human, rng);
				steps++;
				check(count_all_cards(game) == 44, "no card gets lost");
			}
			check(game.finished, "every round comes to an end");
			longest = steps > longest ? steps : longest;
			rounds++;
			if (game.winner < 0) {
				draws++;
			} else {
				check(game.points == game.hand_points(1 - game.winner) - game.hand_points(game.winner), "the points are right");
			}
			m.add_round(game);
		}
		wins[m.winner()]++;
	}
	println(rounds + " rounds, " + draws + " of them drawn, the longest with " + longest + " steps.");
	println("The experienced computer won " + wins[0] + " matches, the beginner " + wins[1] + ".");
	check(wins[0] > wins[1], "the experienced computer is better than the beginner");

	// The statistics survive being saved.
	statistics before, after;
	before.add_match(true);
	before.add_match(true);
	before.add_match(false);
	after.from_dictionary(deserialize(before.to_dictionary().serialize()));
	check(after.matches == 3 and after.matches_won == 2 and after.best_streak == 2 and after.streak == 0, "statistics are saved completely");

	println(failures == 0 ? "All tests passed." : failures + " checks failed.");
}
```

## 9. Testing the Rules

A command after `--` is passed on to the script, so this runs the tests instead of the game:

```
nvgt card_game.nvgt -- test
```

First, a few rules are checked one by one. For that, the test sets up a table with exactly the cards it needs. The blocked round from chapter 3 is one of these cases, because waiting for it to happen by chance would take too long.

Then the computer plays 500 matches against itself, experienced against beginner. After each step, all cards are counted. If a rule lost or duplicated a card, the number wouldn't be 44 any more, and the test would say so. It also checks that each round ends and that the points are right. With the seed used here, the result is:

```
3659 rounds, 0 of them drawn, the longest with 247 steps.
The experienced computer won 415 matches, the beginner 85.
All tests passed.
```

Your own changes will lead to other numbers. What matters is that the experienced computer remains clearly better, but that the beginner still wins sometimes. In a game with luck, nobody should always win.

The tests can't tell whether the game is pleasant to play. Are the messages too long? Is one and a half seconds the right time? For that you need people, see From Idea to Release.

## 10. Ideas for Extension

1. **A third level:** Mix the two opponents. A computer that takes the best card in seven of ten cases and any card otherwise is a good opponent for most people.
2. **A match that can be continued:** Save the match when the player leaves it. All values of `card_table` have to go into a dictionary, including the cards, for which two numbers each are enough.
3. **More players:** Replace `1 - current` with the next of several players. A storm then hits the next player, and it is good to give each one a voice or a position in the stereo field.
4. **A new card:** Add a rank "fog", after which the opponent has to play without knowing the top card. Which parts need a change? If it is only the rules and the texts, the division between them works.
5. **Sorting by the player:** Some prefer their hand sorted by number instead of suit. Add a key for it.
6. **Sounds of your own:** Replace the generated sounds with recordings of real cards. Making Sounds Without Files shows how to improve the generated ones.

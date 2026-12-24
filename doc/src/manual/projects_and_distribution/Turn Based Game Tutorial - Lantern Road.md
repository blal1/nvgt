# Turn Based Game Tutorial: Lantern Road

Not every game has to be fast. In a turn based game, the world waits until the player has decided. This tutorial builds a small role playing game which is played entirely with menus, and which can be saved and continued. You should know the language and have used `menu.nvgt` before, for example in the tutorial Memory Train.

## 1. The Game

A traveler walks along a road at night, carrying a lantern. The road has ten stages. On each stage there is a camp, where the player can spend coins, and after it a fight against a monster. The Night Warden is waiting at the end.

Turn based games live from interesting decisions. If one choice is always the best, the player will soon press Enter without listening. So before writing any code, we should ask where the decisions are.

**In a fight**, the enemy shows what it is going to do before the player chooses. There are three possibilities:

* It attacks normally.
* It prepares a heavy blow, which does twice the damage.
* It rests and does nothing.

The player can then:

* **Attack.** This does the most damage over time, but the enemy's plan is carried out.
* **Guard.** Only a quarter of the damage gets through, and the player strikes back with half their strength. Against a heavy blow this is excellent. Against a resting enemy it is a wasted turn.
* **Raise the lantern.** The enemy's plan is cancelled, and it takes damage. This is always good, but it uses oil.
* **Drink a potion.** It restores 20 health, but the enemy acts as well.

**In a camp**, everything costs coins: resting, potions, oil, and training, which increases strength for good. There are never enough coins for everything. Spend them on training, and you may arrive at the next fight wounded.

### Sounds

Only a few short sounds are needed, to underline what the text says. Save this script as `make_sounds.nvgt` in a new folder, and run it once:

```NVGT
// Writes the placeholder sounds for Lantern Road into the current folder.
// A sound consists of short notes, given as frequencies, that follow each other. 0 is a pause.
void write(string filename, double[]@ frequencies, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume;
	synth.allow_silent_output = true;
	synth.set_edge_fades(3, length / 3);
	for (uint i = 0; i < frequencies.length(); i++) {
		if (frequencies[i] > 0) {
			synth.freq_ms(frequencies[i], length);
		}
		synth.rest_ms(length);
	}
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	write("hit.wav", {300, 200}, 60, 1, -8);
	write("hurt.wav", {180, 120, 90}, 80, 2, -8);
	write("guard.wav", {600, 500}, 50, 2, -12);
	write("lantern.wav", {784, 988, 1175, 1568}, 80, 3, -8);
	write("drink.wav", {300, 350, 420, 500}, 70, 4, -8);
	write("coins.wav", {1319, 1568, 1319}, 50, 3, -10);
	write("won.wav", {523, 659, 784, 1047}, 130, 4, -6);
	write("lost.wav", {392, 330, 262, 196}, 220, 4, -6);
	alert("Done", "The sounds are ready.");
}
```

The game works without them, too: `sound_play` returns null if a file is missing, and we don't use what it returns.

## 2. The Traveler

```NVGT
class traveler {
	int stage = 1;
	int health = 40;
	int max_health = 40;
	int strength = 6;
	int coins = 10;
	int potions = 1;
	int oil = 2;

	string describe() {
		return "Stage " + stage + " of " + road_length + ". Health " + health + " of " + max_health + ", strength " + strength + ". Coins: " + coins + ", potions: " + potions + ", oil: " + oil + ".";
	}
}
```

This class contains the entire state of the game. There is one object of it, the global variable `hero`. Because everything is in one place, starting a new game is a single line, `hero = traveler();`, and it is easy to see what has to be saved.

Properties of a class can be given a value where they are defined. A new traveler starts with these.

## 3. Menus as an Interface

Every screen of the game is a menu, so we write one function which shows any menu:

```NVGT
// Shows a menu and returns the ID of the chosen item, or an empty string for escape.
string choose(string intro, string[]@ names, string[]@ ids) {
	menu m;
	m.wrap = true;
	m.intro_text = intro;
	for (uint i = 0; i < names.length(); i++) {
		m.add_item(names[i], ids[i]);
	}
	m.run();
	return m.selected_item_id;
}

// Shows a message that the player can read at their own speed.
void tell(string text) {
	choose(text, {"Continue"}, {"continue"});
}
```

It takes a text, a list of names, and a list of IDs. The names are for the player, the IDs for the program. This way you can change the wording or the order of the items without having to touch the code that deals with the choice.

The text becomes the menu's introduction. That solves a problem that many menu driven games have. If you speak a message and then open a menu, the first item interrupts the message. As part of the introduction, it is heard before the first item. Since the introduction is spoken only once, it should contain everything needed for the decision.

`tell` shows a menu with a single item. The player can read the message at their own speed and press Enter when they are done.

This small program shows both functions at work:

```NVGT
#include "menu.nvgt"

string choose(string intro, string[]@ names, string[]@ ids) {
	menu m;
	m.wrap = true;
	m.intro_text = intro;
	for (uint i = 0; i < names.length(); i++) {
		m.add_item(names[i], ids[i]);
	}
	m.run();
	return m.selected_item_id;
}

void tell(string text) {
	choose(text, {"Continue"}, {"continue"});
}

void main() {
	show_window("Menu test");
	string way = choose("The road forks. Where do you go?", {"Left, into the forest", "Right, along the river"}, {"forest", "river"});
	if (way == "forest") {
		tell("It is dark between the trees.");
	} else if (way == "river") {
		tell("You hear the water rushing.");
	} else {
		tell("You pressed escape and stay where you are.");
	}
}
```

## 4. The Fight

```NVGT
bool fight(monster@ enemy) {
	string news = "You meet " + enemy.name + ".";
	while (true) {
		// The enemy decides first, and lets the player know.
		int plan = random(1, 3); // 1 is a normal attack, 2 a heavy one, 3 a rest.
		string warning = enemy.name + " is about to attack.";
		if (plan == 2) {
			warning = enemy.name + " is preparing a heavy blow!";
		} else if (plan == 3) {
			warning = enemy.name + " is catching its breath.";
		}
		string status = " You have " + hero.health + " health, " + enemy.name + " has " + enemy.health + ". ";

		// Ask until the player chooses something that is possible.
		string action;
		while (true) {
			action = choose(news + status + warning,
				{"Attack", "Guard", "Raise the lantern, " + hero.oil + " oil", "Drink a potion, " + hero.potions + " left"},
				{"attack", "guard", "lantern", "potion"});
			if (action == "lantern" and hero.oil == 0) {
				news = "The lantern is empty.";
			} else if (action == "potion" and hero.potions == 0) {
				news = "You have no potions.";
			} else if (action != "") {
				break;
			}
		}

		news = "";
		bool guarding = false;
		if (action == "attack") {
			int damage = vary(hero.strength);
			enemy.health -= damage;
			sound_play("hit.wav");
			news = "You deal " + damage + " damage.";
		} else if (action == "guard") {
			guarding = true;
			sound_play("guard.wav");
			news = "You raise your shield.";
		} else if (action == "lantern") {
			hero.oil--;
			enemy.health -= hero.strength;
			plan = 3; // The enemy is blinded and can't do what it had planned.
			sound_play("lantern.wav");
			news = "The light blinds " + enemy.name + " and burns it for " + hero.strength + " damage.";
		} else if (action == "potion") {
			hero.potions--;
			hero.health = clamp(hero.health + 20, 0, hero.max_health);
			sound_play("drink.wav");
			news = "You feel better.";
		}
		if (enemy.health <= 0) {
			return true;
		}

		if (plan != 3) {
			int damage = vary(plan == 2 ? enemy.strength * 2 : enemy.strength);
			if (guarding) {
				damage /= 4;
				enemy.health -= hero.strength / 2;
				news += " You strike back for " + (hero.strength / 2) + ".";
			}
			hero.health -= damage;
			sound_play("hurt.wav");
			news += " You take " + damage + " damage.";
			if (hero.health <= 0) {
				return false;
			}
			if (enemy.health <= 0) {
				return true;
			}
		}
	}
	return false;
}
```

The loop goes through one round after another, always in the same order:

1. The enemy makes a plan, and `warning` describes it.
2. The player chooses. If they pick something impossible, such as a potion when there is none left, they are asked again. The enemy keeps its plan.
3. The player's action is carried out.
4. The enemy's plan is carried out, unless the lantern has cancelled it.

`news` collects what has happened. It is read out at the beginning of the next menu, followed by the health of both sides and the new warning. So the player gets a full report in each round, and always in the same order. After a few fights they know when the part comes that they are waiting for, and can skip the rest by pressing an arrow key.

Note that `damage` is a whole number, and that in NVGT dividing two whole numbers cuts off the fraction: 7 / 4 is 1.

### The Monsters

```NVGT
monster@ create_monster(int stage) {
	if (stage == road_length) {
		return monster("the Night Warden", 70, 12, 0);
	}
	string[] names = {"a stray dog", "a marsh rat", "a bandit", "a scarecrow that moves", "a hungry wolf"};
	string name = names[random(0, names.length() - 1)];
	return monster(name, 12 + stage * 3, 3 + stage * 2 / 3, 6 + stage * 2);
}
```

The strength of a monster depends on the stage, not on its name. For a small game that is enough, and it makes the difficulty easy to control with a few numbers.

How do you find good numbers? Start with estimates. A monster at stage 1 has 15 health, and the player does about 6 damage, so the fight takes three rounds. In each round, the monster deals 3 damage on average. Going through the stages with a calculator like this tells you roughly how much health a fight costs. Then play, and correct what feels wrong.

## 5. The Camp

```NVGT
bool camp() {
	string news = "You reach a camp.";
	while (true) {
		string choice = choose(news + " " + hero.describe(),
			{"Walk on", "Rest, 4 coins", "Buy a potion, 8 coins", "Buy oil, 6 coins", "Train strength, 12 coins", "Save and quit"},
			{"walk", "rest", "potion", "oil", "train", "quit"});
		if (choice == "walk") {
			return true;
		} else if (choice == "rest") {
			if (pay(4)) {
				hero.health = clamp(hero.health + 20, 0, hero.max_health);
				news = "You sleep by the fire.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "potion") {
			if (pay(8)) {
				hero.potions++;
				news = "You put the potion into your bag.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "oil") {
			if (pay(6)) {
				hero.oil++;
				news = "You fill a flask with oil.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "train") {
			if (pay(12)) {
				hero.strength++;
				news = "You feel stronger.";
			} else {
				news = "You can't afford that.";
			}
		} else { // Quit, or the escape key.
			if (save_game()) {
				return false;
			}
			news = "The game could not be saved.";
		}
	}
	return false;
}

// Takes coins from the player if there are enough.
bool pay(int price) {
	if (hero.coins < price) {
		return false;
	}
	hero.coins -= price;
	sound_play("coins.wav");
	return true;
}
```

The camp repeats its menu until the player walks on or quits. `pay` takes the coins only if there are enough, and says whether it worked. All prices are checked in this one place, so it can't happen that the player ends up with a negative number of coins.

## 6. Saving and Loading

In a short action game, saving doesn't matter much. In a game that lasts longer than a few minutes, it is a must. We save at every camp, without the player having to do anything.

```NVGT
string save_file() {
	return DIRECTORY_PREFERENCES("NVGT Tutorials", "Lantern Road") + "save.dat";
}

bool save_game() {
	dictionary data;
	data.set("version", save_version);
	data.set("stage", hero.stage);
	data.set("health", hero.health);
	data.set("max_health", hero.max_health);
	data.set("strength", hero.strength);
	data.set("coins", hero.coins);
	data.set("potions", hero.potions);
	data.set("oil", hero.oil);
	return file_put_contents(save_file(), data.serialize());
}

// Loads the saved game into hero. If anything is wrong, hero stays as it is.
bool load_game() {
	if (!file_exists(save_file())) {
		return false;
	}
	dictionary@ data;
	try {
		@data = deserialize(file_get_contents(save_file()));
	} catch {
		return false; // The file is damaged.
	}
	int version = 0;
	if (!data.get("version", version) or version != save_version) {
		return false;
	}
	traveler loaded;
	bool complete = data.get("stage", loaded.stage)
		and data.get("health", loaded.health)
		and data.get("max_health", loaded.max_health)
		and data.get("strength", loaded.strength)
		and data.get("coins", loaded.coins)
		and data.get("potions", loaded.potions)
		and data.get("oil", loaded.oil);
	if (!complete or loaded.stage < 1 or loaded.stage > road_length or loaded.health < 1) {
		return false;
	}
	hero = loaded;
	return true;
}

void delete_save() {
	if (file_exists(save_file())) {
		file_delete(save_file());
	}
}
```

`save_game` puts each property of the traveler into a dictionary, along with a version number. `serialize` turns the dictionary into a string, and `file_put_contents` writes this to a file. `DIRECTORY_PREFERENCES` returns a folder in which programs are allowed to store such data, and creates it if needed.

Loading takes more care, because the file may be damaged, or may come from an older version of your game:

* `deserialize` returns an empty dictionary if the text makes no sense, and throws an exception if it begins well but is damaged further on. Without `try` and `catch`, that would end the game.
* `data.get` returns false if there is no value with the given name. Combined with `and`, `complete` is true only if everything was there.
* Some values would lead to a broken game, such as a stage that doesn't exist. They are rejected.
* Everything is loaded into a new traveler. Only when all is well does it replace `hero`. If loading fails halfway, nothing has been changed.

If you add a property to the traveler later, raise `save_version`. Old files will then be refused instead of being misread. Or you can be kinder to your players, and give the new property a sensible value when you find an old version number.

A curious player will find out that the file can be edited. If that bothers you, encrypt the string with `string_encrypt_authenticated` before writing it, and decrypt it with `string_decrypt_authenticated` after reading. For a game that is played alone, it hardly matters.

## 7. The Journey

```NVGT
void travel() {
	while (true) {
		if (!save_game()) {
			tell("Warning: your progress could not be saved.");
		}
		if (!camp()) {
			return; // Saved, back to the main menu.
		}
		monster@ enemy = create_monster(hero.stage);
		if (!fight(enemy)) {
			delete_save();
			sound_play("lost.wav");
			tell("Your lantern goes out. You got as far as stage " + hero.stage + ".");
			return;
		}
		sound_play("won.wav");
		if (hero.stage == road_length) {
			delete_save();
			tell("The Night Warden is defeated, and the sun rises over the road. You have won!");
			return;
		}
		hero.coins += enemy.reward;
		tell("You have defeated " + enemy.name + " and find " + enemy.reward + " coins.");
		hero.stage++;
	}
}
```

This function connects the parts: save, camp, fight, reward, next stage. When the traveler falls, the saved game is deleted. That makes each decision count, and as a whole journey takes only a few minutes, it isn't too cruel. In a long game, let the player go back to the last camp instead.

## 8. The Complete Program

Save this as `lantern_road.nvgt`:

```NVGT
#include "menu.nvgt" // Also provides speak().

const int save_version = 1;
const int road_length = 10; // The last stage is the final fight.

// Everything about the traveler that has to be saved.
class traveler {
	int stage = 1;
	int health = 40;
	int max_health = 40;
	int strength = 6;
	int coins = 10;
	int potions = 1;
	int oil = 2;

	string describe() {
		return "Stage " + stage + " of " + road_length + ". Health " + health + " of " + max_health + ", strength " + strength + ". Coins: " + coins + ", potions: " + potions + ", oil: " + oil + ".";
	}
}

class monster {
	string name;
	int health;
	int strength;
	int reward;

	monster(string name, int health, int strength, int reward) {
		this.name = name;
		this.health = health;
		this.strength = strength;
		this.reward = reward;
	}
}

traveler hero;

// Menus and messages.

// Shows a menu and returns the ID of the chosen item, or an empty string for escape.
string choose(string intro, string[]@ names, string[]@ ids) {
	menu m;
	m.wrap = true;
	m.intro_text = intro;
	for (uint i = 0; i < names.length(); i++) {
		m.add_item(names[i], ids[i]);
	}
	m.run();
	return m.selected_item_id;
}

// Shows a message that the player can read at their own speed.
void tell(string text) {
	choose(text, {"Continue"}, {"continue"});
}

// Saving and loading.

string save_file() {
	return DIRECTORY_PREFERENCES("NVGT Tutorials", "Lantern Road") + "save.dat";
}

bool save_game() {
	dictionary data;
	data.set("version", save_version);
	data.set("stage", hero.stage);
	data.set("health", hero.health);
	data.set("max_health", hero.max_health);
	data.set("strength", hero.strength);
	data.set("coins", hero.coins);
	data.set("potions", hero.potions);
	data.set("oil", hero.oil);
	return file_put_contents(save_file(), data.serialize());
}

// Loads the saved game into hero. If anything is wrong, hero stays as it is.
bool load_game() {
	if (!file_exists(save_file())) {
		return false;
	}
	dictionary@ data;
	try {
		@data = deserialize(file_get_contents(save_file()));
	} catch {
		return false; // The file is damaged.
	}
	int version = 0;
	if (!data.get("version", version) or version != save_version) {
		return false;
	}
	traveler loaded;
	bool complete = data.get("stage", loaded.stage)
		and data.get("health", loaded.health)
		and data.get("max_health", loaded.max_health)
		and data.get("strength", loaded.strength)
		and data.get("coins", loaded.coins)
		and data.get("potions", loaded.potions)
		and data.get("oil", loaded.oil);
	if (!complete or loaded.stage < 1 or loaded.stage > road_length or loaded.health < 1) {
		return false;
	}
	hero = loaded;
	return true;
}

void delete_save() {
	if (file_exists(save_file())) {
		file_delete(save_file());
	}
}

// Fighting.

monster@ create_monster(int stage) {
	if (stage == road_length) {
		return monster("the Night Warden", 70, 12, 0);
	}
	string[] names = {"a stray dog", "a marsh rat", "a bandit", "a scarecrow that moves", "a hungry wolf"};
	string name = names[random(0, names.length() - 1)];
	return monster(name, 12 + stage * 3, 3 + stage * 2 / 3, 6 + stage * 2);
}

// Returns the given number plus or minus 1.
int vary(int amount) {
	return amount + random(-1, 1);
}

// Returns true if the player won the fight.
bool fight(monster@ enemy) {
	string news = "You meet " + enemy.name + ".";
	while (true) {
		// The enemy decides first, and lets the player know.
		int plan = random(1, 3); // 1 is a normal attack, 2 a heavy one, 3 a rest.
		string warning = enemy.name + " is about to attack.";
		if (plan == 2) {
			warning = enemy.name + " is preparing a heavy blow!";
		} else if (plan == 3) {
			warning = enemy.name + " is catching its breath.";
		}
		string status = " You have " + hero.health + " health, " + enemy.name + " has " + enemy.health + ". ";

		// Ask until the player chooses something that is possible.
		string action;
		while (true) {
			action = choose(news + status + warning,
				{"Attack", "Guard", "Raise the lantern, " + hero.oil + " oil", "Drink a potion, " + hero.potions + " left"},
				{"attack", "guard", "lantern", "potion"});
			if (action == "lantern" and hero.oil == 0) {
				news = "The lantern is empty.";
			} else if (action == "potion" and hero.potions == 0) {
				news = "You have no potions.";
			} else if (action != "") {
				break;
			}
		}

		news = "";
		bool guarding = false;
		if (action == "attack") {
			int damage = vary(hero.strength);
			enemy.health -= damage;
			sound_play("hit.wav");
			news = "You deal " + damage + " damage.";
		} else if (action == "guard") {
			guarding = true;
			sound_play("guard.wav");
			news = "You raise your shield.";
		} else if (action == "lantern") {
			hero.oil--;
			enemy.health -= hero.strength;
			plan = 3; // The enemy is blinded and can't do what it had planned.
			sound_play("lantern.wav");
			news = "The light blinds " + enemy.name + " and burns it for " + hero.strength + " damage.";
		} else if (action == "potion") {
			hero.potions--;
			hero.health = clamp(hero.health + 20, 0, hero.max_health);
			sound_play("drink.wav");
			news = "You feel better.";
		}
		if (enemy.health <= 0) {
			return true;
		}

		if (plan != 3) {
			int damage = vary(plan == 2 ? enemy.strength * 2 : enemy.strength);
			if (guarding) {
				damage /= 4;
				enemy.health -= hero.strength / 2;
				news += " You strike back for " + (hero.strength / 2) + ".";
			}
			hero.health -= damage;
			sound_play("hurt.wav");
			news += " You take " + damage + " damage.";
			if (hero.health <= 0) {
				return false;
			}
			if (enemy.health <= 0) {
				return true;
			}
		}
	}
	return false;
}

// Between the fights.

// Returns false if the player wants to stop for now.
bool camp() {
	string news = "You reach a camp.";
	while (true) {
		string choice = choose(news + " " + hero.describe(),
			{"Walk on", "Rest, 4 coins", "Buy a potion, 8 coins", "Buy oil, 6 coins", "Train strength, 12 coins", "Save and quit"},
			{"walk", "rest", "potion", "oil", "train", "quit"});
		if (choice == "walk") {
			return true;
		} else if (choice == "rest") {
			if (pay(4)) {
				hero.health = clamp(hero.health + 20, 0, hero.max_health);
				news = "You sleep by the fire.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "potion") {
			if (pay(8)) {
				hero.potions++;
				news = "You put the potion into your bag.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "oil") {
			if (pay(6)) {
				hero.oil++;
				news = "You fill a flask with oil.";
			} else {
				news = "You can't afford that.";
			}
		} else if (choice == "train") {
			if (pay(12)) {
				hero.strength++;
				news = "You feel stronger.";
			} else {
				news = "You can't afford that.";
			}
		} else { // Quit, or the escape key.
			if (save_game()) {
				return false;
			}
			news = "The game could not be saved.";
		}
	}
	return false;
}

// Takes coins from the player if there are enough.
bool pay(int price) {
	if (hero.coins < price) {
		return false;
	}
	hero.coins -= price;
	sound_play("coins.wav");
	return true;
}

// The journey from the current stage to the end of the road.
void travel() {
	while (true) {
		if (!save_game()) {
			tell("Warning: your progress could not be saved.");
		}
		if (!camp()) {
			return; // Saved, back to the main menu.
		}
		monster@ enemy = create_monster(hero.stage);
		if (!fight(enemy)) {
			delete_save();
			sound_play("lost.wav");
			tell("Your lantern goes out. You got as far as stage " + hero.stage + ".");
			return;
		}
		sound_play("won.wav");
		if (hero.stage == road_length) {
			delete_save();
			tell("The Night Warden is defeated, and the sun rises over the road. You have won!");
			return;
		}
		hero.coins += enemy.reward;
		tell("You have defeated " + enemy.name + " and find " + enemy.reward + " coins.");
		hero.stage++;
	}
}

void main() {
	show_window("Lantern Road");
	while (true) {
		string[] names = {"New game", "Instructions", "Exit"};
		string[] ids = {"new", "help", "exit"};
		if (file_exists(save_file())) {
			names.insert_at(0, "Continue");
			ids.insert_at(0, "continue");
		}
		string choice = choose("Lantern Road. Main menu.", names, ids);
		if (choice == "new") {
			hero = traveler();
			travel();
		} else if (choice == "continue") {
			if (load_game()) {
				travel();
			} else {
				tell("The saved game is damaged and can't be loaded.");
			}
		} else if (choice == "help") {
			tell("Follow the road through ten stages. In a fight, your enemy shows you what it is going to do. "
				+ "Attack when it rests, and guard against heavy blows. The lantern cancels whatever your enemy had planned, but it needs oil. "
				+ "Your progress is saved at every camp.");
		} else {
			break;
		}
	}
}
```

The main menu contains "Continue" only if there is a saved game. If the player closes the window in the middle of a fight, the journey continues at the last camp, as it was when they arrived there.

## 9. Exercises

1. **Different monsters:** At the moment, all monsters behave in the same way. Give the class `monster` a property for the chance of each plan. A wolf might attack all the time, while a scarecrow rests often but hits hard.
2. **Events:** Let something else than a fight happen now and then: a stranger who sells something, a fork in the road, a chest that may be a trap. Each event should offer a decision.
3. **Equipment:** Add a sword and a shield that can be bought or found. Which numbers do they change? Don't forget to save them.
4. **Several saved games:** Let the player choose from three slots. The menu should say for each how far the journey has come.
5. **Statistics:** Count the monsters defeated and the coins earned, and read them out at the end.

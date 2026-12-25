# Translating Your Game

## About this page
Audio games are played all over the world, and many players don't understand English well enough to enjoy a story in it. In an audio game, this matters more than in others, because the words are the game. If you translate it, you reach people who have little to choose from in their own language.

The include i18n.nvgt does the technical part. Its name is an old abbreviation of the word internationalization, which has 18 letters between the first and the last. This page leads you from the first translated sentence to a game that translators can work on without knowing anything about programming. It also covers what is easily forgotten: plurals, dates, numbers, sounds and testing.

You should know functions, dictionaries and arrays. A few words about JSON follow here; Data Files and Databases explains it in detail. The page Translations describes each function of the include. The languages in the examples are English, French and Polish, but you don't have to understand them.

The programs print their texts in the console, so you can try them as they are. The last one is a game with a window.

## The first translated text
Without translation, you write the sentence into the script: `speak("Start game");`. With translation, the script contains only a key, a name for the text, and the texts are in files, one for each language.

```nvgt
#pragma console
#include "i18n.nvgt"

void main() {
	default_translator.load_string("en", """{
		"start": "Start game",
		"quit": "Quit"
	}""");
	default_translator.load_string("fr", """{
		"start": "Commencer la partie",
		"quit": "Quitter"
	}""");
	default_translator.set_language("en");
	println(tr("start") + ", " + tr("quit"));
	default_translator.set_language("fr");
	println(tr("start") + ", " + tr("quit"));
}
```

`tr` is the function that you will use most. It looks up the text of a key in the present language. The object `default_translator` contains all the texts and is created by the include.

We put the texts into the script here so that the example is complete. In your game they are files, which you load like this:

```nvgt
#include "i18n.nvgt"

bool load_language(const string&in code) {
	return default_translator.load(code, "lang/" + code + ".json");
}

void main() {
	if (!load_language("en")) {
		alert("Error", "The file lang/en.json is missing or damaged.");
		return;
	}
	load_language("fr"); // The game also works without this one.
	default_translator.set_language("fr");
	alert(tr("title"), tr("welcome"));
}
```

`load` returns false if the file doesn't exist or isn't valid JSON. The program needs English, because it is the language to fall back to. A damaged French file shouldn't prevent anybody from playing.

Add the files to the finished game with `#pragma asset`, or put them into your pack, read them there and use `load_string`. The files must be saved in the encoding UTF-8. Nearly all editors do this by default today.

### Choosing keys
A file with 500 texts needs some order. You can build groups, and join the names with a period when you ask for a text:

```
{
	"menu": {
		"start": "Start game",
		"quit": "Quit"
	},
	"battle": {
		"hit": "You hit the {enemy}.",
		"miss": "You miss."
	}
}
```

These keys are `menu.start` and `battle.hit`. Name a text after its place and purpose, and not after its words. If the key is `battle.miss`, you can change "You miss." to "Your sword cuts the air." without touching the script.

Don't use one text for two purposes only because they are the same in English. "Open" on a door can be a command or a state. In French these are "Ouvrir" and "Ouvert". Two places, two keys.

### Start on the first day
If you already have a finished game with 800 sentences in the script, moving them all to a file is a few days of boring work. If you use `tr` from the beginning, it costs nothing. Even if you never publish a translation, all texts are in one place, where you or a friend can check the spelling.

## Texts with changing parts

### Parameters
Most sentences of a game contain something that changes. Your first idea may be to join the pieces: `tr("you_hit") + enemy + tr("with") + weapon`. Don't. It forces the word order of English on all other languages, and many need another one.

Write the sentence as one text with names in braces, and give the values as a dictionary:

```nvgt
#pragma console
#include "i18n.nvgt"

void main() {
	default_translator.load_string("en", """{"hit": "You hit the {enemy} with your {weapon}."}""");
	default_translator.load_string("de", """{"hit": "Mit deinem {weapon} triffst du den {enemy}."}""");
	string[] languages = {"en", "de"};
	for (uint i = 0; i < languages.length(); i++) {
		default_translator.set_language(languages[i]);
		println(tr("hit", {{"enemy", "Goblin"}, {"weapon", "Hammer"}}));
	}
}
```

In the German sentence, the weapon comes first. The translator decides that, and the script stays the same.

If a name in braces isn't in the dictionary, it stays in the text as it is, so you notice it when you listen. To write a real opening brace, double it: `{{`.

### Names of things
In the example, the words "Goblin" and "Hammer" would have to be translated too. Give them keys of their own, for example `tr("enemies.goblin")`, and pass the result as a parameter.

Here you meet a real difficulty. In French you need "le gobelin" but "la sorcière", in German "den Goblin" but "die Hexe", and in Polish or Russian the end of the word itself changes with its role in the sentence. A program can't guess this. There are two good ways out:

* Put the article into the name: `"goblin": "le gobelin"`, and if necessary a second form for another role, such as `"goblin_object"`. The translator decides what each form contains.
* Write sentences that avoid the problem. "Hit: goblin" works in every language, and short messages are better in a fight anyway.

## Plurals

### More than two forms
In English, there is one coin and there are two coins. So people write `coins == 1 ? "coin" : "coins"`. Many languages don't work like that. In French, 0 is singular. In Polish, there is one form for 1, another for 2, 3 and 4, and a third for 5 and more, but 22 is again like 2. Japanese has a single form for everything.

The function `trn` knows the rules. You give it the key and a number, and the file contains a group with the forms that the language needs:

```nvgt
#pragma console
#include "i18n.nvgt"

void main() {
	default_translator.load_string("en", """{"coins": {
		"=0": "You have no coins.",
		"one": "You have one coin.",
		"other": "You have {n} coins."
	}}""");
	default_translator.load_string("fr", """{"coins": {
		"one": "Vous avez {n} pièce.",
		"other": "Vous avez {n} pièces."
	}}""");
	default_translator.load_string("pl", """{"coins": {
		"one": "Masz {n} monetę.",
		"few": "Masz {n} monety.",
		"many": "Masz {n} monet.",
		"other": "Masz {n} monety."
	}}""");
	string[]@ languages = default_translator.get_languages();
	int[] numbers = {0, 1, 2, 5, 22};
	for (uint i = 0; i < languages.length(); i++) {
		default_translator.set_language(languages[i]);
		for (uint j = 0; j < numbers.length(); j++) println(languages[i] + ": " + trn("coins", numbers[j]));
	}
}
```

The names of the forms are always the same six: `zero`, `one`, `two`, `few`, `many` and `other`. They are names, not numbers. In Polish, `few` means the form for 2, 3, 4, 22, 23 and so on. Each language uses only some of them. `other` must always be there, because it is used if a form is missing.

A form such as `=0` is for exactly this number, in any language. It is the way to write "You have no coins" instead of "You have 0 coins".

The number itself is available as `{n}`. More parameters go into a dictionary as before: `trn("found", 3, {{"place", "cave"}})`.

### Which forms does a language need?
Your translator usually knows the forms, but not their names. This program tells you for which numbers each one is used. Try it with the code of the language:

```nvgt
#pragma console
#include "i18n.nvgt"

void main() {
	string[] languages = {"en", "fr", "pl", "ar", "ja"};
	for (uint i = 0; i < languages.length(); i++) {
		plural_rule@ rule = i18n_find_plural_rule(languages[i]);
		dictionary examples;
		string[] order;
		for (int n = 0; n <= 30; n++) {
			string form = rule(n);
			string numbers;
			if (!examples.get(form, numbers)) order.insert_last(form);
			examples.set(form, numbers + " " + n);
		}
		for (uint j = 0; j < order.length(); j++) {
			string numbers;
			examples.get(order[j], numbers);
			println(languages[i] + " " + order[j] + ":" + numbers);
		}
	}
}
```

Put the lines for the language into the instructions for your translator. If a language isn't among those that the include knows, it gets the rule of English. `set_plural_rule` lets you add your own, and the page Translations lists the known languages.

### Two numbers in one sentence
"3 enemies and 1 ally" needs two decisions, and `trn` makes one. Translate two parts and put them into a third text:

```
"enemies": {"one": "{n} enemy", "other": "{n} enemies"},
"allies": {"one": "{n} ally", "other": "{n} allies"},
"nearby": "Nearby: {enemies} and {allies}."
```

In the script, write `tr("nearby", {{"enemies", trn("enemies", 3)}, {"allies", trn("allies", 1)}})`.

## When a text is missing

### Where the include looks
While a translation is being made, half of it is missing. The game must work all the same. For each text, the include looks in this order:

1. in the present language, for example `fr-CA`, French in Canada;
2. in the same language without the region, `fr`;
3. in the fallback language, which is `en` unless you change `default_translator.fallback`;
4. if there is nothing anywhere, it returns the key itself.

So a new sentence in your next version is spoken in English until it is translated. A strange word like "battle.critical" in the middle of the game means that you forgot it in the English file as well. All these keys are collected, and `default_translator.get_missing()` gives you the list. Texts that were taken from the fallback language are not in it.

### Regions
Step 2 makes regional versions very small. The file for Canada only contains what differs from the general French:

```nvgt
#pragma console
#include "i18n.nvgt"

void main() {
	default_translator.load_string("en", """{"start": "Start", "email": "Email", "bonus": "Bonus round"}""");
	default_translator.load_string("fr", """{"start": "Commencer", "email": "E-mail"}""");
	default_translator.load_string("fr-CA", """{"email": "Courriel"}""");
	default_translator.set_language("fr-CA");
	println(tr("email")); // From fr-CA.
	println(tr("start")); // From fr.
	println(tr("bonus")); // From en.
	println(tr("nothing")); // There is no such text.
	println("Missing: " + join(default_translator.get_missing(), ", "));
	default_translator.set_language("fr-BE"); // Belgium has no file, so this chooses fr.
	println(default_translator.language + ": " + tr("email"));
}
```

## Letting the player choose

### A good first choice
When the game starts for the first time, look at the languages of the player's system. `get_preferred_locales` returns their codes, with the preferred one first. Take the first one that you have:

```nvgt
#pragma console
#include "i18n.nvgt"

// Chooses the language that the player saved, or else one from the system, or else English.
void choose_language(const string&in saved) {
	if (!saved.is_empty() and default_translator.set_language(saved)) return;
	string[]@ wanted = get_preferred_locales();
	for (uint i = 0; i < wanted.length(); i++) {
		if (default_translator.set_language(wanted[i])) return;
	}
	default_translator.set_language("en");
}

void main() {
	default_translator.load_string("en", """{"language": "English", "hello": "Hello"}""");
	default_translator.load_string("fr", """{"language": "Français", "hello": "Bonjour"}""");
	default_translator.load_string("es", """{"language": "Español", "hello": "Hola"}""");
	choose_language("");
	println("From the system: " + tr("hello"));
	choose_language("es");
	println("From the settings: " + tr("hello"));
	choose_language("xx");
	println("A language that no longer exists: " + tr("hello"));
}
```

### The menu
Don't rely on the system alone. Many people use a system in one language and want to play in another. Offer a menu, and keep to these rules:

* Each language has its own name in its own language: "Français", and not "French". Somebody who ended up in the wrong language must be able to recognize theirs. In the files of the last example, this name is the text `language`.
* The menu can be reached with a fixed key, or is the last item of the main menu in all languages. A player who chose Polish by mistake can't read "Settings" in Polish.
* The choice is saved at once, for example with `settings.write_string("language", default_translator.language)`.
* Menus and forms that exist already keep their old texts. Create them again after a change.

## Menus and forms
Your own items are easy: `menu.add_item(tr("menu.start"), "start")`. The second argument is the id by which the script recognizes the item. Never compare the text of an item, since it is different in each language.

But the includes speak too. A form says "button" after the name of a button, and tells you that a text was copied. These words are in the includes, and there is a hook for them: `form_text_translator`. It is a function that receives the English text and returns another. i18n.nvgt has one ready, `tr_ui`:

```nvgt
#include "i18n.nvgt"
#include "form.nvgt"

void main() {
	default_translator.load_string("en", "{\"name\": \"Your name\", \"ok\": \"OK\"}");
	default_translator.load_string("fr", """{
		"name": "Votre nom",
		"ok": "Valider",
		"ui": {
			"Button": "Bouton",
			"Copied to clipboard": "Copié dans le presse-papiers",
			"%0 characters": "%0 caractères"
		}
	}""");
	default_translator.set_language("fr");
	@form_text_translator = tr_ui;
	show_window("Formulaire");
	audio_form f;
	f.create_window();
	int name = f.create_input_box(tr("name"));
	int ok = f.create_button(tr("ok"), true, true);
	f.focus(name);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
	string[]@ missing = default_translator.get_missing();
	alert("Not translated yet", missing.length() == 0 ? "Nothing" : join(missing, "\n"));
}
```

The keys in the group `ui` are the English texts themselves. `%0` is a place for a value, like our braces, and must be kept.

You don't have to search for these texts. Use the form in the other language, press the keys that your players would press, and close it. The list at the end contains all that was said and has no translation, as keys that begin with `ui.`.

## Numbers and dates

### Decimal points and thousands
The number 1234567.5 is written "1,234,567.5" in English, "1.234.567,5" in German and "1 234 567,5" in French. For a screen reader, this isn't only a question of beauty. A French voice may read "3.5" as two numbers.

NVGT writes numbers with a point. Convert those that the player hears, and let the translator decide the signs:

```nvgt
#pragma console
#include "i18n.nvgt"

// Writes a number in the way of the present language.
string number_text(double value, int decimals = 0) {
	string text = format_float(abs(value), "", 0, decimals);
	string fraction;
	int point = text.find(".");
	if (point >= 0) {
		fraction = tr("format.decimal") + text.substr(point + 1);
		text = text.substr(0, point);
	}
	string whole;
	while (text.length() > 3) {
		whole = tr("format.thousands") + text.slice(-3) + whole;
		text = text.substr(0, text.length() - 3);
	}
	return (value < 0 ? "-" : "") + text + whole + fraction;
}

void main() {
	default_translator.load_string("en", """{
		"format": {"decimal": ".", "thousands": ","},
		"points": {"one": "{n} point", "other": "{n} points"}
	}""");
	default_translator.load_string("fr", """{
		"format": {"decimal": ",", "thousands": " "},
		"points": {"one": "{n} point", "other": "{n} points"}
	}""");
	string[] languages = {"en", "fr"};
	for (uint i = 0; i < languages.length(); i++) {
		default_translator.set_language(languages[i]);
		println(number_text(1234567.5, 1) + ", " + number_text(-3.25, 2) + ", " + number_text(999));
		println(trn("points", 12500, {{"n", number_text(12500)}}));
	}
}
```

The last line shows a detail of `trn`. The number 12500 decides the plural form, and the parameter `n` in the dictionary replaces the number that is shown.

Only convert numbers that you speak. In files and network messages, always keep the point. Otherwise a saved game from Paris can't be loaded in London.

### Dates
The order of day, month and year is different everywhere, and the names of the months that `calendar` returns are English. So the pattern is a text for the translator, and the names are texts as well:

```nvgt
#pragma console
#include "i18n.nvgt"

string date_text(calendar@ date) {
	return tr("date.pattern", {
		{"weekday", tr("date.weekday" + date.weekday)},
		{"day", date.day},
		{"month", tr("date.month" + date.month)},
		{"year", date.year}
	});
}

void main() {
	// A real file contains all twelve months and all seven days. Weekday 0 is Sunday.
	default_translator.load_string("en", """{"date": {
		"pattern": "{weekday}, {month} {day}, {year}",
		"weekday2": "Tuesday", "month7": "July"
	}}""");
	default_translator.load_string("fr", """{"date": {
		"pattern": "{weekday} {day} {month} {year}",
		"weekday2": "mardi", "month7": "juillet"
	}}""");
	calendar date(2026, 7, 14);
	default_translator.set_language("en");
	println(date_text(date));
	default_translator.set_language("fr");
	println(date_text(date));
}
```

For the time, some languages use 24 hours and some say "p.m.". Make this a setting, or again a pattern of the translator.

## Spoken numbers

### Usually, digits are enough
If a screen reader or a speech synthesizer speaks, pass it digits. It knows how to read 71 in its language. You only need words if you use recordings, or if a number must appear as a word in a story.

The function `number_to_words` only knows English. Every other language needs a function of its own, and some have surprises. French says "sixty and eleven" for 71 and "four twenties" for 80. German says "one and twenty" for 21. Here is French, for numbers up to 999,999:

```nvgt
#pragma console

const string[] FRENCH_SMALL = {"zéro", "un", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf", "dix", "onze", "douze", "treize", "quatorze", "quinze", "seize", "dix-sept", "dix-huit", "dix-neuf"};
const string[] FRENCH_TENS = {"", "", "vingt", "trente", "quarante", "cinquante", "soixante", "soixante", "quatre-vingt", "quatre-vingt"};

string french_below_hundred(int n, bool final) {
	if (n < 20) return FRENCH_SMALL[n];
	int tens = n / 10, ones = n % 10;
	if (tens == 7 or tens == 9) ones += 10; // 71 is sixty and eleven, 91 is eighty-eleven.
	string text = FRENCH_TENS[tens];
	if (n == 80) return final ? text + "s" : text;
	if (ones == 0) return text;
	if ((ones == 1 or ones == 11) and tens < 8) return text + " et " + FRENCH_SMALL[ones];
	return text + "-" + FRENCH_SMALL[ones];
}

// final is false if the word for thousand follows, because some words lose their s before it.
string french_below_thousand(int n, bool final) {
	int hundreds = n / 100, rest = n % 100;
	if (hundreds == 0) return french_below_hundred(rest, final);
	string text = hundreds == 1 ? "cent" : FRENCH_SMALL[hundreds] + " cent";
	if (rest == 0) return hundreds > 1 and final ? text + "s" : text;
	return text + " " + french_below_hundred(rest, final);
}

string french_number(int n) {
	if (n < 0) return "moins " + french_number(-n);
	if (n < 1000) return french_below_thousand(n, true);
	if (n > 999999) return "" + n;
	int thousands = n / 1000, rest = n % 1000;
	string text = thousands == 1 ? "mille" : french_below_thousand(thousands, false) + " mille";
	return rest == 0 ? text : text + " " + french_below_thousand(rest, true);
}

void main() {
	int[] numbers = {0, 17, 21, 70, 71, 80, 81, 91, 99, 200, 201, 1000, 1984, 80000, 200300, -5};
	for (uint i = 0; i < numbers.length(); i++) println(numbers[i] + ": " + french_number(numbers[i]));
}
```

Don't try to write one function for all languages with many conditions. Write one function per language, and a small one that chooses between them. For a language without a function, return the digits.

If you write such a function for a language that you don't speak, have somebody who does listen to a long list of results. The tens between 60 and 100, the hundreds and the exact thousands are where mistakes hide.

### Recorded numbers
number_speaker.nvgt and voiceover.nvgt build numbers from recordings. Both put the words together in the English way, so they can't be used for French or German with translated recordings. A few possibilities:

* Record all numbers from 0 to 100 completely. It takes ten minutes, sounds better than any combination, and most games never need more. Then play the file with the name of the number.
* Split the result of a function such as `french_number` at the spaces, and queue one recording per word.
* Let the synthesizer or the screen reader say the numbers.

## Speech and sounds

### The voice must fit the language
An English voice that reads French can't be understood. Players with a screen reader usually have it set to the right language already. If you use a `tts_voice`, choose a voice yourself. `set_language` looks for a suitable one and returns false if none is installed:

```nvgt
#include "i18n.nvgt"

void main() {
	default_translator.load_string("en", "{\"hello\": \"Hello, traveler!\"}");
	default_translator.load_string("fr", "{\"hello\": \"Bonjour, voyageur !\"}");
	default_translator.set_language("fr");
	tts_voice voice;
	if (!voice.set_language(default_translator.language)) alert("Voice", "There is no voice for this language. Another one is used.");
	voice.speak_wait(tr("hello"));
}
```

### Recorded speech
Put the recordings of each language into a folder of its own, with the same file names in each: `voice/en/intro.ogg`, `voice/fr/intro.ogg`. A function finds the right one, and takes English if there is nothing better, just as `tr` does:

```nvgt
#include "i18n.nvgt"

string voice_file(const string&in name) {
	string[] codes = {default_translator.language, i18n_base_language(default_translator.language), default_translator.fallback};
	for (uint i = 0; i < codes.length(); i++) {
		string filename = "voice/" + codes[i] + "/" + name + ".ogg";
		if (file_exists(filename)) return filename;
	}
	return "";
}

void main() {
	default_translator.load("en", "lang/en.json");
	default_translator.load("fr", "lang/fr.json");
	default_translator.set_language("fr");
	sound s;
	string filename = voice_file("intro");
	if (filename != "" and s.load(filename)) s.play_wait();
	else alert(tr("title"), tr("intro")); // The text says the same, so nothing is lost.
}
```

If your sounds are in a pack, use its method `file_exists` instead of the global function.

Recordings are the most expensive part of a translation, and become wrong with every changed sentence. Many games record only the main story and let the screen reader say the rest. Always keep a text for each recording, so that a language without a speaker is possible at all.

Sounds without words travel well, with a few exceptions. A joke that depends on an English word in a sound can't be translated.

### Keys
If your game uses letters as commands, such as H for health, think of the keyboards of other countries. On a French keyboard, A and Q have changed places, and so have W and Z. The key constants of NVGT describe the position of a key and not its letter. For movement this is good: WASD are in the same place everywhere. In your help text, however, "press W" is wrong for a French player. Let the player change the keys, and use `get_key_name` for the name of a key instead of writing the letter into the text.

## Working with translators

### What you give them
Your translator is probably a player who likes your game and has never written a program. Send them three things: the English file, a copy of it with the name of the new language, and a page of instructions. Here is what the instructions should say:

* Change only the text to the right of the colon. The word on the left is a name for the program.
* Keep the quotes and the comma at the end of the line. If you need a quote inside a text, write a backslash in front of it.
* Keep the words in braces, such as `{enemy}`, exactly as they are, but put them wherever your language needs them.
* For texts with a number, there is a group with forms. For your language, these are the forms, and here are examples of numbers for each.
* Save the file as UTF-8.
* If you don't know where a sentence appears, ask.

The last point is important. "Fire" can be a command to shoot, a blaze, or a dismissal. JSON has no comments, but nothing prevents you from adding a text that the game never uses, such as `"hit_note": "Said when the player is hit by an arrow."`.

Then make sure that they can hear their work at once. Let the game load `lang/fr.json` from the disk if it exists, even in the finished version, before it uses the one in the pack. The translator changes a sentence, starts the game and hears it. That is worth more than any instructions.

### Checking a translation
Nobody can keep 500 lines free of mistakes by hand. Texts are forgotten, and `{enemy}` turns into `{ennemi}`. This program compares two files and finds both, along with plural forms that the language needs. Here it has its two files inside; for your game, load them with `file_get_contents`.

```nvgt
#pragma console
#include "i18n.nvgt"

const string[] FORMS = {"zero", "one", "two", "few", "many", "other"};

bool is_plural_group(json_object@ o) {
	string[]@ keys = o.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		if (FORMS.find(keys[i]) < 0 and !keys[i].starts_with("=")) return false;
	}
	return keys.length() > 0;
}

// Returns the names in braces of a text, sorted and separated by commas.
string parameters(const string&in text) {
	string[] names;
	string rest = text.replace("{{", "");
	int start = rest.find("{");
	while (start >= 0) {
		int end = rest.find("}", start);
		if (end < 0) break;
		string name = rest.substr(start + 1, end - start - 1);
		if (names.find(name) < 0) names.insert_last(name);
		start = rest.find("{", end);
	}
	names.sort_ascending();
	return join(names, ",");
}

void compare(json_object@ english, json_object@ other, const string&in prefix, plural_rule@ rule, string[]@ problems) {
	string[]@ keys = english.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		string key = prefix + keys[i];
		if (!other.exists(keys[i])) {
			problems.insert_last(key + ": not translated.");
			continue;
		}
		if (english.is_object(keys[i]) != other.is_object(keys[i])) {
			problems.insert_last(key + ": one file has a group here and the other a text.");
			continue;
		}
		if (!english.is_object(keys[i])) {
			string a = parameters(string(english[keys[i]])), b = parameters(string(other[keys[i]]));
			if (a != b) problems.insert_last(key + ": the names in braces are \"" + b + "\", but should be \"" + a + "\".");
			continue;
		}
		json_object@ group = other.get_object(keys[i]);
		if (!is_plural_group(english.get_object(keys[i]))) {
			compare(english.get_object(keys[i]), group, key + ".", rule, problems);
			continue;
		}
		string[] needed = {"other"};
		for (int n = 0; n <= 200; n++) {
			if (needed.find(rule(n)) < 0) needed.insert_last(rule(n));
		}
		for (uint j = 0; j < needed.length(); j++) {
			if (!group.exists(needed[j])) problems.insert_last(key + ": the form " + needed[j] + " is missing.");
		}
	}
	keys = other.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		if (!english.exists(keys[i])) problems.insert_last(prefix + keys[i] + ": the game has no such text.");
	}
}

void main() {
	json_object@ english = parse_json("""{
		"title": "The cave",
		"quit": "Quit",
		"hit": "You hit the {enemy}.",
		"coins": {"one": "One coin", "other": "{n} coins"}
	}""");
	json_object@ polish = parse_json("""{
		"title": "Jaskinia",
		"hit": "Trafiasz: {wrog}.",
		"coins": {"one": "Jedna moneta", "other": "{n} monety"},
		"tilte": "Jaskinia"
	}""");
	string[] problems;
	compare(english, polish, "", i18n_find_plural_rule("pl"), problems);
	for (uint i = 0; i < problems.length(); i++) println(problems[i]);
	println(problems.length() + " problems.");
}
```

Run it for all languages before each new version. The list of texts that aren't translated is also what you send to your translators after an update.

If you translate the words of forms, the group `ui` is reported as a text that the game doesn't have, because English needs no such group. You can ignore this line.

## Testing without knowing the language

### An invented language
Before you ask anybody for a translation, find out whether your game is ready for it. The trick is a language that a program makes: it puts a sign around every English text. Then you play. Whatever is spoken without the sign isn't translated through `tr`, but still stands in the script.

```nvgt
#pragma console
#include "i18n.nvgt"

// Changes all texts of an object, and leaves the keys as they are.
json_object@ invent(json_object@ english) {
	json_object result;
	string[]@ keys = english.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		if (english.is_object(keys[i])) result[keys[i]] = invent(english.get_object(keys[i]));
		else result[keys[i]] = "xo " + string(english[keys[i]]) + " ox";
	}
	return result;
}

void main() {
	string english = """{"menu": {"start": "Start game"}, "coins": {"one": "{n} coin", "other": "{n} coins"}}""";
	default_translator.load_string("en", english);
	default_translator.load_string("xx", invent(parse_json(english)).stringify());
	default_translator.set_language("xx");
	println(tr("menu.start"));
	println(trn("coins", 3));
	println("Quit"); // This one was forgotten in the script.
}
```

Two signs, one at each end, have another use. If you hear "xo You have ox xo 3 coins ox", the sentence was joined from pieces.

### Things to try
* Play with a language of which only half is translated. The game must not stop.
* Change the language in the middle of the game, and listen to the menus that were open.
* Try the numbers 0, 1, 2, 5, 11, 21, 22 and 1000 in every text with a plural.
* Save in one language and load in another. If this goes wrong, a translated text was saved instead of an id.
* Remove a language file and start the game.
* Ask a native speaker to play, and not only to read the file. A sentence can be correct and still be wrong in its place.

## A complete game: The Echo Market
This small game brings the parts together. You are at a market and have to guess what an apple costs, a number from 1 to 100. F2 changes the language at any time, and F3 repeats the last message in the present language. The game speaks through the screen reader or a synthesizer and needs no files.

```nvgt
#include "i18n.nvgt"
#include "speech.nvgt"

const string[] LANGUAGES = {"en", "fr"};

void load_texts() {
	default_translator.load_string("en", """{
		"language": "English",
		"title": "The Echo Market",
		"intro": "What does the apple cost? It is a number from {low} to {high}. Type it and press enter. F2 changes the language, F3 repeats, escape quits.",
		"too_low": "{guess} is too low.",
		"too_high": "{guess} is too high.",
		"nothing": "Type a number first.",
		"won": {"one": "Correct! You needed only one guess.", "other": "Correct! You needed {n} guesses."}
	}""");
	default_translator.load_string("fr", """{
		"language": "Français",
		"title": "Le marché des échos",
		"intro": "Combien coûte la pomme ? C'est un nombre de {low} à {high}. Tapez-le et appuyez sur Entrée. F2 change la langue, F3 répète, Échap quitte.",
		"too_low": "{guess}, c'est trop bas.",
		"too_high": "{guess}, c'est trop haut.",
		"nothing": "Tapez d'abord un nombre.",
		"won": {"one": "Exact ! Un seul essai a suffi.", "other": "Exact ! Il vous a fallu {n} essais."}
	}""");
}

// A message that can be said again in another language, because it stores the key and not the text.
class message {
	string key;
	dictionary params;
	int count = -1; // Above -1 if the text has plural forms.
	string text { get { return count < 0 ? tr(key, params) : trn(key, count, params); } }
}

class guessing_game {
	int secret;
	int guesses = 0;
	bool won = false;
	guessing_game(int secret) { this.secret = secret; }
	message@ guess(const string&in input) {
		message m;
		if (input.is_empty()) {
			m.key = "nothing";
			return m;
		}
		int number = parse_int(input);
		guesses++;
		m.params.set("guess", number);
		if (number == secret) {
			won = true;
			m.key = "won";
			m.count = guesses;
		} else m.key = number < secret ? "too_low" : "too_high";
		return m;
	}
}

void main() {
	load_texts();
	default_translator.set_language("en");
	string[]@ wanted = get_preferred_locales();
	for (uint i = 0; i < wanted.length(); i++) {
		if (default_translator.set_language(wanted[i])) break;
	}
	show_window(tr("title"));
	guessing_game game(random(1, 100));
	message@ last = message();
	last.key = "intro";
	last.params = {{"low", 1}, {"high", 100}};
	speak(last.text);
	string input;
	while (!game.won) {
		wait(5);
		if (key_pressed(KEY_ESCAPE)) return;
		if (key_pressed(KEY_F2)) {
			int next = (LANGUAGES.find(default_translator.language) + 1) % LANGUAGES.length();
			default_translator.set_language(LANGUAGES[next]);
			show_window(tr("title"));
			speak(tr("language") + ". " + last.text);
		}
		if (key_pressed(KEY_F3)) speak(last.text);
		string typed = get_characters();
		for (uint i = 0; i < typed.length(); i++) {
			if (!string(typed[i]).is_digits() or input.length() >= 3) continue;
			input += typed[i];
			speak(typed[i]);
		}
		if (key_pressed(KEY_BACK) and !input.is_empty()) {
			speak(input.slice(-1)); // Backspace says the digit that it deletes.
			input = input.substr(0, input.length() - 1);
		}
		if (key_pressed(KEY_RETURN) or key_pressed(KEY_NUMPAD_ENTER)) {
			@last = game.guess(input);
			input = "";
			speak(last.text);
		}
	}
	wait(4000);
}
```

The interesting part is the class `message`. It doesn't store a finished sentence. It stores the key and the parameters, and makes the sentence when somebody asks for it. This is why F2 can repeat the last message in the other language. A history of messages in a larger game should work the same way.

`guessing_game` returns messages, and knows neither the languages nor the speech. So you can test the rules in a console program by comparing `key` with "too_low", and the test doesn't break when somebody improves a sentence.

To add a language, you add one file, or here one text, and its code in `LANGUAGES`. No other line changes. This is the aim of everything on this page.

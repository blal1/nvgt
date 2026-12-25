# Translations (i18n.nvgt)
This include lets a game speak several languages. The texts are kept in one JSON file per language, and the script asks for them by a key. Numbers get the right plural form, which many languages have more than two of, and texts that aren't translated yet are taken from a fallback language.

## Example
```NVGT
#include "i18n.nvgt"

void main() {
	// These would usually be files, loaded with default_translator.load("fr", "lang/fr.json").
	default_translator.load_string("en", """{
		"welcome": "Welcome, {name}!",
		"menu": {"start": "Start game", "quit": "Quit"},
		"coins": {"=0": "You have no coins", "one": "You have {n} coin", "other": "You have {n} coins"}
	}""");
	default_translator.load_string("fr", """{
		"welcome": "Bienvenue, {name} !",
		"menu": {"start": "Commencer"},
		"coins": {"one": "Vous avez {n} pièce", "other": "Vous avez {n} pièces"}
	}""");
	default_translator.set_language("fr");
	alert(tr("menu.start"), tr("welcome", {{"name", "Alex"}}));
	alert(tr("menu.quit"), trn("coins", 3)); // "Quit" isn't translated yet.
}
```

## The files
A file contains a JSON object in UTF-8. Values are texts, or further objects to form groups, whose names are joined by periods: `menu.start` in the example.

`{name}` is replaced with the parameter of that name. Translators can put parameters in any order. A name that isn't among the parameters stays as it is. Write `{{` for a brace that should be kept.

A text with plural forms is a group with the forms `zero`, `one`, `two`, `few`, `many` and `other`, of which each language only needs those it uses. `other` is used in place of a missing form. A form such as `=0` is used for exactly that number.

## Functions
* `string tr(const string&in key, dictionary@ params = null);` Returns a text from `default_translator`.
* `string trn(const string&in key, double n, dictionary@ params = null);` Returns the text for a number from `default_translator`.
* `string tr_ui(const string&in text);` Returns the translation of an English text that one of NVGT's includes says, or the text itself if there is none.

## The words of forms and menus
Forms, menus and dialogs say some words by themselves, such as "Button" or "Copied to clipboard". To translate them, write `@form_text_translator = tr_ui;` at the start of your program, and add a group called `ui` to your files whose keys are the English texts:
```
{"ui": {"Button": "Bouton", "Copied to clipboard": "Copié dans le presse-papiers", "%0 characters": "%0 caractères"}}
```
Keep `%0`, which is replaced with a value. To find out which texts remain to be translated, use your program in the other language and look at `default_translator.get_missing()`.

## translator
`translator(const string&in fallback = "en");`

### Methods
* `bool load(const string&in code, const string&in filename);` Adds the texts of a file to a language. Returns false and changes nothing if the file is missing or invalid. Several files can be loaded for one language, and later texts replace earlier ones.
* `bool load_string(const string&in code, const string&in json);` Does the same with JSON in a string.
* `bool set_language(const string&in code);` Chooses the language. If `fr-CA` isn't loaded, `fr` is used. Returns false and keeps the previous language if neither is loaded.
* `string get(const string&in key, dictionary@ params = null);` Returns a text, or the key if there is none.
* `string plural(const string&in key, double n, dictionary@ params = null);` Returns the form of a text for a number. The number is available as `{n}`, unless you pass a parameter of that name, for example to have it in words.
* `bool exists(const string&in key) const;` Returns true if there is a text for the key.
* `string[]@ get_languages() const;` Returns the codes of the loaded languages.
* `string[]@ get_missing() const;` Returns the keys that were asked for but not found in any language.
* `bool set_plural_rule(const string&in code, plural_rule@ rule);` Sets the plural rule of a language. Returns false if the language isn't loaded yet or the rule is null.

### Properties
* `string language` (read-only): the code of the current language.
* `string fallback`: the language for texts that the current one doesn't have.

## Plural rules
`funcdef string plural_rule(double n);`

A plural rule returns the name of the form for a number, which is never negative. These rules for whole numbers and fractions are included, and each language uses its own automatically:

* `plural_rule_one`: `one` for 1 and `other` for the rest, as in English, German or Spanish. Every language that isn't listed below uses this.
* `plural_rule_other`: always `other`. Burmese, Chinese, Indonesian, Japanese, Korean, Lao, Malay, Thai and Vietnamese.
* `plural_rule_below_two`: `one` below 2, so also for 0 and 1.5. Armenian and French.
* `plural_rule_zero_one`: `one` for 0 and 1. Amharic, Bengali, Gujarati, Hindi, Kannada, Persian, Portuguese and Zulu.
* `plural_rule_east_slavic`: `one`, `few` and `many`, and `other` for fractions. Belarusian, Russian and Ukrainian.
* `plural_rule_south_slavic`: `one`, `few` and `other`. Bosnian, Croatian and Serbian.
* `plural_rule_polish`: `one`, `few` and `many`, and `other` for fractions. Polish.
* `plural_rule_czech`: `one`, `few` and `other`, and `many` for fractions. Czech and Slovak.
* `plural_rule_romanian`: `one`, `few` and `other`. Romanian and Moldovan.
* `plural_rule_lithuanian`: `one`, `few` and `other`, and `many` for fractions. Lithuanian.
* `plural_rule_slovenian`: `one`, `two`, `few` and `other`. Slovenian.
* `plural_rule_arabic`: all six forms. Arabic.

If the rule is wrong for your language, pass one of these or a function of your own to `set_plural_rule`, for example `default_translator.set_plural_rule("br", my_rule);`.

## Remarks
Language codes are not case sensitive, and `pt_BR` is the same as `pt-BR`.

A text is looked for in the current language, then in the same language without its region, then in the fallback language. A file for `fr-CA` therefore only needs the texts that differ from those in `fr`, if both are loaded.

The tutorial Translating Your Game leads through a whole translation, including numbers, dates and a program that checks the files of translators.

Languages order words differently, so don't join a sentence from several translated parts. Use one text with parameters.

The texts work with every include, for example `menu.add_item(tr("menu.start"), "start")`. After changing the language, menus and forms that already exist must be created again.

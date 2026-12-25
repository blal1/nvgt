# form_text
Translates a text with the function in `form_text_translator`.

1. `string form_text(const string&in text);`
2. `string form_text(const string&in text, const string&in value);`

## Arguments:
* const string&in text: the English text.
* const string&in value (2): what to insert in place of `%0`.

## Returns:
string: the translated text, or the English one if no translator is set.

## Remarks:
Forms, menus and dialogs use this for everything they say by themselves. Use it in the same way in includes and custom controls of your own, so that their texts can be translated together with those of NVGT.

`%0` is replaced after the text has been translated, so a translation can move it to another place in the sentence.

## Example
```NVGT
#include "form.nvgt"

string to_french(const string&in text) {
	if (text == "%0 items left") return "Il reste %0 objets";
	return text; // Not translated.
}

void main() {
	string english = form_text("%0 items left", "3");
	@form_text_translator = to_french;
	alert(english, form_text("%0 items left", "3")); // Il reste 3 objets.
}
```

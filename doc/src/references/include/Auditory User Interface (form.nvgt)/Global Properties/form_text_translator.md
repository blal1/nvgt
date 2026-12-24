# form_text_translator
A function that translates everything that forms say by themselves, such as the types of controls and messages like "Copied to clipboard".

`form_text_callback@ form_text_translator;`

## Remarks:
It's null by default, and everything is in English. The menus of menu.nvgt, the dialogs of virtual_dialogs.nvgt and the speech settings of speech.nvgt use it as well.

The function receives the English text and returns the one to use, or the English one if it has no translation. `%0` stands for a value, such as in "%0 characters", and should be kept, but can be moved to another place in the sentence. An ampersand in the caption of a button marks the letter of its shortcut.

With i18n.nvgt you don't need to write this function, as it provides `tr_ui`. Texts that you pass to a form yourself, such as captions, aren't translated. Change the language before you create a form.

## Example:
```NVGT
#include "form.nvgt"
#include "i18n.nvgt"

void main() {
	default_translator.load_string("fr", """{"ui": {
		"Button": "Bouton", "Edit": "Édition", "Blank": "Vide", "%0 characters": "%0 caractères"
	}}""");
	default_translator.set_language("fr");
	@form_text_translator = tr_ui;
	show_window("Formulaire");
	audio_form f;
	f.create_window("Nouveau joueur", false);
	int name = f.create_input_box("&Nom");
	int ok = f.create_button("&Valider", true);
	f.focus(name);
	while (!f.is_pressed(ok)) {
		wait(5);
		f.monitor();
	}
}
```

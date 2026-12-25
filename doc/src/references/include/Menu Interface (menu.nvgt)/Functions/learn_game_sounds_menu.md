# learn_game_sounds_menu
Shows a menu in which the user can listen to the sounds of your game to learn what they mean.

`void learn_game_sounds_menu(const name_value_collection&in sfx, const string&in audio_prefix = "", menu@ m = null, string go_back = form_text("Go back"));`

## Arguments:
* const name_value_collection&in sfx: the sounds. The names are the descriptions to show in the menu, the values are filenames (see remarks).
* const string&in audio_prefix = "": text to add before every filename, usually a folder.
* menu@ m = null: a menu to use. It must not contain any items, but you can set its sounds, intro and other options. If this is null, a default one is created.
* string go_back = form_text("Go back"): the text of the last item, which closes the menu. By default this is "Go back", or its translation if `form_text_translator` is set.

## Remarks:
The items appear in the order in which you added them to the collection. Moving to another item stops the current sound. The function returns when the user chooses the last item or presses escape.

The value of each sound can be more than a simple filename:
* Several filenames separated by commas: one of them is chosen at random each time. Don't put spaces around the commas.
* A range of numbers such as `step{1...5}.ogg`: a random number between the two is inserted, here for example step3.ogg.
* A tilde (`~`) at the beginning: the sound is looped until the user moves away or presses enter again.
* A slash (`/`) at the beginning, after the tilde if there is one: `audio_prefix` isn't added.

The `automatic_intro` property of the menu that you pass is set to false, as the function speaks the intro itself. The `select_sound` of the menu that you pass is emptied, so that it doesn't cover the sounds. It's only played for the last item.

## Example
```NVGT
#include "menu.nvgt"

void main() {
	show_window("Learn game sounds");
	name_value_collection sounds;
	sounds.add("Footsteps", "step{1...5}.ogg");
	sounds.add("Monster", "growl.ogg,roar.ogg");
	sounds.add("Wind", "~wind.ogg");
	learn_game_sounds_menu(sounds, "sounds/");
}
```

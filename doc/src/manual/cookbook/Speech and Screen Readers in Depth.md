# Speech and Screen Readers in Depth

One call to `speak()` is enough to make a game talk. Whether the game is pleasant to listen to is another matter. Does a message about a passing bird cut off the warning about the dragon? Can the player hear a sentence again that they have missed? Do they have to listen to ten words before the one that counts?

This article is about these questions. It assumes that you know the basics from the User Interface and Accessibility Tutorial, above all the function `speak()` of the include speech.nvgt.

The parts are:

* Which way a text takes until it is heard
* Interrupting and queueing, with a small class that decides between the two
* A history, so that nothing is lost
* Letting the player choose the output
* Voices for characters in the game
* Preparing texts before they are spoken
* Braille
* Differences between platforms
* How to write texts that sound good
* Common mistakes

## Two outputs

NVGT knows two ways to speak, and they are very different:

* **The screen reader** belongs to the player. You hand over a text, and the screen reader decides on the voice, the speed, the pronunciation and the punctuation. Your game learns almost nothing in return: not how long the text takes, and in most cases not whether it is still being spoken.
* **A `tts_voice`** belongs to your game. You choose the voice, its rate, pitch and volume. You can ask whether it is still speaking, wait for it, or get the speech as a sound and place it in the world.

For everything that concerns the operation of the game, such as menus, status messages and descriptions, the screen reader is the better choice, because the player has set it to exactly the speed and voice that they can follow best. Experienced users often listen three or four times as fast as normal speech. Any voice that you choose would be painfully slow for them.

A voice of your own is for players without a screen reader, and for speech that is a part of the story.

### What speak() does

The function `speak()` of speech.nvgt connects the two. For each text, it does the following:

1. It keeps the text in the global variable `speechbuff`.
2. If there is a text processing callback, the text is passed through it.
3. It sends the text to the braille display.
4. If `use_sr` is true and a screen reader is running, it speaks with that. If not, it speaks with the global `tts_voice` named `tts`.

The question whether a screen reader is running is asked anew each time. If a player starts their screen reader in the middle of the game, the next message already comes from there.

If you want to know the state yourself, use `screen_reader_has_speech()`. The following program tells you what NVGT finds on your computer:

```NVGT
void main() {
	string report;
	if (screen_reader_has_speech()) report += "Screen reader: " + screen_reader_detect() + "\n";
	else report += "No screen reader is speaking.\n";
	report += "Braille: " + (screen_reader_has_braille() ? "yes" : "no") + "\n";
	tts_voice voice;
	string[]@ names = voice.list_voices();
	report += names.length() + " voices:\n";
	for (uint i = 0; i < names.length(); i++) {
		report += i + ": " + names[i];
		string language = voice.get_voice_language(i);
		if (!language.empty()) report += " (" + language + ")";
		if (int(i) == voice.voice) report += ", selected";
		report += "\n";
	}
	info_box("Speech", "What was found", report);
}
```

The first voice in the list is normally "builtin fallback voice". This is a tiny synthesizer inside of NVGT that makes sure that a game isn't completely mute on a system without voices. It is hard to understand, and NVGT only selects it if there is nothing else. So don't call `set_voice(0)` in the belief that you get the standard voice of the system. A new `tts_voice` has already selected a suitable one.

## Interrupt or wait?

`speak(text)` interrupts what is being said. `speak(text, false)` waits until the previous text has ended. This decision has to be made for every message, and it shapes how your game feels more than any other.

A good starting point is the question of who caused the message:

* **The player pressed a key and gets an answer.** Interrupt. Somebody who moves through a menu with the arrow keys wants to hear the current entry, not the five that they have already passed.
* **Something happened in the game.** Don't interrupt. The player should hear that the door has opened, even if they are just asking for their health.
* **Something happened that requires immediate action.** Interrupt. "Low air" can't wait.

### The trouble with waiting

If you let all events wait, a new problem appears. Speech is slow. In a fight, ten things may happen in two seconds, and speaking them takes fifteen. The player then hears about blows that were struck long ago. You can't look into the queue of a screen reader, and you can't remove single texts from it. All you can do is not to put too much in.

Three rules help:

1. Combine what happens at the same time. "You find 3 coins" instead of "you find a coin" three times.
2. Drop what is no longer true or no longer important.
3. Replace speech with sounds wherever you can. Sounds can overlap, speech can't.

### An announcer class

The following class carries out these rules. The game reports events to it, and once in each round of the game loop it passes on what is to be spoken. It has three methods for the three cases:

* `answer()` is for the reaction to a key.
* `event()` is for news. All news of the same round is joined into one text, and repetitions are counted.
* `urgent()` is for warnings. It interrupts everything, and for one and a half seconds after it, answers wait instead of interrupting, and events are held back.

```NVGT
#include "speech.nvgt"

class announcer {
	string[] events; // What has happened since the last update.
	int[] counts; // How many times.
	uint64 protected_until = 0;
	int protection = 1500; // How long a warning can't be interrupted, in milliseconds.
	uint limit = 4; // The most events that are joined into one text.

	bool is_protected() {
		return ticks() < protected_until;
	}
	void answer(string text) {
		speak(text, !is_protected());
	}
	void urgent(string text) {
		events.resize(0); // Whatever was waiting is no longer important.
		counts.resize(0);
		protected_until = ticks() + protection;
		speak(text, true);
	}
	void event(string text) {
		int i = events.find(text);
		if (i > -1) {
			counts[i]++;
			return;
		}
		events.insert_last(text);
		counts.insert_last(1);
	}
	// Call this once in each round of the game loop.
	void update() {
		if (events.length() == 0 or is_protected()) return;
		string text;
		uint first = events.length() > limit ? events.length() - limit : 0; // The newest ones count.
		for (uint i = first; i < events.length(); i++) {
			if (!text.empty()) text += ". ";
			text += events[i];
			if (counts[i] > 1) text += ", " + counts[i] + " times";
		}
		events.resize(0);
		counts.resize(0);
		speak(text, false);
	}
}

announcer news;

void main() {
	show_window("Announcer");
	int health = 100;
	news.answer("Space: a volley of arrows. H: health. D: the dragon. Escape: end.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			for (int i = 0; i < 6; i++) {
				if (random(1, 2) == 1) {
					health--;
					news.event("An arrow hits you");
				}
				else news.event("An arrow misses you");
			}
		}
		if (key_pressed(KEY_H)) news.answer(health + " health");
		if (key_pressed(KEY_D)) {
			news.event("The birds fall silent"); // Nobody will hear this.
			news.urgent("The dragon!");
		}
		news.update();
	}
	stop_speech();
}
```

Press space, and you hear one sentence such as "An arrow misses you, 4 times. An arrow hits you, 2 times", instead of six sentences. Press D and immediately H, and the answer waits until the dragon has been announced.

Why does the class measure time instead of asking whether the warning is still being spoken? Because nobody can say. NVDA and several other screen readers don't report it, and on phones `screen_reader_is_speaking()` is always false. A fixed time is a rough estimate, but works everywhere. Keep your warnings to one or two words, and one and a half seconds are sufficient for almost everybody.

### Never wait for speech

This leads to a rule that applies to the whole game: no rule and no timing may depend on speech having finished. A door that opens "after the text" would open too early for one player and too late for another. If a text has to be read before it goes on, let the player decide. This function shows a longer text piece by piece:

```NVGT
#include "speech.nvgt"

// Speaks the pages one by one. Enter or space goes on, the up arrow repeats, and escape skips the rest.
bool narrate(string[]@ pages) {
	for (uint i = 0; i < pages.length(); i++) {
		speak(pages[i]);
		while (true) {
			wait(5);
			if (key_pressed(KEY_RETURN) or key_pressed(KEY_SPACE)) break;
			if (key_pressed(KEY_UP)) speak(pages[i]);
			if (key_pressed(KEY_ESCAPE)) {
				stop_speech();
				return false;
			}
		}
	}
	return true;
}

void main() {
	show_window("Story");
	narrate({
		"The lighthouse has been dark for three nights. Press enter to go on.",
		"Nobody in the village wants to talk about it.",
		"You take the old boat and row out."
	});
}
```

With a `tts_voice` of your own, waiting is possible: `speak_wait()` returns when the text has ended, and `speaking` tells you whether it is still going on. On Linux, this doesn't work with the voices of Speech Dispatcher.

## A history of messages

Speech is gone as soon as it has been spoken. A sighted player glances at the last lines of a log, and a player who listens needs a way to do the same. The variable `speechbuff` contains the last text, and one key that speaks it again is the least that a game should offer. In games with many messages, a real history is worth its few lines:

```NVGT
#include "speech.nvgt"

class message_history {
	string[] texts;
	string[] groups;
	int position = 0; // The message that was read last.
	uint64 last_read = 0; // When that was.
	uint limit = 500;

	void add(string text, string group) {
		if (text.empty()) return;
		texts.insert_last(text);
		groups.insert_last(group);
		if (texts.length() > limit) {
			texts.remove_at(0);
			groups.remove_at(0);
			if (position > 0) position--; // Everything has moved up by one.
		}
	}
	// Looks for a message of a group, beginning at start. An empty group means all messages.
	int find(int start, int direction, string group) {
		for (int i = start; i >= 0 and i < int(texts.length()); i += direction) {
			if (group.empty() or groups[i] == group) return i;
		}
		return -1;
	}
	// Returns the previous message for -1, and the next one for 1.
	string move(int direction, string group) {
		if (last_read == 0 or ticks() - last_read > 10000) to_end();
		int i = find(position + direction, direction, group);
		string prefix;
		if (i == -1) { // There is nothing more in this direction, so repeat the outermost message.
			prefix = direction < 0 ? "Top. " : "Bottom. ";
			i = find(direction < 0 ? 0 : int(texts.length()) - 1, -direction, group);
		}
		if (i == -1) return "No messages";
		position = i;
		last_read = ticks();
		return prefix + texts[i];
	}
	string first(string group) {
		position = -1;
		last_read = ticks();
		return move(1, group);
	}
	string last(string group) {
		to_end();
		return move(-1, group);
	}
	// Places the position behind the newest message, so that one step back leads to it.
	void to_end() {
		position = texts.length();
		last_read = ticks();
	}
}

message_history history;
string[] group_names = {"All", "Chat", "Combat", "World"};
int current_group = 0;

// Use this in the whole game for everything that should be remembered.
void message(string text, string group, bool interrupt = false) {
	history.add(text, group);
	speak(text, interrupt);
}

string selected_group() {
	return current_group == 0 ? "" : group_names[current_group];
}

void history_keys() {
	bool shift = key_down(KEY_LSHIFT) or key_down(KEY_RSHIFT);
	if (key_pressed(KEY_COMMA)) speak(shift ? history.first(selected_group()) : history.move(-1, selected_group()));
	if (key_pressed(KEY_PERIOD)) speak(shift ? history.last(selected_group()) : history.move(1, selected_group()));
	if (key_pressed(KEY_TAB)) {
		current_group = (current_group + (shift ? group_names.length() - 1 : 1)) % group_names.length();
		history.to_end();
		speak(group_names[current_group]);
	}
	if (key_pressed(KEY_C) and (key_down(KEY_LCTRL) or key_down(KEY_RCTRL))) {
		if (history.position >= 0 and history.position < int(history.texts.length()) and clipboard_set_text(history.texts[history.position])) speak("Copied");
	}
}

void main() {
	show_window("History");
	message("You enter the tavern.", "World");
	message("Mira says: there you are at last!", "Chat");
	message("A drunkard throws a mug at you.", "Combat");
	message("Mira says: duck!", "Chat");
	message("The mug misses you.", "Combat");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		history_keys();
	}
}
```

Comma goes back, period goes forward, and with shift you jump to the beginning or the end. Tab switches between the groups. In a multiplayer game this is worth a lot: after a battle, the player goes to the chat and reads what the others wrote, without wading through every blow.

Some details are intentional:

* Reading the history calls `speak()` and not `message()`. Otherwise each message that is read would end up in the history again.
* Answers to keys, such as the player's health or the entries of a menu, don't go into the history either. They would push out the messages that count.
* At the end of the list, the message is repeated with "Top" or "Bottom" in front of it. If nothing were said at all, the player wouldn't know whether the key has worked.
* New messages don't disturb somebody who is reading. The position stays where it is while they come in. Only if no key of the history has been pressed for 10 seconds does comma begin with the newest message again.
* The number of messages is limited, so that the history doesn't grow for hours.

## Letting the player choose the output

Not everybody wants the screen reader for everything. Some play with the sound of the game on loudspeakers and the screen reader on a headset. Others use a braille display and turn the voice off, or have a screen reader in a language that doesn't match the game. So offer a choice.

The include speech.nvgt has a finished dialog for this, `tts_config(tts, true)`, and `tts_dump_config` and `tts_load_config` to store the result. The User Interface and Accessibility Tutorial shows them. For the most frequent changes, a dialog is slow, though. In the following program, the player changes the speech with single keys while the game goes on:

```NVGT
#include "speech.nvgt"

const string speech_file = "speech.txt";

void load_speech() {
	if (!file_exists(speech_file)) return;
	string config = file_get_contents(speech_file);
	if (!tts_load_config(config, tts)) return; // The file is damaged. Keep the standard settings.
	string wanted = config.split("||")[0];
	if (wanted != "default" and tts.get_voice_name(tts.voice) != wanted) speak("The voice " + wanted + " is no longer installed.", false);
}

void save_speech() {
	file_put_contents(speech_file, tts_dump_config(tts, true)); // True also saves use_sr.
}

void speech_keys() {
	if (key_pressed(KEY_F2)) {
		stop_speech(); // Silences the output that was used up to now.
		use_sr = !use_sr;
		if (!use_sr) speak("Voice of the game");
		else if (screen_reader_has_speech()) speak("Screen reader");
		else speak("Screen reader, but none is running");
	}
	if (key_pressed(KEY_F3)) change_voice(-1);
	if (key_pressed(KEY_F4)) change_voice(1);
	if (key_repeating(KEY_F5)) change_rate(-1);
	if (key_repeating(KEY_F6)) change_rate(1);
}

bool own_voice() {
	if (!use_sr or !screen_reader_has_speech()) return true;
	speak("Your screen reader determines the voice. Press F2 to use the voice of the game.");
	return false;
}

void change_voice(int direction) {
	if (!own_voice() or tts.voice_count == 0) return;
	tts.stop();
	tts.set_voice((tts.voice + direction + tts.voice_count) % tts.voice_count);
	speak(tts.get_voice_name(tts.voice));
}

void change_rate(int direction) {
	if (!own_voice()) return;
	float rate = tts.rate + direction;
	if (rate < -10) rate = -10;
	if (rate > 10) rate = 10;
	tts.rate = rate;
	speak("Rate " + round(tts.rate, 0));
}

void main() {
	show_window("Speech settings");
	load_speech();
	speak("F2: output. F3 and F4: voice. F5 and F6: rate. Escape: end.", false);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		speech_keys();
	}
	save_speech();
}
```

What to keep in mind when you make such settings:

* Confirm each change with the new setting. Whoever changes the rate wants to hear at once how it sounds.
* Say why something doesn't work. Without the check in `own_voice`, a player with a screen reader would press F6 and wonder why nothing gets faster.
* Not every engine knows every value. SAPI only has whole numbers for the rate, and rounds what lies between them. The program therefore reads `tts.rate` back and doesn't announce its own number.
* The name of the voice is saved, not its number. Voices get different numbers when one is installed or removed. If the name isn't found, `tts_load_config` keeps the current voice and still returns true. That's why the program compares the names.
* The settings of speech.nvgt also apply to menus and forms, because their includes use the same function.

The text file is in the folder of the program here, which keeps the example short. A finished game should store it in the folder that `DIRECTORY_PREFERENCES` returns, or use the include settings.nvgt, as the folder of an installed game often can't be written to.

## Voices for characters

A `tts_voice` can do something that no screen reader can: be a character. A robot, a loudspeaker in a station or a talking parrot can be given a voice without a recording. The method `speak_to_sound()` returns the speech as a `sound` that isn't playing yet. You can place it in the world, change its pitch and send it through effects.

```NVGT
class speaker {
	tts_voice voice;
	mixer output; // Everything the character says comes from here.
	sound@ speech; // Must be kept, or the speech would end at once.

	speaker(float x, float y, float pitch) {
		output.set_position_3d(x, y, 0);
		output.min_distance = 3;
		base_pitch = pitch;
		choose_voice();
	}
	float base_pitch;
	// Takes the best voice for English texts, but never the one that is built into NVGT if there is another.
	void choose_voice() {
		for (int i = 0; i < voice.voice_count; i++) {
			if (voice.get_voice_name(i) == "builtin fallback voice") continue;
			if (voice.get_voice_language(i).lower().starts_with("en")) {
				voice.set_voice(i);
				return;
			}
		}
	}
	bool say(string text) {
		sound@ next = voice.speak_to_sound(text);
		if (@next == null) return false; // This engine can't deliver its speech as a sound.
		if (@speech != null) speech.stop();
		@speech = next;
		speech.set_mixer(output);
		speech.pitch = base_pitch;
		return speech.play();
	}
	bool speaking {
		get { return @speech != null and speech.playing; }
	}
}

void main() {
	show_window("Two robots");
	speaker large(-6, 3, 80), small(6, 3, 130);
	string[] lines = {"Did you oil the door?", "Which door?", "The one that is squeaking.", "I thought that was you."};
	for (uint i = 0; i < lines.length(); i++) {
		speaker@ current = i % 2 == 0 ? large : small;
		if (!current.say(lines[i])) {
			screen_reader_output(lines[i], false); // So that nobody misses the text.
			continue;
		}
		while (current.speaking) {
			wait(5);
			if (key_pressed(KEY_RETURN)) current.speech.stop(); // Next line.
			if (key_pressed(KEY_ESCAPE)) return;
		}
		wait(200);
	}
}
```

Both robots use the same voice, but at different pitches. Changing the pitch of a sound also changes its speed, so the large robot is slow and the small one hasty, which suits them well. If you want to keep the speed, use the `pitch` and `rate` properties of the voice instead.

A few notes on this:

* The texts are synthesized before `speak_to_sound()` returns. A short sentence takes well under a tenth of a second, but a whole page would hold up the game noticeably. Create long speeches beforehand, for example while the map is loading.
* The language of a voice may be empty. SAPI on Windows, for example, does not always report one. Then the selected voice of the system is used, as in this program. Better still, let the player choose the voice for characters.
* Speech Dispatcher on Linux can't provide its speech as a sound. `speak_to_sound()` returns null there, so always have a second way, such as `screen_reader_output` in the example.
* Important things should not only be said by a character. Put the text in the history as well. Then everybody can read it, also on a braille display.

If you have recordings of a real voice, look at the include voiceover.nvgt. It puts sentences and numbers together from recordings and can fill gaps with synthetic speech.

## Preparing the text

Before a text is spoken, you can pass it through a function of your own. This is the place for everything that looks right in writing but is spoken badly: names from your fantasy world, abbreviations and symbols. If you set the variable `tts_default_text_processing_callback`, the function is applied to every call of `speak()`, also to those in menus and forms.

```NVGT
#include "speech.nvgt"

string[] written = {"Xhaal'zuur", " HP", " km/h", "->"};
string[] spoken = {"Zahl-tsoor", " hit points", " kilometers per hour", " to "};

string improve(const string&in text) {
	string result = text;
	for (uint i = 0; i < written.length(); i++) result = result.replace(written[i], spoken[i]);
	return result;
}

void main() {
	show_window("Pronunciation");
	@tts_default_text_processing_callback = improve;
	speak("Xhaal'zuur has 40 HP left.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) speak("Harbour -> castle, 30 km/h", processing_callback: null); // Without the improvements.
		if (key_pressed(KEY_RETURN)) speak("Harbour -> castle, 30 km/h");
	}
}
```

Be sparing with this:

* The changed text is also what appears in braille. Somebody who reads "Zahl-tsoor" there will wonder about it. If this matters to you, call `screen_reader_braille()` with the original and pass false for the braille argument of `speak()`.
* `speechbuff` contains the original text, before the change. This is right for copying to the clipboard, and if you repeat it with `speak()`, it is improved again.
* The player may have entered corrections in the dictionary of their screen reader. They know best how they want to hear a word. Only change what would otherwise be unintelligible.

A replacement applies everywhere in the text, also in the middle of a word. The spaces in front of "HP" and "km/h" in the example prevent some, but not all, accidents of this kind.

## Braille

Deafblind players read your game on a braille display, and many hard of hearing players use one in addition. `speak()` sends every text there. If you use the functions without the include, `screen_reader_output()` speaks and brailles, `screen_reader_speak()` only speaks and `screen_reader_braille()` only brailles. `screen_reader_has_braille()` tells you whether the screen reader supports braille, not whether a display is really connected.

Two things distinguish braille from speech:

* **There is no queue.** A new text takes the place of the old one. If you call `speak()` three times in a row with false for interrupt, the player hears three messages but can only read the last one. This is another reason to combine messages, as the announcer class does, and to offer a history.
* **There is little space.** A display often has 40 characters, some only 14. The important word belongs at the beginning.

You can use the difference deliberately. While speech reads the whole sentence, the display can show a compact line that would be hard to listen to:

```NVGT
#include "speech.nvgt"

void main() {
	show_window("Status");
	int health = 72, arrows = 14;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			speak("Health " + health + ", " + arrows + " arrows, facing north", braille: false);
			screen_reader_braille("h" + health + " a" + arrows + " N");
		}
	}
}
```

How long a message stays on the display is decided by the screen reader. Many show it for a few seconds and then return to the window.

## Differences between platforms

`speak()` works everywhere. The following list is only important if you want to do more, or if something behaves strangely on one of the systems.

* **Windows**: The screen reader functions talk to NVDA, JAWS, Narrator and several others. If none is running, they do nothing and return false. They never use SAPI by themselves, that is the task of `tts_voice`. When Narrator is started or closed, it can take up to 5 seconds until NVGT notices.
* **macOS**: VoiceOver is supported, and `tts_voice` uses the voices of the system.
* **Linux**: Orca is supported. If it isn't available, the screen reader functions speak through Speech Dispatcher, so that you may hear something even without a screen reader. The voices of Speech Dispatcher in a `tts_voice` can't change their rate, pitch or volume, don't report whether they are speaking, and can't be turned into a sound.
* **Android and iOS**: `SCREEN_READER_AVAILABLE` is always true there. Only `screen_reader_has_speech()` tells you whether TalkBack or VoiceOver is on. There is no braille output through NVGT, and `screen_reader_is_speaking()` is always false.
* **iOS**: Texts that arrive within a few milliseconds of each other are joined into one announcement. If they interrupt each other, only the last one is spoken.

There is another difference in how a `tts_voice` is played. On Windows and macOS, NVGT creates the audio and plays it with its own sound system. So `sound_master_volume` changes its volume too, and it goes to the same output device as the sounds of your game. It also goes into `sound_default_mixer`, if you have set one. If you use that mixer for the world and put a filter on it when the player dives, the voice of your menu gurgles too. In this case, set `sound_default_mixer` to null and assign the mixers of your sounds one by one. On Android, iOS and Linux, the system plays the speech, and none of this has an influence on it.

## Writing for the ear

Text that is read aloud follows other rules than text on a page. The ear can't skip anything, and it can't go back.

### The important thing first

The player should be able to interrupt as soon as they know enough. Compare these two:

* "You are now standing in front of a door, which is locked."
* "Locked door."

The second one is not only shorter. It is understood after half a second.

The same applies to lists. In a shop, say "Sword, 50 gold, 3 kilos" and not "Item 1 of 12: 50 gold for a sword that weighs 3 kilos". What distinguishes the entries from each other comes first, and what is the same in each of them comes last or is left out. If each entry of a menu begins with "Item", the player has to wait for that word every time.

### Short for the hundredth time

A message that is heard once may be beautiful. A message that is heard a hundred times has to be short. "Your mighty blow crashes into the armour of the goblin" is good fun in the first fight. In the tenth it is torture. A sound that says the same is best. If you want variety, choose the long version seldom:

```NVGT
string hit_text(int blows) {
	if (blows == 1) return "Your blade finds a gap in the goblin's armour.";
	return "Hit";
}

void main() {
	string report;
	for (int i = 1; i <= 3; i++) report += hit_text(i) + "\n";
	info_box("Messages", "In a fight", report);
}
```

Offer a setting for the amount of speech too: everything, only what is important, or almost nothing. Beginners need the hints, experts turn them off.

### Punctuation is melody

A synthetic voice makes a pause at a comma and a longer one at a period. "Health 50 mana 30 gold 12" runs together. "Health 50, mana 30, gold 12" can be understood. Finish sentences with a period, above all if another one follows.

Signs that only look good, on the other hand, are read out by some screen readers and left out by others, depending on the settings of the player. Avoid rows of dashes, stars around a heading, arrows, and brackets. Words in capital letters may be spelled out letter by letter.

### Numbers

* Round them. "Distance 12" is better than "Distance 12.3846". The function `round` does it, as in `round(distance, 0)`.
* Say the unit if it isn't clear: "3 minutes" and not "3".
* Pay attention to the singular. "1 coins" sounds careless. A small function solves this for the whole game.
* Write large numbers without spaces. "1 000 000" may be read as three numbers.

```NVGT
string amount(int number, string singular, string plural) {
	if (number == 0) return "no " + plural;
	return number + " " + (number == 1 ? singular : plural);
}

string duration(int seconds) {
	if (seconds < 60) return amount(seconds, "second", "seconds");
	string text = amount(seconds / 60, "minute", "minutes");
	if (seconds % 60 > 0) text += " and " + amount(seconds % 60, "second", "seconds");
	return text;
}

void main() {
	alert("Examples", amount(1, "coin", "coins") + ", " + amount(0, "arrow", "arrows") + ", " + duration(125));
}
```

If you intend to translate your game, use the include i18n.nvgt from the beginning. Other languages have other rules for the plural, and it knows how to deal with them.

### Directions and places

Decide on one way to describe directions and keep to it: "left", "ahead" as seen from the player, or "north", "west" on the map. Both at once is confusing. "3 left, 2 ahead" is faster to understand than "on your left at a distance of 3 steps and 2 steps ahead of you".

### Listen to it

Read your texts aloud. Better, play your game with the screen turned off and the voice at the speed that you are used to. After ten minutes you know which messages are too long, because they get on your own nerves first. Then ask someone else to play, somebody who uses a different screen reader.

## Common mistakes

* **`screen_reader_speak()` is used directly in the whole game.** Players without a screen reader then hear nothing. Use `speak()`.
* **A text is spoken in each round of the game loop.** The voice stutters or never gets beyond the first syllable. Only speak when something changes. Remember the last value and compare.
* **Two calls of `speak()` directly after each other.** The second interrupts the first at once. Join the texts, or pass false for the second one.
* **The first message of the game is cut off.** When a window opens, the screen reader announces its title, and this may interrupt your text or be interrupted by it. Give the window a short and meaningful title, wait a few hundred milliseconds before the first message, and offer a key that repeats it.
* **`speak("")` is meant to bring silence.** Use `stop_speech()`. It stops the screen reader and the global voice.
* **Speech from `speak_to_sound()` can't be heard.** The sound was in a local variable, which was destroyed at the end of its function. Keep it in a global variable or in an object that lives long enough. For the same reason, don't create a `tts_voice` inside of a function that ends before the text does.
* **The volume of a voice is set to 100.** The scale goes from -100, which is silent, to 0, which is full volume.

## Where to go from here

* The reference of the Speech Helpers lists everything in speech.nvgt.
* The reference section Text to speech describes the screen reader functions and `tts_voice`.
* Number Speaking (number_speaker.nvgt) and Voiceover (voiceover.nvgt) work with recorded voices.
* The Audio and 3D Spatialization Tutorial explains mixers and positions, which the speaking robots used.

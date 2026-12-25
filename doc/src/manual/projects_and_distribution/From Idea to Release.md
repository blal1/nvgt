# From Idea to Release

The other tutorials explain how to program a game. This page is about everything around it: choosing an idea, finding out early whether it is fun, keeping order in the files, testing with players, writing a manual, publishing, and taking care of the game afterward. It explains the order and the reasons, and names the page of this documentation that has the details.

The example throughout this page is an invented game called Night Ferry: the player steers a ferry through fog, by ear.

## 1. The Idea

Write the idea down in three sentences:

* What does the player do, again and again? "You steer a ferry toward a bell and avoid the rocks."
* What makes it difficult? "The fog horn of other ships covers the bell."
* What does the player hear? "Engine, water against the rocks on the left and right, bells, horns."

If the first sentence contains no verb for the player, it is a story and not yet a game. If you can't answer the third, the game may be hard to play by ear, and it is good to know this before you begin.

Then write a second list: what the game will not have. No online mode, no second ship, no weather in the first version. This list protects you. New ideas come every day, and each one sounds like a small thing. Put them into a file called `ideas.txt` and look at it after the first release.

### How large?

Your first game should be something you can finish in a few weeks. The projects in this section give you an idea of the size: the Card Game Project has about 850 lines with its tests, and the Racing Game Project about 800. It takes longer than typing them, because a large part of the work is trying, listening and changing.

Finishing a small game teaches you things that ten unfinished ones don't: menus, saving, packaging, and reading what strangers think of it.

## 2. The Prototype

A prototype answers one question: is this fun? Everything that doesn't help to answer it is left out. No menu, no title music, no saved games.

For Night Ferry, that is one bell, three rocks and the arrow keys, in a single file. The sounds can be generated with a `tone_synth`, see Making Sounds Without Files. Don't look for beautiful sounds yet. If the game is only interesting with good sounds, they hide a problem.

Play it on several days. Then decide:

* **It is fun:** Go on, but write the real program from the beginning, and copy only what is good. A prototype is allowed to be messy because it will be thrown away.
* **It isn't fun, but there is something in it:** Change one thing and try again.
* **It isn't fun:** Stop. You have lost a few evenings and not a year.

Let somebody else try it at this point, too. You know what each sound means, since you made it.

## 3. The Plan

Now write down the game in one or two pages. Not for others, but to find the holes. Useful questions are:

* How does a game begin and end? What happens after winning and after losing?
* Which sounds are needed? Make a list with the file name, the meaning, and whether it loops. Two sounds with a similar meaning should sound similar, and two with a different meaning must not.
* Which keys are used? Can they all be reached, and does a screen reader use one of them itself?
* What is saved, and when?
* How does a new player learn all this?

Designing Accessible Audio Games deals with these questions in detail and has a checklist.

Then divide the work into steps so that the game can be played after each of them. "Program all enemies" is a bad step, because for weeks there is nothing to try. "One rock that can sink the ferry" is a good one.

A possible order for Night Ferry:

1. Steering, the bell, and rocks. The trip has a beginning and an end.
2. Points and several trips.
3. Other ships.
4. Menu, instructions and settings.
5. Saved records.
6. Final sounds and music.
7. Release.

Settings and menus come in the middle and not at the end. They always take longer than expected, and testers need them.

## 4. Order in the Files

A single script is fine up to about a thousand lines. After that, divide it by subject:

```
night_ferry/
	night_ferry.nvgt
	rules.nvgt
	ferry_sounds.nvgt
	ferry_menu.nvgt
	test_rules.nvgt
	.nvgtrc
	readme.txt
	changes.txt
	ideas.txt
	sounds/
```

* `night_ferry.nvgt` contains `main` and little else. It includes the others.
* `rules.nvgt` contains the game without speech, sound and keys. `test_rules.nvgt` includes only this file and tests it.
* The names begin with something of your own. A file called `menu.nvgt` in your folder would be found before the include of the same name that comes with NVGT, and the error messages would be confusing.
* `.nvgtrc` contains the settings for compiling, such as the name and version.
* The original recordings of your sounds are best kept in another folder outside of the project, together with a note where each one comes from and what its license allows. You will need this list for the release.

Object Oriented Programming for Games shows how to divide a larger program into classes. The projects for cards, rhythm, racing and text in this section all keep rules and interface apart, so you can see what this looks like in practice.

### Keeping old versions

Sooner or later you will break something and wish you had yesterday's version. Use a version control system such as git. It remembers each state that you commit, with a sentence about what you changed, and shows the difference between any two of them. It works well with a screen reader, because it can be used entirely from the command line.

Commit after every small step that works. The sentence should say why: "Rocks are quieter, because they covered the bell" helps you in a year, "changes" doesn't.

And make a backup on another device or server. A single disk is not a safe place for a year of work.

## 5. Testing

There are three kinds of tests, and each finds something else.

**The program tests itself.** Rules can be checked without playing. The Card Game Project plays 500 matches in a few seconds and counts the cards after each step. Debugging and Testing Your Game explains how to write such tests. Run them before each release, and whenever you have changed a rule.

**You test the program.** Before a release, go through a list, always the same one:

* Start the game with no saved files, as a new player does.
* Start it with the saved files of the last version.
* Press escape everywhere, and also keys that make no sense.
* Switch to another window and back while the game is running.
* Lose. Developers forget this one, because they are good at their own game.
* Try it with another screen reader if you can, and with a synthesizer voice without one.

**Players test the game.** You can't do this yourself, however long you try. You know where the rocks are.

### Working with testers

Ask three to five people. Some should know audio games well, and at least one shouldn't.

Give them a debug build, made with `nvgt -C night_ferry.nvgt`. If the game crashes, the error message then contains the file and the line. Debugging and Testing Your Game shows how to write such messages into a file that testers can send you.

Ask questions that can't be answered with yes or no. "Did you like it?" gets a polite answer. Better ones are:

* What did you think you had to do in the first minute?
* When did you stop, and why?
* Which sound did you not understand?
* What did you try that didn't work?

If you can be there while they play, say nothing. It is hard to watch somebody search for a key that you could name, but you won't be there to help the others either.

When testers suggest solutions, listen for the problem behind them. "The rocks should be slower" may mean that they can't hear them early enough. If several people have the same problem, it is a problem of the game, whatever you think of the solution.

## 6. The Manual

The best manual is the one nobody needs. Explain the game while it is being played, and make keys available with F1. Still, a text file belongs to the game, because players look into it before they start, and when they are stuck.

Keep it short and in this order:

1. What the game is about, in two sentences.
2. How to start it, and what is needed: the system, headphones, a screen reader or not.
3. How a round is played.
4. All keys, as a list with one key per line.
5. Tips, if there are any.
6. What to do when something doesn't work, and how to reach you.
7. Credits: sounds, music, testers, and the licenses that require a mention.

Use plain text or simple HTML with headings, so that players can jump from section to section. Give the version number near the top.

Let somebody who doesn't know the game read the manual and then play. Each question they ask is a sentence that is missing.

## 7. The Version Number

Every copy that leaves your computer needs a number of its own, even if it only goes to one tester. Otherwise, you will look for a mistake that you have already corrected.

A common form is three numbers, such as 1.4.2:

* The last one goes up when you have only corrected mistakes.
* The middle one goes up when there is something new.
* The first one goes up for a big change, for example when old saved games can't be used any more. Try to avoid this. The include `save_game.nvgt` can convert the saved games of an old version.

Write the number in one place in the program, show it in the main menu or in the title of the window, and set `product_version` in `.nvgtrc` for the systems that display it.

Note each change in `changes.txt` at the moment you make it, in words that a player understands: "The bell can now be heard from further away" and not "Changed max distance in ferry_sounds.nvgt". On the day of the release, this list is finished.

## 8. Building the Release

Compiling Your Project for Distribution explains this step completely. In short, the lines at the top of the main script tell which files belong to the game:

```
#pragma asset "sounds"
#pragma document "readme.txt"
#pragma document "changes.txt"
```

And `.nvgtrc` contains the rest:

```
[build]
product_name = Night Ferry
product_identifier = com.example.nightferry
product_version = 1.0.0
```

Then compile once for each system:

```
nvgt -c -p windows night_ferry.nvgt
nvgt -c -p linux night_ferry.nvgt
nvgt -c -p mac night_ferry.nvgt
nvgt -c -p android night_ferry.nvgt
```

* You can compile for another system than your own, but you can't try the result there. Don't publish a version that nobody has started. Ask a tester with this system.
* A game for Android needs a way to be played without a keyboard. See Making Games for Phones and Touch Screens. It also has to be signed, and you need the same keystore for every update, so make a backup of it.
* NVGT doesn't sign applications for macOS and iOS. Without a signature, the system warns the players or refuses to start the game, so explain in the manual what to do, or use Apple's tools. Releasing for macOS and iOS shows both ways.
* If you don't want players to see the sounds as files, put them into a pack, see the Pack Files and Security Tutorial. If you want to sell the game, read Registration Keys and Protecting a Game, especially the part about what is really possible.

Now act as if you were a player. Copy the package to another computer without NVGT, or at least to another folder. Extract it, read the manual, start the game, play it, save, close it and start it again. The most common mistake of a first release is a missing sound file, and it is only noticed there.

## 9. Publishing

You need a place for the download and a page that describes the game. The page answers these questions before somebody downloads anything:

* What kind of game is it, and what do you do in it?
* For which systems is it, how large is it, and what does it cost?
* In which languages is it?
* Which version is it, and what is new?
* How can players reach you?

A short recording of somebody playing says more about an audio game than any description. Give it a sentence of explanation, because listeners don't know the sounds yet.

Make sure the page itself is accessible: real headings, link texts such as "Download Night Ferry 1.0 for Windows" instead of "click here", and no information that is only in a picture.

Put a checksum beside the download if you can. Players can then check that the file is complete and hasn't been changed. `string_hash_sha256(file_get_contents("night_ferry.zip"))` calculates it, and Files and Streams in Depth explains what such a hash can do.

Keep all released versions, together with the state of the source code from which each was built. In git, a tag does this. If a mistake appears in 1.1, you will want to compare with 1.0.

Don't publish on the evening before a holiday. The first two days bring the most reports, and you should have time for them.

## 10. After the Release

### Reports

Answer every report, even if only with "thank you, I will look at it". People who get an answer write again, and they are the best testers you will ever have.

Keep a list of the known problems with three entries for each: what happens, how to make it happen, and how bad it is. Work on it in this order:

1. The game crashes or destroys saved data.
2. Something can't be finished.
3. Something is confusing or annoying.
4. Wishes.

When you correct a mistake in the rules, first write a test that shows it. Then you know when it is gone, and that it won't return in the next version.

### Updates

Players should find out that there is a new version, but the game shouldn't decide for them. The simplest solution is a text file on your web site. Its first line is the number of the newest version, and the rest says what is new:

```
1.5.0
Two new harbors, and the bell is easier to hear.
```

The game reads this file, compares the numbers, and tells the player:

```NVGT
#pragma console
const string game_version = "1.4.0";

// Returns 1 if a is newer than b, -1 if it is older, and 0 if both are the same.
int compare_versions(string a, string b) {
	string[]@ left = a.split(".");
	string[]@ right = b.split(".");
	for (uint i = 0; i < left.length() or i < right.length(); i++) {
		int x = i < left.length() ? parse_int(left[i]) : 0; // 1.4 is the same as 1.4.0.
		int y = i < right.length() ? parse_int(right[i]) : 0;
		if (x != y) {
			return x > y ? 1 : -1;
		}
	}
	return 0;
}

// Looks at the answer of the server: the first line is the newest version, the rest says what is new.
// Returns a message for the player, or an empty string if there is nothing to say.
string read_update_file(string text) {
	string[]@ lines = text.replace("\r", "").split("\n");
	string newest = lines[0].trim_whitespace();
	if (!newest.replace(".", "").is_digits() or compare_versions(newest, game_version) <= 0) {
		return ""; // No newer version, or not the file we expected.
	}
	lines.remove_at(0);
	return "Version " + newest + " is available. " + join(lines, " ").trim_whitespace();
}

void main() {
	println(compare_versions("1.10", "1.9")); // 1
	println(compare_versions("1.4", "1.4.0")); // 0
	println(read_update_file("1.5.0\nTwo new harbors, and the bell is easier to hear."));
}
```

Comparing the texts directly would be wrong: "1.10" comes before "1.9" in the alphabet, but it is the newer version. So the parts are compared as numbers.

The function also checks whether the first line looks like a version at all. If your web site disappears one day, the server perhaps answers with a page in HTML, and the players shouldn't hear that.

The Networking Cookbook shows how to request a file in the background, so that the menu doesn't stand still while the game waits for the server. If there is no connection, say nothing. A game for one player has to work without the internet. And let players switch the question off, because each request tells your server that somebody is playing.

Don't let the game download and start a program by itself unless you know exactly how to check that it comes from you. Opening the web page with `urlopen` is safer and enough for most games.

### Old saved games

Before each update, load saved games from all older versions. Nothing makes players angrier than losing their progress. Keep a few of these files in your project as test data.

### The end

At some point you will stop working on the game. This is normal. Release a last version in which the known problems are corrected, make sure that it doesn't need a server of yours, and say on the page that no updates are planned. If you like, publish the source code, so that others can learn from it or go on.

## A Checklist for the Release

* All tests pass.
* The version number is new, in the program, in `.nvgtrc`, in the manual and on the web page.
* `changes.txt` is complete.
* The game starts without saved files, and with those of the last version.
* The package was extracted and played on a computer without NVGT.
* All sounds are included, and their licenses allow it.
* The licenses of the libraries are included, see the end of Compiling Your Project for Distribution.
* The manual names all keys and a way to reach you.
* The source code of this version is saved in two places.

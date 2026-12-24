# Game Programming in Practice Part I: Memory Train

This is the first of three tutorials in which you build a complete game from an empty file. The game is called **Memory Train**: the computer plays a growing series of tones, and you have to play it back from memory. You need no programming experience. If a word such as "function" or "variable" is new to you, it is explained when it first comes up, and the AngelScript Language Reference in this manual covers each of them in more depth.

The series follows the plan of the *Game Programming in Practice* tutorials that came with BGT, the engine that inspired NVGT. The games are the same, but the code uses NVGT's own classes. Notes for BGT users point out where the two engines differ.

## 1. An Overview of the Game Creation Process

A game starts as an idea that fits in a sentence or two. Write that sentence down before anything else. Weeks later, when you wonder whether a new feature belongs in the game, it is the sentence you compare the feature with.

Between the idea and the finished game lie several kinds of work:

* **Gameplay design** decides the rules. What can the player do? What makes the game harder? How does it end, and how is the score worked out? For a card game, this would be the number of cards, the value of each suit, and the number of players. None of it requires code or sound.
* **Story design** decides who and where the player is, if the game has a story at all.
* **Sound design** decides what the player hears. In an audio game this is also the whole user interface, so every fact the player needs must have a sound or a spoken message.
* **Implementation** turns the rules into a program.
* **Testing** finds out whether the program does what the rules say, and whether the rules are any fun.

In a team, different people do these jobs. If you work alone, you do all of them, and it still pays to keep them apart. When you know the rules before you start to code, you only have to think about one problem at a time.

The work goes around in circles. You build a rough version, called a prototype, play it, notice what is wrong, change the design, and build again. Once you are happy with it, a few people you know test it (alpha testing), and then a larger group of volunteers (beta testing). Listen to them carefully: you know how your game is meant to be played, and they don't.

## 2. Designing Memory Train

The idea in one sentence:

> The player repeats sequences of tones, which get one tone longer each time.

That is not yet enough to program from, so let us fill in the rules.

* There are four tones, and each belongs to one arrow key.
* The computer picks a tone at random and plays it. The player answers by pressing the matching arrow key.
* The computer then plays the same tone again, followed by a second random one. The player repeats both, in order.
* This goes on, one tone more in every round, until the player presses a wrong key or hesitates too long.
* The game then plays an error sound and announces the score, which is the length of the longest sequence repeated correctly.
* After every five tones, the computer plays a little faster.

Playing an example through on paper is a good way to find gaps in the rules:

* The computer plays up. The player presses up.
* The computer plays up, left. The player presses up, left.
* The computer plays up, left, left. The player presses up, left, left.
* The computer plays up, left, left, down. The player presses up, then right. That is a mistake.
* The score is 3, because three tones were the longest sequence without a mistake.

The example raises a question: how does the player learn which tone belongs to which key? Losing the first few games just to find out would be annoying. So we add a practice mode, where the arrow keys play their tones and nothing can go wrong. And since there are now two things to choose from, we need a menu, which we will give some background music.

### Exercise: Sound List

Go through the design again and list every sound the game needs. Then compare your list with this one.

**Solution:**

* Four tones: `1.wav`, `2.wav`, `3.wav` and `4.wav`
* A sound for a mistake: `error.wav`
* Music for the menu that can be looped: `music.wav`

If you have sounds of your own, give them these names. If not, NVGT can make placeholders for you. Section 3.1 shows how.

## 3. Implementing Memory Train

### 3.1 Preparations

1. Install NVGT if you haven't done so yet.
2. Create a new, empty folder for the game.
3. In that folder, create a text file called `make_sounds.nvgt` with the following content, and run it once. It uses the `tone_synth` class to write the six sound files into the folder. You don't need to understand this script yet.

```NVGT
// Writes the placeholder sounds for Memory Train into the current folder.
void beep(string filename, double frequency, int length, int waveform, double volume) {
	tone_synth synth;
	synth.waveform_type = waveform; // 1 sawtooth, 2 square, 3 sine, 4 triangle.
	synth.volume = volume; // In decibels, 0 is the loudest.
	synth.set_edge_fades(5, 60); // Fade in and out, in milliseconds.
	synth.freq_ms(frequency, length);
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void make_music(string filename) {
	tone_synth synth;
	synth.waveform_type = 4;
	synth.volume = -12;
	synth.tempo = 120; // Beats per minute.
	string[] tune = {"C3", "G3", "E4", "G3", "A2", "E3", "C4", "E3"};
	for (uint i = 0; i < tune.length(); i++) {
		synth.note(tune[i], 0.5); // Half a beat. This does not move the cursor...
		synth.rest(0.5); // ...so step over the note before writing the next one.
	}
	if (!synth.write_wave_file(filename)) alert("Error", "Could not write " + filename);
}

void main() {
	beep("1.wav", 262, 400, 3, -6); // Left arrow.
	beep("2.wav", 330, 400, 3, -6); // Down arrow.
	beep("3.wav", 392, 400, 3, -6); // Right arrow.
	beep("4.wav", 523, 400, 3, -6); // Up arrow.
	beep("error.wav", 98, 700, 1, -10);
	make_music("music.wav");
	alert("Done", "The sounds are ready.");
}
```

4. Create a second, empty text file called `memory_train.nvgt`. This will be the game.

To run a script, press Enter on it in your file manager if `.nvgt` files are associated with NVGT, or type `nvgt memory_train.nvgt` in a terminal.

Some editors, such as Notepad, add `.txt` to the name of a new file. To prevent this, type the name in quotes when saving, or choose "All files" as the type.

You are free to replace the placeholders with better sounds later. NVGT also loads `.ogg`, `.mp3` and `.flac` files. If you use one of these, change the name in the script too.

### 3.2 The Smallest Possible NVGT Script

A script is made of **functions**. A function is a named piece of code that does one job. It can ask other functions to do part of that job, which is known as **calling** them. The caller waits until the function it called is finished, and then carries on where it left off. It is like sending someone out for bread while you are cooking: you can't make the sandwiches until they come back.

When it is finished, a function may hand a result back to its caller. This is the **return value**, the bread in our comparison.

This is the shortest script that NVGT will run:

```NVGT
void main() {
}
```

It defines one function, called `main`, that does nothing. The word `void` in front of it means that it has no return value. The name matters: NVGT starts every script by calling `main`, and the script ends when `main` does. Everything between the braces is the body of the function.

### 3.3 A Script That Does Something

**Exercise:** Look up the function `alert` in the reference, in the User Interface section. Then write a script which shows a message box with the title "Important Information" and a message that introduces you as a programmer.

One solution is:

```NVGT
void main() {
	alert("Important Information", "Hello, I am Sam, and I am a programmer.");
}
```

The line in the middle is a **function call**. After the function's name come its **arguments** in parentheses, separated by commas: here the title and the message. The line ends with a semicolon, as nearly every instruction does.

Instructions are carried out from top to bottom. Add a second call, and the second box appears once the first is closed:

```NVGT
void main() {
	alert("Important Information", "Hello, I am Sam, and I am a programmer.");
	alert("One more thing", "I have just written my second instruction.");
}
```

### 3.4 Making Decisions

A game has to react to the player. The simplest way to get an answer from someone is the function `question`, which shows a box with a Yes and a No button. According to the reference, it returns 1 for yes and 2 for no.

To do something with that answer, we have to keep it somewhere. That is what a **variable** is for: a named place that holds a value. This script stores the answer in a variable called `answer`, and then shows it:

```NVGT
void main() {
	int answer;
	answer = question("A personal question", "Do you talk to your computer?");
	alert("Thank you", "Your answer was number " + answer + ".");
}
```

The word `int` means that the variable holds an integer, which is a whole number. The `=` sign puts the value on its right into the variable on its left.

The `+` sign glues the pieces of text and the number together. With two numbers, the same sign would add them up.

Now we can let the script take a different path for each answer:

```NVGT
void main() {
	int answer = question("A personal question", "Do you talk to your computer?");
	if (answer == 1) {
		alert("Good", "It gets lonely in here.");
	} else if (answer == 2) {
		alert("I see", "Then who typed this script?");
	} else {
		alert("Odd", "You managed to choose neither yes nor no.");
	}
}
```

Three things to remember:

* The condition after `if` is always in parentheses. There is no semicolon after it.
* `==` asks whether two values are equal, while `=` stores a value. Mixing them up is one of the most common mistakes there is.
* The braces may be left out if a branch has only one instruction. Write them anyway. Sooner or later you will add a second instruction, and without the braces it would not belong to the branch.

**Exercise:** We will also use the loops `while`, `do` and `for`. Read about them in the AngelScript Language Reference if you haven't met them before.

### 3.5 A Menu for Memory Train

NVGT comes with a set of scripts you can use in your own, known as includes. One of them, `menu.nvgt`, provides a menu which is operated with the arrow keys, speaks through the player's screen reader if there is one, and lets the player jump to an item by its first letter.

A menu is an **object**. An object bundles data with the functions that work on it. The data are its **properties**, the functions its **methods**, and you reach both by writing the object's name, a dot, and the name of the property or method. What properties and methods an object has is determined by its type, which is called its **class**.

```NVGT
#include "menu.nvgt"

void main() {
	show_window("Memory Train");
	menu m;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.wrap = true;
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");
	int choice = m.run();
	alert("Your choice", "The menu returned " + choice + ".");
}
```

* `#include "menu.nvgt"` makes the `menu` class available.
* `show_window` opens the game's window. There is nothing to see in it, but only a window can receive key presses, so every game needs one.
* `menu m;` creates an object of the class `menu` and names it `m`.
* `intro_text` is what the menu says when it opens. With `wrap` set to true, moving down from the last item leads back to the first.
* `add_item` adds an item to the end of the menu.
* `run` lets the player use the menu, and returns the position of the item they chose. Positions start at 0, so "Start game" is 0 and "Exit game" is 2. If the player presses escape, the result is -1.

Counting from zero takes some getting used to, but nearly everything in NVGT does it.

> **BGT note:** BGT's `dynamic_menu` counted from 1 and returned 0 for escape. If you are porting an old script, the include `bgt_dynamic_menu.nvgt` still behaves that way. For a new game, use `menu.nvgt`.

**Exercise:** Suppose a script contains the line `file saved_game;`. Look up the `file` class in the reference. Which of these lines are correct?

* `saved_game.open("test.dat", "w");`
* `saved_game.print("Hello, world!");`
* `saved_game.write("Hello again!");`
* `saved_game.close();`
* `saved_game.open("test2.dat");`

**Solution:** The first, third and fourth. A file has no method called `print`, and `open` also needs to be told whether you want to read or write.

### 3.6 Sound and Speech

A sound is an object of the class `sound`. Its `load` method reads a sound file, and `play` starts it. This script plays the menu music once:

```NVGT
void main() {
	show_window("Sound test");
	sound music;
	if (!music.load("music.wav")) {
		alert("Error", "The music could not be loaded.");
		return;
	}
	music.volume = -10;
	music.play();
	while (music.playing) {
		wait(5);
	}
}
```

* `load` returns true if it worked. The `!` means "not", so the message appears if loading failed. If you ignore the result, a misspelled file name leads to silence and nothing else, and in an audio game that is hard to track down.
* `volume` is measured in decibels. 0 is the loudest, and -100 is silence.
* `play` returns at once, while the sound goes on in the background. If the script ended here, the sound would be cut off, so the loop waits for as long as `playing` is true.
* `stop` ends the sound, `play_looped` repeats it until it is stopped, and `play_wait` does the waiting for you.

To make the game talk, we use an object of the class `tts_voice`. Its method `speak` starts to speak and returns at once. `speak_wait` returns when the text has been spoken.

### 3.7 Time

Our game has to notice when the player takes too long. For this there is the class `timer`. A timer starts running when it is created. Its property `elapsed` tells you how many milliseconds have gone by, and `restart` sets it back to zero.

You have already met the function `wait`, which does nothing for the given number of milliseconds. Every loop that waits for something needs a call to it. It gives other programs a turn, and it is also the moment at which NVGT finds out about key presses. A loop without `wait` never notices the keyboard and uses all the processing power it can get.

Don't use `wait` to measure time, though. A `wait(5)` can take somewhat longer than 5 milliseconds, and in a loop these small errors add up. Use a timer.

### 3.8 Keyboard Input

There are two basic ways to ask about a key:

* `key_down(KEY_LEFT)` is true for as long as the left arrow is held down.
* `key_pressed(KEY_LEFT)` is true once for every press. Ask again right afterwards, and the answer is false until the key has been released and pressed again.

Memory Train is about single presses, so we will use `key_pressed`. The names of all keys are listed in the appendix, under Key Codes and Constants.

### 3.9 The `main` Function

Now we know enough to write the main function. It has to:

1. Load the six sounds.
2. Set up the menu.
3. Show the window and greet the player.
4. Run the menu again and again, and start whatever the player chooses.
5. Say goodbye once they choose to leave.

Two of the menu items lead to parts of the game that don't exist yet. NVGT won't run a script that calls a missing function, so we write placeholders for them. This is a useful habit: the script can be run and tested at every stage, and you never have to look for a mistake in more than the last few lines you wrote.

Put this into `memory_train.nvgt` and try it:

```NVGT
#include "menu.nvgt"

// Sound objects.
sound music;
sound error_sound;
sound[] tone(4); // The four tones used for sequences.
tts_voice voice; // Speaks every message in the game.

void main() {
	// Load the four tones: 1.wav, 2.wav, 3.wav and 4.wav.
	for (uint i = 0; i < tone.length(); i++) {
		load_sound(tone[i], (i + 1) + ".wav");
	}
	load_sound(error_sound, "error.wav");
	load_sound(music, "music.wav");

	// Set up the menu.
	menu m;
	m.wrap = true;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");

	// Show the game window and speak a welcome message.
	show_window("Memory Train");
	voice.speak_wait("Welcome to Memory Train!");

	music.play_looped();
	int choice; // The position of the chosen item, or -1 for escape.
	do {
		m.automatic_intro = true; // Speak the introduction again every time.
		choice = m.run();
		if (choice == 0) {
			music.stop();
			play_round();
			music.play_looped();
		} else if (choice == 1) {
			music.stop();
			keyboard_practice();
			music.play_looped();
		}
	} while (choice != -1 and choice != 2);

	music.stop();
	voice.speak_wait("Thanks for playing.");
}

// Loads a sound, or explains what is missing and quits.
void load_sound(sound@ s, string filename) {
	if (!s.load(filename)) {
		alert("Memory Train", "The sound file " + filename + " could not be loaded.");
		exit();
	}
	s.volume = -10;
}

// Placeholders. We will replace these two functions in the next sections.
void play_round() {
	voice.speak_wait("The game is not written yet.");
}

void keyboard_practice() {
	voice.speak_wait("Keyboard practice is not written yet.");
}
```

Some of this is new.

The variables at the top are defined outside of any function. They are **global**, which means that all functions can use them. A variable defined inside a function is **local**: it exists only while that function runs.

`sound[] tone(4);` defines an **array**, a numbered row of variables of the same type. This one holds four sounds, `tone[0]` to `tone[3]`. Because they have numbers, a `for` loop can load them all, and later we can say "play tone number `i`" without having to care which one it is. The file names start at 1, hence the `i + 1`.

Loading a sound takes the same steps every time, so they have a function of their own. `load_sound` receives the sound to load as a `sound@`. The `@` stands for a **handle**, which refers to an existing object instead of copying it. The function works on the very sound you pass to it. If the file is missing, it says so and calls `exit`, which ends the program.

A `do` loop checks its condition at the end, so its body runs at least once. That suits a menu: we have to show it before we can know whether the player wants to leave.

A menu speaks its introduction only the first time. Setting `automatic_intro` to true before every run makes it do so again after each game.

### 3.10 Keyboard Practice

Practice mode listens for the arrow keys and plays their tones until the player presses escape. Replace the placeholder `keyboard_practice` with these two functions:

```NVGT
void keyboard_practice() {
	voice.speak_wait("Press the arrow keys to find out which key generates which tone.");
	voice.speak_wait("Press escape to stop practicing.");
	while (!key_pressed(KEY_ESCAPE)) {
		int input = read_arrow_key();
		if (input >= 0) {
			play_tone(input);
		}
		wait(5);
	}
}

// Returns the number of the tone that belongs to the arrow key which was just pressed, or -1.
int read_arrow_key() {
	if (key_pressed(KEY_LEFT)) {
		return 0;
	} else if (key_pressed(KEY_DOWN)) {
		return 1;
	} else if (key_pressed(KEY_RIGHT)) {
		return 2;
	} else if (key_pressed(KEY_UP)) {
		return 3;
	}
	return -1;
}
```

The arrow keys will be needed again in the game itself. So instead of dealing with them right in the practice loop, we give the job to a function which turns a key press into a tone number. It returns -1 if no arrow key was pressed. This works because -1 can never be the number of a tone.

The script won't run until we have added `play_tone`, which is next.

### 3.11 Playing a Tone

```NVGT
void play_tone(int i) {
	tone[i].stop();
	tone[i].play();
}
```

Why the call to `stop`? If the same key is pressed twice in quick succession, the tone may still be playing. Stopping it first makes it start from the beginning. Without this, two quick presses would sound like one.

Run the script now. Keyboard practice should work.

### 3.12 Playing the Game

Next, replace the placeholder `play_round`:

```NVGT
void play_round() {
	int[] sequence; // The running sequence. It starts out empty.
	int score = 0; // The length of the longest sequence repeated so far.
	float time_between_tones = 500; // In milliseconds. This shrinks as the player gets better.
	float time_between_inputs = 2000; // The longest the player may hesitate, in milliseconds.

	while (true) {
		// Add one random tone, then play everything from the start.
		sequence.insert_last(random(0, 3));
		output_sequence(sequence, time_between_tones);

		if (!input_sequence(sequence, time_between_inputs)) {
			break; // A mistake, a timeout or the escape key.
		}
		score = sequence.length();

		// Every five tones mastered, speed up by ten percent, down to 150 milliseconds.
		if (score % 5 == 0) {
			time_between_tones *= 0.9;
			if (time_between_tones < 150) {
				time_between_tones = 150;
			}
		}
		pause_for(1000); // Let the player catch their breath.
	}
	voice.speak_wait("Your final score was " + score + ".");
}

// Waits for the given number of milliseconds.
void pause_for(int milliseconds) {
	timer clock;
	while (clock.elapsed < milliseconds) {
		wait(5);
	}
}
```

This function contains the rules from our design, and leaves the details to two other functions: `output_sequence` plays the tones, and `input_sequence` lets the player repeat them. We will write both in a moment.

The sequence is an array that starts out empty. `insert_last` appends an element to it, and `random(0, 3)` returns 0, 1, 2 or 3.

`while (true)` would go on forever. The way out is `break`, which leaves the loop at once. We reach it when `input_sequence` returns false. The score is updated only after a sequence has been repeated, so when the loop ends, it is the length of the last sequence without a mistake.

The `%` operator gives the remainder of a division. `score % 5` is 0 for 5, 10, 15 and so on, which is how we find every fifth round. `time_between_tones *= 0.9` is short for `time_between_tones = time_between_tones * 0.9`. It is a `float`, a number that can have a fractional part. The lower limit of 150 milliseconds keeps the tones from running into each other.

### 3.13 Playing a Sequence

```NVGT
void output_sequence(int[]@ sequence, float time_between_tones) {
	for (uint i = 0; i < sequence.length(); i++) {
		if (i > 0) { // No pause before the first tone.
			pause_for(time_between_tones);
		}
		play_tone(sequence[i]);
	}
	// Let the last tone finish.
	while (tone[sequence[sequence.length() - 1]].playing) {
		wait(5);
	}
}
```

The loop goes through the array and plays each tone, with a pause before every tone except the first. The pause starts when the tone does, not when it ends.

At the end, the function waits for the last tone to finish. If it returned sooner, the player's time would already be running while the computer is still playing.

### 3.14 Testing the Player's Memory

```NVGT
// Returns true if the player repeated the whole sequence, false if the game is over.
bool input_sequence(int[]@ sequence, float time_between_inputs) {
	timer clock;
	for (uint i = 0; i < sequence.length(); i++) {
		clock.restart();
		int input = -1; // Nothing pressed yet.
		while (input == -1 and clock.elapsed < time_between_inputs) {
			if (key_pressed(KEY_ESCAPE)) {
				return false;
			}
			input = read_arrow_key();
			wait(5);
		}
		// After a timeout, input is still -1, which never matches a tone.
		if (input != sequence[i]) {
			error_sound.play_wait();
			return false;
		}
		play_tone(input);
	}
	return true;
}
```

For each tone in the sequence, the inner loop runs until the player presses an arrow key or the time is up. Then there are three possibilities:

* The key was right. Its tone is played as a confirmation, and the outer loop moves on to the next tone.
* The key was wrong. The error sound is played, and the function returns false.
* No key was pressed. Then `input` is still -1, which isn't equal to any tone, so this case is dealt with in the same way as a wrong key.

Escape ends the round as well, but without the error sound, because leaving isn't a mistake.

If the loop gets through the whole sequence, every key was right, and the function returns true.

### 3.15 Putting It All Together

This is the complete game. If yours doesn't work, compare it with this one:

```NVGT
#include "menu.nvgt"

// Sound objects.
sound music;
sound error_sound;
sound[] tone(4); // The four tones used for sequences.
tts_voice voice; // Speaks every message in the game.

void main() {
	// Load the four tones: 1.wav, 2.wav, 3.wav and 4.wav.
	for (uint i = 0; i < tone.length(); i++) {
		load_sound(tone[i], (i + 1) + ".wav");
	}
	load_sound(error_sound, "error.wav");
	load_sound(music, "music.wav");

	// Set up the menu.
	menu m;
	m.wrap = true;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");

	// Show the game window and speak a welcome message.
	show_window("Memory Train");
	voice.speak_wait("Welcome to Memory Train!");

	music.play_looped();
	int choice; // The position of the chosen item, or -1 for escape.
	do {
		m.automatic_intro = true; // Speak the introduction again every time.
		choice = m.run();
		if (choice == 0) {
			music.stop();
			play_round();
			music.play_looped();
		} else if (choice == 1) {
			music.stop();
			keyboard_practice();
			music.play_looped();
		}
	} while (choice != -1 and choice != 2);

	music.stop();
	voice.speak_wait("Thanks for playing.");
}

// Loads a sound, or explains what is missing and quits.
void load_sound(sound@ s, string filename) {
	if (!s.load(filename)) {
		alert("Memory Train", "The sound file " + filename + " could not be loaded.");
		exit();
	}
	s.volume = -10;
}

void keyboard_practice() {
	voice.speak_wait("Press the arrow keys to find out which key generates which tone.");
	voice.speak_wait("Press escape to stop practicing.");
	while (!key_pressed(KEY_ESCAPE)) {
		int input = read_arrow_key();
		if (input >= 0) {
			play_tone(input);
		}
		wait(5);
	}
}

// Returns the number of the tone that belongs to the arrow key which was just pressed, or -1.
int read_arrow_key() {
	if (key_pressed(KEY_LEFT)) {
		return 0;
	} else if (key_pressed(KEY_DOWN)) {
		return 1;
	} else if (key_pressed(KEY_RIGHT)) {
		return 2;
	} else if (key_pressed(KEY_UP)) {
		return 3;
	}
	return -1;
}

void play_tone(int i) {
	tone[i].stop();
	tone[i].play();
}

void play_round() {
	int[] sequence; // The running sequence. It starts out empty.
	int score = 0; // The length of the longest sequence repeated so far.
	float time_between_tones = 500; // In milliseconds. This shrinks as the player gets better.
	float time_between_inputs = 2000; // The longest the player may hesitate, in milliseconds.

	while (true) {
		// Add one random tone, then play everything from the start.
		sequence.insert_last(random(0, 3));
		output_sequence(sequence, time_between_tones);

		if (!input_sequence(sequence, time_between_inputs)) {
			break; // A mistake, a timeout or the escape key.
		}
		score = sequence.length();

		// Every five tones mastered, speed up by ten percent, down to 150 milliseconds.
		if (score % 5 == 0) {
			time_between_tones *= 0.9;
			if (time_between_tones < 150) {
				time_between_tones = 150;
			}
		}
		pause_for(1000); // Let the player catch their breath.
	}
	voice.speak_wait("Your final score was " + score + ".");
}

// Waits for the given number of milliseconds.
void pause_for(int milliseconds) {
	timer clock;
	while (clock.elapsed < milliseconds) {
		wait(5);
	}
}

void output_sequence(int[]@ sequence, float time_between_tones) {
	for (uint i = 0; i < sequence.length(); i++) {
		if (i > 0) { // No pause before the first tone.
			pause_for(time_between_tones);
		}
		play_tone(sequence[i]);
	}
	// Let the last tone finish.
	while (tone[sequence[sequence.length() - 1]].playing) {
		wait(5);
	}
}

// Returns true if the player repeated the whole sequence, false if the game is over.
bool input_sequence(int[]@ sequence, float time_between_inputs) {
	timer clock;
	for (uint i = 0; i < sequence.length(); i++) {
		clock.restart();
		int input = -1; // Nothing pressed yet.
		while (input == -1 and clock.elapsed < time_between_inputs) {
			if (key_pressed(KEY_ESCAPE)) {
				return false;
			}
			input = read_arrow_key();
			wait(5);
		}
		// After a timeout, input is still -1, which never matches a tone.
		if (input != sequence[i]) {
			error_sound.play_wait();
			return false;
		}
		play_tone(input);
	}
	return true;
}
```

### Final Exercises

1. **Tuning:** Play the game a few times. Is two seconds a fair time limit? Is the speed noticeable? Change the numbers until you like the result. This is the part of the work that turns a program into a game.
2. **Difficulty levels:** Add a menu with three levels that differ in the time between tones, the time limit, and how much faster the game gets. `play_round` could receive these values as arguments.
3. **Two players:** Let two players share a keyboard, one with the arrow keys and one with W, A, S and D. The first player presses one key. The second repeats it and adds another. The first repeats both and adds a third, and so on until someone makes a mistake. Write down the rules first. What happens if someone presses a key out of turn?
4. **Screen reader support:** The menu speaks through a screen reader if one is running, but our own messages always use a separate voice. `menu.nvgt` also gives you the function `speak`, which works the way the menu does. Replace `voice.speak_wait` with it. Note that `speak` doesn't wait for the message to end, so you will have to think about what may interrupt what.

In Part II, Windows Attack, several things will happen at the same time.

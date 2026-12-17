# Game Programming in Practice Part I: Memory Train

In this first tutorial we will develop a game called **Memory Train**. No, it will not involve motorized strolls down Memory Lane, and neither will we deal with wagonloads of microchips. This game will train your memory, hence the title.

> Adapted for NVGT from the classic three-part BGT *Game Programming in Practice* tutorial series, updated throughout to use modern NVGT APIs (`show_window`, `menu.nvgt`, `sound`, `tts_voice`, and cross-platform timing).

## 1. An Overview of the Game Creation Process

The story of every game begins with an idea, an initial metaphorical spark in the designer's brain. This is the one creative impulse out of which the entire project evolves. It is vital that we hold on to that initial idea throughout the entire process of designing, implementing, and testing. Only when we hold on to that first creative impulse will we later be able to determine if we are still on track and take corrective measures if it turns out that we are not. Such an initial idea will usually fit into one small paragraph of text, often a single sentence.

Before we dive into programming tasks, let us talk briefly about the process that leads from that initial idea to the finished game. This process involves a number of activities, including gameplay design, story design, sound design, implementation, and testing. For the purposes of describing the game creation process, let us assume that each of these activities is carried out by another person.

The central role is played by the gameplay designer because her job is to create the high-level design of how the game will operate. If we were to design a card game, for instance, the gameplay designer would primarily concern herself with creating the rules of the game. Here are some questions the gameplay designer would need to ask herself: How many cards does the game use? Will it be a trump game? Will there be suits and ranks? How will the score be determined? How long should the typical game take? Will it be possible to play against the computer? Against a human opponent at the same computer? Over the network? All of these questions can be answered without drawing a single picture, without recording a single sound effect, and without writing a single line of code.

In determining the high-level design, the gameplay designer generates the input required by most of the other team members. For example, the programmer needs to know the exact rules of the game in order to be able to translate them into code.

Eventually, the combined effort of programmer and sound designer will culminate in a finished prototype. This is in turn closely inspected by the gameplay designer to ensure that the finished product will meet her expectations. In case the prototype does not live up to the gameplay designer's expectations, the appropriate changes will be performed by the various team members and a new prototype is created. This loop continues until the gameplay designer determines that the resulting prototype is in fact the game she designed. Finally, as with any piece of software, the game will have to go through the various stages of alpha and beta testing to ensure its quality. Alpha testing is performed behind closed doors by a dedicated team of testers, while beta testing is performed by potential players volunteering to give your product a try before it is finally released.

## 2. Designing Memory Train

For this project the initial idea is as follows:

> The objective in our game is to repeat sequences of tones which get more complex as the game progresses.

Here is how it works: The game is played using the arrow keys, and each of the four arrow keys is associated with a specific tone. When the game begins, the computer randomly plays one of the four tones, and the player has to hit the corresponding arrow key. Next, the computer plays that first tone again and then adds a second tone, and the player has to hit the two corresponding arrow keys in sequence. If the player gets it right, the computer adds yet a third tone, and the player has to repeat all three tones in sequence by hitting the corresponding keys. This process continues until the player makes a mistake by either pressing the wrong key or failing to react within a certain amount of time. When the player makes a mistake the computer will play a special sound after which the final score will be announced. The final score is the number of tones which the player was able to repeat in sequence.

Here is an example:

* The computer plays the tone for the up arrow key.
* The player hits the up arrow key.
* The computer plays the tones for up arrow and left arrow, one after the other.
* The player hits up arrow then left arrow.
* The computer plays the tones for up arrow, left arrow, left arrow.
* The player hits up arrow, left arrow, left arrow.
* The computer plays the tones for up, left, left, down.
* The player presses up arrow, right arrow, thereby making a mistake.
* The game ends, and the final score is 3 points because the longest sequence the player successfully repeated consisted of three tones.

A key aspect of successfully playing this game is memorizing which arrow key is tied to which tone. To make this as easy as possible we will implement a keyboard practice mode in which the player can press the arrow keys and listen to the tones they generate without any time constraints. To enter this practice mode, the player selects the appropriate option from a menu. Not only will this make our game look considerably more professional, it will also introduce how to create accessible menus in NVGT. And our menu will also have background music.

### Exercise: Sound List

Reread the game design above and create a list of the sounds the game will contain.

**Solution:**

* Four sounds for the four different tones (`1.wav`, `2.wav`, `3.wav`, `4.wav`)
* An error sound to play when the player makes a mistake (`error.wav`)
* A music loop to play when the menu is active (`music.wav`)

Since this is a tutorial about programming rather than sound design, you will need to create or supply the sounds that you wish to use for the game. NVGT natively supports `.wav`, `.ogg`, `.mp3`, and `.flac` files, so you can substitute `.ogg` if you prefer—just make sure the filenames match the ones in your script.

## 3. Implementing Memory Train

### 3.1 Preparations

Before diving into source code, let us get a few preliminaries out of the way:

1. Ensure NVGT is installed on your computer.
2. Create a new, empty directory for this project, and place the six sound files (`1.wav`, `2.wav`, `3.wav`, `4.wav`, `error.wav`, `music.wav`) inside this directory.
3. Open your favorite text editor and create an empty text file called `memory_train.nvgt` in the newly created directory.

> **Tip:** Some text editors, including Notepad on Windows, may append a `.txt` extension to filenames unless you wrap the filename in double quotes (`"memory_train.nvgt"`) or select **All Files** in the Save dialog.

### 3.2 The Smallest Possible NVGT Script

Every NVGT script contains one or more functions. The word "function" comes from the Latin *functio*, which means "execution" or "performance." In programming, a function is a block of code that performs a well-defined task.

A function, in performing its task, can call other functions to carry out subtasks. The important thing to keep in mind here is that when one function calls another, the calling function is not finished. Several functions may be active at the same time, but only one of them is currently in control. As an example from daily life, suppose the function `get_dressed` calls the function `put_on_socks`. While `put_on_socks` is in control, `get_dressed` is patiently waiting for `put_on_socks` to finish. As soon as that happens, `get_dressed` resumes right after the call to `put_on_socks`.

Once a function finishes it may also return a value to its caller. This is called the function's **return value** (or result).

Here is the smallest possible NVGT script. Although it does nothing at all, it provides the skeleton of every NVGT program, including Memory Train:

```nvgt
void main() {
}
```

This defines a single function called `main`. The word `void` specifies that this function has no return value. The name `main` is special: execution of every NVGT script begins at the opening brace of `main` and ends when `main` reaches its closing brace.

### 3.3 A Script That Does Something

Let us make our script actually do something by placing an instruction between those braces.

**Exercise:** Look up the `alert` function in the Builtin API Reference (under **User Interface**), and modify your script to display a message box with the title `"Important Information"` and the message `"Hello, I am <Your Name>, and I am a programmer."`.

Your script should look like this:

```nvgt
void main() {
	alert("Important Information", "Hello, I am Jane Smith, and I am a programmer.");
}
```

Save the file and run it (for example by running `nvgt memory_train.nvgt` from a terminal, or pressing Enter on `memory_train.nvgt` if `.nvgt` files are associated with NVGT).

The line `alert("Important Information", "Hello, I am Jane Smith, and I am a programmer.");` is a **function call**. The function being called is `alert`, and the calling function is `main`. We pass two pieces of information inside the parentheses—a title and a message—called **arguments** (or parameters), and end the statement with a semicolon.

Now add a second call to `alert`:

```nvgt
void main() {
	alert("Important Information", "Hello, I am Jane Smith, and I am a programmer.");
	alert("How many roads must a man walk down?", "The answer is 42.");
}
```

When you run this script, it displays two message boxes one after the other. As soon as the first `alert` finishes, control returns to `main`, which then calls `alert` a second time.

### 3.4 Making Decisions

Interactive scripts need to make decisions based on what the user does. Look at the following script:

```nvgt
void main() {
	question("A personal question", "Do you believe in the flying spaghetti monster?");
}
```

Instead of a solitary OK button, `question` displays **Yes** and **No** buttons.

**Exercise:** Read the entry for `question` in the **User Interface** section of the Builtin API Reference.

As documented in the reference, `question` returns `1` when the user chooses Yes, `2` when the user chooses No, and `0` if an error occurs. To store that return value, we define a **variable**—a named container for a value that can change:

```nvgt
int answer;
```

Here `int` stands for integer (a whole number without a decimal point), and `answer` is the variable's name. We assign the return value of `question` to `answer` using `=`:

```nvgt
void main() {
	int answer;
	answer = question("A personal question", "Do you believe in the flying spaghetti monster?");
	alert("Thank you!", "Your answer was " + answer + ". See you later.");
}
```

Notice how the `+` operator joins `"Your answer was "`, the integer `answer`, and `". See you later."` into a single **string** (a sequence of characters). Because `+` both adds numbers and concatenates strings depending on context, it is called an **overloaded operator**.

Now let us react differently depending on which button the user clicked, using an `if` / `else if` / `else` statement:

```nvgt
void main() {
	int answer;
	answer = question("A personal question", "Do you believe in the flying spaghetti monster?");
	if (answer == 1) {
		alert("How interesting!", "Thank you for being that honest.");
	} else if (answer == 2) {
		alert("I thought so!", "Now don't tell me the invisible pink unicorn got you first.");
	} else {
		alert("Whoops!", "Something is dreadfully wrong here! Maybe it's the monster taking revenge.");
	}
}
```

Keep these rules in mind:

* The keyword `if` is always followed by a condition in parentheses, and never followed directly by a semicolon before the body.
* Testing whether two values are equal uses the double equals sign `==`, because the single equals sign `=` is reserved for assignment.
* Always enclosing every branch in braces `{ ... }` is a good habit even for single-line branches, because adding a second statement later will never accidentally break the logic.

**Exercise:** What is the single equal sign `=` used for? Also review the `if`, `while`, and `for` statements in the **AngelScript Language Reference** tutorial, as all three will be used below.

### 3.5 A Menu for Memory Train

Now let us return to building Memory Train and give it a proper main menu.

NVGT includes a modern, screen-reader-aware menu class in the bundled include **`menu.nvgt`** (built on top of `audio_form` and `speech.nvgt`). It automatically supports arrow-key navigation, first-letter navigation, wrapping, Escape handling, and both screen readers and TTS.

> **BGT Upgrader Note:** If you are porting an older BGT script directly, NVGT also bundles `bgt_dynamic_menu.nvgt` (`dynamic_menu`), which preserves the 1-based BGT interface (`add_item_tts`, `run(intro, is_tts)`). For new NVGT games, however, `menu.nvgt` is strongly recommended.

Before writing the menu code, let us summarize what we know about **objects**:

* An **object** is a value that bundles variables (**properties**) and functions (**methods**) together inside a single variable.
* An object gets its methods and properties from its **class** (type).
* To access a method or property of an object, write the object name, a dot `.`, and the member name (for example `m.add_item("Start game")`).

Examine the following script:

```nvgt
#include "menu.nvgt"

void main() {
	show_window("Memory Train");
	menu m;
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");
	m.allow_escape = true;
	m.wrap = true;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.run();
}
```

Let us examine each part:

* `#include "menu.nvgt"` pulls in NVGT's bundled `menu` class (along with `form.nvgt` and `speech.nvgt`).
* `show_window("Memory Train");` creates and displays the game window. Even for a purely audio game, a window is required by the operating system so your game receives keyboard focus and players can switch cleanly between your game and other applications.
* `menu m;` defines an object variable named `m` of class `menu`.
* `m.add_item(...)` adds items to the menu. Unlike BGT's 1-based `dynamic_menu`, NVGT's `menu` uses **0-based indices**: `"Start game"` is index `0`, `"Keyboard practice"` is index `1`, `"Exit game"` is index `2`, and pressing Escape returns `-1`.
* `m.run()` runs the menu loop until the user selects an item or presses Escape, and returns the selected index.

**Exercise:** Consider the object definition `file saved_game;`. Consulting the `file` class in the **Streams** API reference, which of the following lines are valid in NVGT?

* `saved_game.open("test.dat", "w");`
* `saved_game.print("Hello, world!");`
* `saved_game.write("Hello again!");`
* `saved_game.close();`
* `saved_game.open("test2.dat");`

*(Answer: `open("test.dat", "w")`, `write("Hello again!")`, and `close()` are valid; `file` has no `print` method, and `open` requires the second `open_mode` argument.)*

### 3.6 Sound and Speech

Two more building blocks are required for Memory Train: playing audio and speaking text.

In NVGT, a sound is represented by a `sound` object. Think of it like a media player with `load()`, `play()`, `pause()`, and `stop()` methods, a `volume` property (in decibels, where `0` is full volume and negative values are quieter), and a `playing` property that is `true` while audio is playing:

```nvgt
void main() {
	sound intro; // Creates the sound object.
	intro.load("intro.wav"); // Loads the sound into memory.
	intro.play(); // Starts playing.
	while (intro.playing) {
		// Do something while the intro is playing.
		wait(5); // Yield 5 milliseconds to the OS and other apps.
	}
	// The sound has stopped.
}
```

For spoken feedback, NVGT provides the built-in `tts_voice` class (as well as the higher-level `speak()` helper in `speech.nvgt`, which speaks through an active screen reader first and automatically falls back to `tts_voice`). The two key methods of `tts_voice` are:

* `speak(text)`: starts speaking asynchronously in the background while your script continues executing.
* `speak_wait(text)`: speaks the text and waits until speech finishes before moving to the next instruction.

### 3.7 Time

Games need to track time accurately. NVGT provides the `timer` object with two essential members:

* `restart()`: resets the timer back to zero milliseconds.
* `elapsed`: returns the number of milliseconds that have passed since the timer was created or last restarted.

Always call `wait(5)` inside busy loops. Not only does `wait` let other applications run smoothly and save CPU/battery, it also pumps NVGT's window and input events! However, never rely on `wait()` alone for precise game timing—always measure elapsed time with a `timer`.

### 3.8 Keyboard Input

NVGT provides two primary functions for polling keyboard keys:

* `key_down(key)`: returns `true` for as long as the key is held down.
* `key_pressed(key)`: returns `true` only once when the key transitions from up to down; it will not return `true` again until the key is released and pressed anew.

Key constants such as `KEY_LEFT`, `KEY_RIGHT`, `KEY_UP`, `KEY_DOWN`, `KEY_SPACE`, and `KEY_ESCAPE` are listed in **Key Codes and Constants** in the Appendix.

### 3.9 The `main` Function

We are ready to write the core of Memory Train. The `main` function has five responsibilities:

1. Load the four tones, error sound, and menu music into memory.
2. Configure the main menu.
3. Show the game window and speak a short welcome message.
4. Loop the menu and call `play_round()` or `keyboard_practice()` based on the player's choice.
5. Exit cleanly when the player presses Escape (`-1`) or chooses **Exit game** (`2`).

```nvgt
#include "menu.nvgt"

// Sound objects.
sound music;
sound error_sound;
sound[] tone(4); // The four tones used for sequences.

void main() {
	// Load the four tones.
	tone[0].load("1.wav");
	tone[0].volume = -10;
	tone[1].load("2.wav");
	tone[1].volume = -10;
	tone[2].load("3.wav");
	tone[2].volume = -10;
	tone[3].load("4.wav");
	tone[3].volume = -10;

	// Load the error sound.
	error_sound.load("error.wav");
	error_sound.volume = -10;

	// Load the music.
	music.load("music.wav");
	music.volume = -10;

	// Set up voice.
	tts_voice voice;

	// Set up menu.
	menu m;
	m.allow_escape = true;
	m.wrap = true;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");

	// Show game window and speak welcome message.
	show_window("Memory Train");
	voice.speak_wait("Welcome to Memory Train!");

	// Loop the music in the background before running the menu.
	music.play_looped();

	int choice; // Stores the user's menu selection (0-based, or -1 on Escape).

	do {
		m.automatic_intro = true;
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

	// The user pressed escape or chose to exit.
	music.stop();
	voice.speak_wait("Thanks for playing.");
}
```

### 3.10 Keyboard Practice

When the player chooses **Keyboard practice**, `main` calls `keyboard_practice()`. It speaks brief instructions, listens for the four arrow keys, plays the matching tone for each, and returns when the player presses Escape:

```nvgt
void keyboard_practice() {
	tts_voice voice;
	voice.speak_wait("Press the arrow keys to find out which key generates which tone.");
	voice.speak_wait("Press escape to stop practicing.");
	while (!key_pressed(KEY_ESCAPE)) {
		if (key_pressed(KEY_LEFT)) {
			play_tone(0);
		} else if (key_pressed(KEY_DOWN)) {
			play_tone(1);
		} else if (key_pressed(KEY_RIGHT)) {
			play_tone(2);
		} else if (key_pressed(KEY_UP)) {
			play_tone(3);
		}
		wait(5);
	}
}
```

### 3.11 Playing a Tone

Notice how `keyboard_practice()` delegates tone playback to a small helper function `play_tone(int i)`. Stopping the tone before replaying ensures rapid keypresses always restart cleanly from the beginning:

```nvgt
void play_tone(int i) {
	tone[i].stop();
	tone[i].play();
}
```

### 3.12 Playing the Game

When the player chooses **Start game**, `main` calls `play_round()`. Each turn adds one random tone (`0` through `3`) to the `sequence` array, plays the whole sequence back, and tests whether the player can repeat it. Every five tones mastered, the gap between tones shrinks by 10% down to a minimum of `150` milliseconds:

```nvgt
void play_round() {
	// Initialize game state.
	bool game_over = false; // The game continues while this is false.
	int[] sequence; // The running sequence.
	int sequence_length = 0;
	float time_between_tones = 500; // Initial speed between tones, in milliseconds.
	float time_between_inputs = 2000; // Maximum time to input next key.

	do {
		// Add another tone to the sequence.
		sequence_length++;
		sequence.resize(sequence_length);
		sequence[sequence_length - 1] = random(0, 3);

		// Play back the sequence from start to finish.
		output_sequence(@sequence, time_between_tones);

		// Let the player repeat it.
		game_over = input_sequence(@sequence, time_between_inputs);

		// Every five tones mastered, increase the speed slightly.
		if ((sequence_length % 5) == 0) {
			time_between_tones = time_between_tones * 0.9;
			if (time_between_tones < 150) {
				time_between_tones = 150;
			}
		}
	} while (!game_over);

	int score = sequence_length - 1; // Minus 1 because they failed on the last sequence.
	tts_voice voice;
	voice.speak_wait("Your final score was " + score + ".");
}
```

### 3.13 Playing a Sequence

The `output_sequence` function iterates through `sequence`, pauses `time_between_tones` milliseconds between tones using a `timer`, plays each tone, and waits for the last tone to finish playing before handing control to the player:

```nvgt
void output_sequence(int[]@ sequence, float time_between_tones) {
	timer clock;
	int current = 0;
	for (uint i = 0; i < sequence.length(); i++) {
		// For every tone after the first, wait before playing.
		if (i > 0) {
			clock.restart();
			while (clock.elapsed < time_between_tones) {
				wait(5);
			}
		}
		current = sequence[i];
		play_tone(current);
	}
	// Wait for the final sound to finish.
	while (tone[current].playing) {
		wait(5);
	}
}
```

### 3.14 Testing the Player's Memory

The final puzzle piece is `input_sequence`. For every tone in `sequence`, it gives the player up to `time_between_inputs` milliseconds to press the matching arrow key. Pressing Escape, pressing the wrong arrow key, or running out of time plays `error_sound` and returns `true` (game over). Repeating the full sequence pauses one second to let the player catch their breath and returns `false`:

```nvgt
bool input_sequence(int[]@ sequence, float time_between_inputs) {
	timer clock;
	for (uint i = 0; i < sequence.length(); i++) {
		clock.restart();
		int input = -1; // Invalid until a key is pressed.
		while (clock.elapsed < time_between_inputs) {
			if (key_pressed(KEY_ESCAPE)) {
				return true;
			} else if (key_pressed(KEY_LEFT)) {
				input = 0;
			} else if (key_pressed(KEY_DOWN)) {
				input = 1;
			} else if (key_pressed(KEY_RIGHT)) {
				input = 2;
			} else if (key_pressed(KEY_UP)) {
				input = 3;
			}
			if (input >= 0) {
				break; // Stop waiting as soon as a valid key is pressed.
			}
			wait(5);
		}
		// Game is over if timed out or wrong key.
		if (input != sequence[i]) {
			error_sound.play_wait();
			return true;
		}
		// Play back successful tone as audio feedback.
		play_tone(input);
	}

	// The player replayed the entire sequence; pause one second before next round.
	clock.restart();
	while (clock.elapsed < 1000) {
		wait(5);
	}
	return false;
}
```

### 3.15 Putting It All Together

Below is the complete, self-contained `memory_train.nvgt` script assembled from sections 3.9 through 3.14. Save it alongside your six sound files and run `nvgt memory_train.nvgt`:

```nvgt
#include "menu.nvgt"

// Sound objects.
sound music;
sound error_sound;
sound[] tone(4); // The four tones used for sequences.

void main() {
	// Load the four tones.
	tone[0].load("1.wav");
	tone[0].volume = -10;
	tone[1].load("2.wav");
	tone[1].volume = -10;
	tone[2].load("3.wav");
	tone[2].volume = -10;
	tone[3].load("4.wav");
	tone[3].volume = -10;

	// Load the error sound.
	error_sound.load("error.wav");
	error_sound.volume = -10;

	// Load the music.
	music.load("music.wav");
	music.volume = -10;

	// Set up voice.
	tts_voice voice;

	// Set up menu.
	menu m;
	m.allow_escape = true;
	m.wrap = true;
	m.intro_text = "Please choose a menu item with the arrow keys, then hit enter to activate it.";
	m.add_item("Start game");
	m.add_item("Keyboard practice");
	m.add_item("Exit game");

	// Show game window and speak welcome message.
	show_window("Memory Train");
	voice.speak_wait("Welcome to Memory Train!");

	// Loop the music in the background before running the menu.
	music.play_looped();

	int choice;

	do {
		m.automatic_intro = true;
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

void keyboard_practice() {
	tts_voice voice;
	voice.speak_wait("Press the arrow keys to find out which key generates which tone.");
	voice.speak_wait("Press escape to stop practicing.");
	while (!key_pressed(KEY_ESCAPE)) {
		if (key_pressed(KEY_LEFT)) {
			play_tone(0);
		} else if (key_pressed(KEY_DOWN)) {
			play_tone(1);
		} else if (key_pressed(KEY_RIGHT)) {
			play_tone(2);
		} else if (key_pressed(KEY_UP)) {
			play_tone(3);
		}
		wait(5);
	}
}

void play_tone(int i) {
	tone[i].stop();
	tone[i].play();
}

void play_round() {
	bool game_over = false;
	int[] sequence;
	int sequence_length = 0;
	float time_between_tones = 500;
	float time_between_inputs = 2000;

	do {
		sequence_length++;
		sequence.resize(sequence_length);
		sequence[sequence_length - 1] = random(0, 3);

		output_sequence(@sequence, time_between_tones);
		game_over = input_sequence(@sequence, time_between_inputs);

		if ((sequence_length % 5) == 0) {
			time_between_tones = time_between_tones * 0.9;
			if (time_between_tones < 150) {
				time_between_tones = 150;
			}
		}
	} while (!game_over);

	int score = sequence_length - 1;
	tts_voice voice;
	voice.speak_wait("Your final score was " + score + ".");
}

void output_sequence(int[]@ sequence, float time_between_tones) {
	timer clock;
	int current = 0;
	for (uint i = 0; i < sequence.length(); i++) {
		if (i > 0) {
			clock.restart();
			while (clock.elapsed < time_between_tones) {
				wait(5);
			}
		}
		current = sequence[i];
		play_tone(current);
	}
	while (tone[current].playing) {
		wait(5);
	}
}

bool input_sequence(int[]@ sequence, float time_between_inputs) {
	timer clock;
	for (uint i = 0; i < sequence.length(); i++) {
		clock.restart();
		int input = -1;
		while (clock.elapsed < time_between_inputs) {
			if (key_pressed(KEY_ESCAPE)) {
				return true;
			} else if (key_pressed(KEY_LEFT)) {
				input = 0;
			} else if (key_pressed(KEY_DOWN)) {
				input = 1;
			} else if (key_pressed(KEY_RIGHT)) {
				input = 2;
			} else if (key_pressed(KEY_UP)) {
				input = 3;
			}
			if (input >= 0) {
				break;
			}
			wait(5);
		}
		if (input != sequence[i]) {
			error_sound.play_wait();
			return true;
		}
		play_tone(input);
	}

	clock.restart();
	while (clock.elapsed < 1000) {
		wait(5);
	}
	return false;
}
```

### Final Exercises

1. **Two-player mode:** Extend the game so two players sit at the same keyboard. Player 1 uses the arrow keys and Player 2 uses `A`, `S`, `D`, and `W`. Sequences are no longer generated randomly: Player 1 starts with one tone, Player 2 repeats that tone and adds a second, Player 1 repeats two tones and adds a third, and so on. A player loses by timing out, pressing the wrong key, or pressing a key out of turn; the other player wins with a score equal to the longest sequence they successfully typed.
2. **Difficulty levels:** Extend the game with selectable difficulty levels (for example Easy, Normal, and Hard) adjusting `time_between_tones`, `time_between_inputs`, and speed scaling. Note that this is both a design and an implementation exercise.
3. **Screen reader support:** Replace `tts_voice` calls with `speak()` from `speech.nvgt` (already pulled in by `menu.nvgt`) so players running NVDA, JAWS, VoiceOver, or Orca hear messages through their preferred screen reader.

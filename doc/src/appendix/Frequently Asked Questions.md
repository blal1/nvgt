# Frequently Asked Questions

Short answers to common questions, with the name of the page that says more. The first half is about NVGT in general, the second about things that don't work as expected.

## Getting started

### Do I need to know how to program?
No. Fresh Start begins with the installation and a script of three lines, and the Game Development Tutorial then teaches the language step by step. Expect to spend some weeks on small exercises before you begin the game you dream of. A first game that is small and finished teaches you more than a large one that never is.

### Can I use NVGT with a screen reader?
Yes. A script is a plain text file that you write in any editor, and NVGT itself works from the file explorer or a terminal. The messages of the compiler appear as text that you can read line by line. Fresh Start gives advice on choosing an editor.

### Which systems do my games run on?
Windows, macOS, Linux, Android and iOS. The same script runs on all of them. You should still test on each system that you promise to support, since file names, keyboards and screen readers differ. One Game for Every Platform lists the differences and the minimum versions.

### Can I compile for Linux or macOS on a Windows computer?
Yes. NVGT comes with a stub, a ready-made program, for each platform. Choose the platform in the context menu of the script or with the `-p` option, for example `nvgt -c -p linux mygame.nvgt`. Android also requires parts of the Android SDK and Java. Applications for macOS and iOS can be created on other systems, but they must be signed with Apple's tools on a Mac. See Compiling your project for distribution and Releasing for macOS and iOS.

### May I sell my game?
Yes. NVGT is free, also for commercial games. Some of the libraries that it contains must be mentioned in your product, and the BASS library, which only the legacy_sound plugin uses, has its own conditions. License Agreement and the section about crediting open source libraries in Compiling your project for distribution have the details.

### Can I run my BGT game?
With moderate changes. Include bgt_compat.nvgt, run the script, and correct what the compiler reports. Upgrading From BGT has a checklist and lists the differences that the compiler can't notice. Packs and saved games made by BGT can't be read by NVGT.

### Where do I get sounds?
NVGT doesn't come with a sound library. You can record sounds with a phone, buy or download them, or generate simple ones with the `tone_synth` class, as shown in Making Sounds Without Files. Read the license of each sound that you download: free to listen to doesn't mean free to use in a game that you sell.

### Can other people see my source code?
A compiled game doesn't contain your source code. It does contain the compiled form of the script, and a determined person can learn much from that. The same is true of sounds in an encrypted pack, because the key is in the game. The Pack Files and Security Tutorial explains what encryption can and can't do for you.

### How large should a game script be before I split it?
There is no limit, but files of a few hundred lines are easier to navigate. Put classes that belong together in a file and include it from the main script with `#include "player.nvgt"`.

### Is there a list of all functions?
Yes, the API references in this documentation, sorted by topic. You can also create a file for the code completion of your editor with `nvgt -P`. Fresh Start explains how to use it with Visual Studio Code.

## Errors

### What does this error message mean?
Look it up in Error Messages Explained. It lists the usual messages with wrong and corrected code.

### The compiler complains about a line that looks right
Look at the end of the line before it. If a semicolon or a parenthesis is missing there, the compiler only notices on the next line. Quotes that were copied from a web page can also be the wrong characters.

### Why does it say "No matching symbol 'speak'"?
`speak` isn't built into NVGT. It comes from an include, so write `#include "speech.nvgt"` at the top of the script. The same is true of `sound_pool`, `menu`, `audio_form` and others.

### Why is `7 / 2` equal to 3?
Both numbers are integers, so the result is one too. Write `7 / 2.0`. For percentages, multiply first: `health * 100 / max_health` works, `health / max_health * 100` gives 0 or 100.

### My game crashes for a player but not for me
Ask which version they have and what they did just before. Then compare what is different: the folder, missing files, no screen reader, no sound device, the first start without settings. Debugging and Testing Your Game shows how a game can write a crash report that you can ask for.

## Sound

### I hear nothing at all
Go through these questions in order:

1. Did `load()` or `stream()` return true? If not, the sound isn't there or can't be decoded. This is the most frequent cause, and there is no error message, only silence.
2. Is the sound still alive? A `sound` variable that is declared inside a function disappears when the function returns, and the sound stops with it. Declare it outside of the function, or use `sound_play()`.
3. Has the program ended? `play()` doesn't wait. A script that only loads and plays a sound is over before you hear it. Use `play_wait()` for a test.
4. Is the volume right? It is in decibels: 0 is the original volume, -100 is silence, and -50 is already so quiet that you will hear next to nothing.
5. Is the sound too far from the listener, or is `sound_default_pack` set to a pack that doesn't contain it?
6. Does the computer play other sounds, and through the device that you expect?

The Audio and 3D Spatialization Tutorial explains each of these.

### A sound doesn't start again when I press the key quickly
`play()` does nothing while the sound is already playing. Call `stop()` before `play()`, or use `sound_play()` or several sound objects if they should overlap.

### Which sound formats can I use?
WAV, OGG Vorbis, Opus, MP3 and FLAC. OGG and Opus files are small and suit nearly all sounds of a game.

### Sounds work on my computer but not on Linux or Android
The case of letters matters there. `Step1.WAV` and `step1.wav` are two different files. In packs this is true on every system. If you name all of your files in lowercase, you never have this problem.

### I can't tell front from behind
With simple panning, a sound can only be to the left or to the right. HRTF filters it as your ears would, and works with headphones only. The Audio and 3D Spatialization Tutorial shows how to switch it on. Many games also change the sound itself, for example a little lower in pitch when it is behind the player.

## Speech

### The screen reader says nothing
* Is the player in the window of your game? If they have switched to another program, the screen reader talks about that one and may cut off your message.
* Did you speak right after opening the window? The screen reader then announces the title and may interrupt your message. Wait for a moment first, for example `wait(50)`.
* Does another message follow at once? By default, `speak` interrupts the previous one. Pass false as the second argument to let the first one finish.
* Is a screen reader running at all? `screen_reader_detect()` returns its name. The `screen_reader_speak` function never uses a synthetic voice in its place. `speak` from speech.nvgt does.
* On a phone, TalkBack or VoiceOver must be switched on.

### How do I speak when the player has no screen reader?
Use the `speak` function of speech.nvgt. It chooses the screen reader if there is one, and a voice of the system if not. The User Interface and Accessibility Tutorial explains how to let the player choose.

### Should I use the screen reader or recorded speech?
For menus, numbers and messages, the screen reader: it is set to the speed and language that the player is used to, and it supports braille displays. For characters and stories, recorded or synthetic voices of your own. In that case, offer the text through the screen reader too, for players who can't hear well.

## Windows and keys

### The window is frozen, or "not responding"
A loop runs without calling `wait`. NVGT receives keys and other messages from the system during `wait`, so each loop that waits for something needs it:

```nvgt
void main() {
	show_window("My game");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
	}
}
```

If the loop has a `wait` and the game still freezes for a moment, something in it takes long, such as loading many sounds or waiting for the internet. Load before the level begins, and move long work to a thread, as in the Concurrency Tutorial.

### Keys do nothing
A game only receives keys while it has a window and the player is in it. A script with `#pragma console` and no window can't use `key_pressed`. See also whether two places in your code ask for the same key: `key_pressed` answers true only once for each press, and the first to ask gets the answer. Don't use `key_pressed` and `key_repeating` for the same key either.

### Alt+F4 doesn't close my game
In a program with a `main` function you decide when it ends. Check for the keys yourself and call `exit()`. The User Interface and Accessibility Tutorial shows how. If you have a function called `on_exit`, it is called no matter how the program ends normally, which makes it a good place to save.

### Which is right, key_pressed, key_down or key_repeating?
`key_pressed` is true once per press: use it for actions such as opening a door. `key_down` is true as long as the key is held: use it for walking. `key_repeating` is true for the first press and for each repetition while the key is held, as in a text editor: use it for moving through a list. The Input Cookbook has complete examples.

## Files and compiled games

### A file is missing after compiling
NVGT can't guess which files your script loads. List them at the top of the main script:

```
#pragma asset "sounds.dat"
#pragma asset "music"
```

A directory is included with everything in it. Load the files with the same relative path as before. Always test the compiled package in another folder, because on your own computer the game may find files that aren't in the package.

### It works from source but not when compiled
Besides missing files, look for these causes:

* A path that begins with a drive or the name of your own folder. Use relative paths.
* A plugin library that isn't in the package. NVGT copies those that are named with `#pragma plugin`. If you build the package yourself, copy the lib directory too.
* The game writes in its own directory, where it may not be allowed to on the player's computer.
* A part of the script depends on `SCRIPT_COMPILED`, or on `SCRIPT_CURRENT_FILE`, which is empty in a release build.

### Where should I save games and settings?
In a directory that belongs to the player and your game. `DIRECTORY_PREFERENCES("My Company", "My Game")` returns one and creates it if necessary. Don't save beside the program: an installed game usually may not write there. The Serialization Tutorial explains saving from the beginning.

### An antivirus program or Windows warns about my game
New programs from developers who are unknown to the system are often met with suspicion, whatever they contain. A few things help:

* Download your own package and try it on another computer, so that you know what your players will see.
* Sign the executable if you have a certificate. Signing is described in Compiling your project for distribution.
* If an antivirus program claims to have found something in a game that you have just compiled on a clean computer, report it to the maker of that program as a false alarm. Most have a form for this on their website.
* Tell your players on the download page where the official version is, so that they don't take copies from elsewhere.

Never ask players to switch their protection off.

### macOS refuses to open my game
NVGT only signs applications for macOS if you have a certificate from Apple and tell NVGT to use it, as described in Releasing for macOS and iOS. Do this, or explain to your players that they can allow it in the Privacy and Security section of the system settings.

### Can I put everything into one single executable?
Yes, except the libraries of plugins. Put your sounds in a pack and embed it with `#pragma embed "sounds.dat"`. The Pack Files and Security Tutorial compares this with a separate file.

## Design and performance

### My game uses a whole processor core
A loop is missing its `wait`, or it calls `wait(0)`. Five milliseconds are enough for a game that reacts immediately.

### My game stutters
Measure before you change anything. The Performance Optimization Guide shows how to find the slow frames and the function that causes them. The usual suspects are loading files during the game and checking each object against each other one.

### Do I need threads?
Probably not. Most games run in a single loop with timers, which is much easier to get right. Threads are useful for work that takes long and doesn't depend on the game, such as a download. The Concurrency Tutorial begins with this question.

### How can I make a multiplayer game?
Finish a game for one player first. The Networking and Multiplayer Tutorial then builds a server and a client, and explains why the server must never believe what a client says.

### Can players write extensions for my game?
Yes. A game can compile and run scripts while it runs, and you decide which functions they may use. See the Subscripting Tutorial.

### How do I stop the game from being started twice?
The include instance.nvgt does this. See Instance Management.

## Help

### Where can I ask a question?
The people who use NVGT meet on Discord. The Introduction says where to find it. Send the smallest script that shows the problem, the complete error message, your version of NVGT (`nvgt --version`) and your system. You will often find the answer while preparing this.

### I think I have found a mistake in NVGT
Reduce it to a small script first, since the mistake is often in the game after all. If it remains, look at the Changelog to see whether it has already been corrected, then report it on GitHub with the script.
